import numpy as np
import pandas as pd
from dataclasses import dataclass
from typing import Optional

from evaluation.core import BaseMetric, BaseMetricResult
from evaluation.core.field import count_field, mean_field, max_field, min_field


@dataclass
class SsrAebResult(BaseMetricResult):
    """SSR AEB 评估结果"""

    # 基础信息
    aeb_active: bool = False
    aeb_status_changed: bool = False
    change_time: float = 0.0
    max_steering_speed: float = 0.0
    steering_duration: Optional[float] = None
    aeb_suppressed: bool = False

    # 统计信息
    total_frames: int = count_field(default=0)
    filtered_frames: int = count_field(default=0)


class SsrAebMetric(BaseMetric[SsrAebResult]):
    """SSR AEB 评估系统"""

    RESULT_TYPE = SsrAebResult
    DESC = "AEB 和 FCW 激活评估"
    TOPICS = ["/tap/as_cmd", "/canbus/vehicle_report"]

    TABLES = {
        "/tap/as_cmd": [
            "timestamp",
            "header.seq",
            "lgsf.aebStatus",
            "lgsf.aebReq",
            "lgsf.aebTarDec",
            "lgsf.lgsfTarget.posX",
            "lgsf.lgsfTarget.posY",
            "lgsf.fcwMode",
            "lgsf.fcwStatus",
        ],
        "/canbus/vehicle_report": ["timestamp", "steering.angleRotspd"],
    }

    def eval(self) -> SsrAebResult:
        """执行评估逻辑"""
        # 1. 检查数据是否存在
        if not self.dataset:
            return self.eval_error("Dataset not loaded")

        # 2. 获取数据
        try:
            tap_cmd = self.table("/tap/as_cmd", remapping=True)
            vehicle_info = self.table("/canbus/vehicle_report", remapping=True)
        except Exception as e:
            return self.eval_error(f"Failed to load data: {str(e)}")

        # 3. 检查数据质量
        if tap_cmd.empty:
            return self.eval_error("TAP command data is empty")

        if vehicle_info.empty:
            self.add_warning("Vehicle info data is empty, some features may not work properly")

        # 4. 检查必需字段
        required_fields = ["aebStatus", "timestamp"]
        for field in required_fields:
            if field not in tap_cmd.columns:
                return self.eval_error(f"Required field not found: {field}")

        # 5. 执行计算逻辑
        try:
            # 基础AEB状态检查
            aeb_active = bool((tap_cmd["aebStatus"] == 6).any())

            if not aeb_active:
                return self.eval_error("AEB Not active")

            # 获取AEB激活时间戳
            aeb_active_ts = tap_cmd.loc[tap_cmd["aebStatus"] == 6, "timestamp"].iloc[0]
            total_frames = len(tap_cmd)

            # 过滤AEB激活后的数据
            tap_cmd_filtered = tap_cmd.loc[tap_cmd["timestamp"] >= aeb_active_ts]
            has_aeb_status_2 = bool((tap_cmd_filtered["aebStatus"] == 2).any())

            if not has_aeb_status_2:
                return self.eval_error("AEB Status not change to 2")

            filtered_frames = len(tap_cmd_filtered)
            self.logger.info(
                f"AEB status changed: {has_aeb_status_2}, total frames: {total_frames}, filtered frames: {filtered_frames}"
            )

            # 获取状态跳转时间戳
            aeb_status_2_ts = tap_cmd_filtered.loc[tap_cmd_filtered["aebStatus"] == 2, "timestamp"].iloc[0]

            # 计算状态跳转时间
            change_time = (aeb_status_2_ts - aeb_active_ts) * 1e-9

            if change_time < 0.1:
                return self.eval_error(f"AEB状态跳转时间{change_time:.3f}s < 0.1s")

            # 检查方向盘转角条件
            if not vehicle_info.empty and "angleRotspd" in vehicle_info.columns:
                mask = vehicle_info["timestamp"].between(aeb_active_ts, aeb_status_2_ts)
                max_steering_speed = vehicle_info.loc[mask, "angleRotspd"].max()

                # 检查方向盘转角 >= 290 的持续时间
                steering_mask = mask & (vehicle_info["angleRotspd"].abs() >= 290)
                vehicle_info["group"] = (steering_mask != steering_mask.shift()).cumsum()

                result = vehicle_info[steering_mask].groupby("group")["timestamp"].agg(first="first", last="last")
                result["diff"] = result["last"] - result["first"]

                if result.empty:
                    steering_duration = None
                    aeb_suppressed = False
                else:
                    steering_duration = result["diff"].max() * 1e-9
                    aeb_suppressed = steering_duration >= 0.1
            else:
                max_steering_speed = 0.0
                steering_duration = None
                aeb_suppressed = False
                self.add_warning("Vehicle steering data not available")

        except Exception as e:
            return self.eval_error(f"Computation failed: {str(e)}")

        # 6. 创建并返回结果
        result = self.create_result(
            passed=aeb_suppressed,
            aeb_active=aeb_active,
            aeb_status_changed=has_aeb_status_2,
            change_time=change_time,
            max_steering_speed=max_steering_speed,
            steering_duration=steering_duration,
            aeb_suppressed=aeb_suppressed,
            total_frames=total_frames,
            filtered_frames=filtered_frames,
        )

        return result
