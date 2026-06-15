from dataclasses import dataclass
from typing import Optional

from evaluation.core import BaseMetric, BaseMetricResult
from evaluation.core.field import count_field, mean_field, max_field, min_field


@dataclass
class AebFcwResult(BaseMetricResult):
    """AEB FCW 评估结果"""

    # 基础信息
    aeb_active: bool = False
    fcw_active: bool = False
    max_deceleration: float = 0.0
    max_speed_kmh: float = 0.0
    aeb_trigger_distance: Optional[float] = None
    fcw_trigger_distance: Optional[float] = None
    stop_dist: Optional[float] = None

    # 统计信息
    total_frames: int = count_field(default=0)
    aeb_active_frames: int = count_field(default=0)
    fcw_active_frames: int = count_field(default=0)


class AebFcwMetric(BaseMetric[AebFcwResult]):
    """AEB 和 FCW 激活评估系统"""

    RESULT_TYPE = AebFcwResult
    DESC = "AEB 和 FCW 激活评估"
    TOPICS = ["/tap/as_cmd", "/mcu/vehicle"]

    TABLES = {
        "/tap/as_cmd": [
            "header.seq",
            "lgsf.aebStatus",
            "lgsf.aebReq",
            "lgsf.aebTarDec",
            "lgsf.lgsfTarget.posX",
            "lgsf.lgsfTarget.posY",
            "lgsf.lgsfTarget.spdX",
            "lgsf.lgsfTarget.spdY",
            "lgsf.fcwMode",
            "lgsf.fcwStatus",
        ],
        "/mcu/vehicle": ["flWheelSpdMps", "longAccel"],
    }

    CHARTS = {
        "AEB_COLUMNS": ["aebStatus", "aebReq", "fcwMode", "fcwStatus"],
        "AEB_aebTarDec": ["aebTarDec"],
        "OBJECT_Chart": ["posX", "posY"],
        "OBJECT_Spd": ["spdX", "spdY"],
        "WheelSpd": ["flWheelSpdMps", "longAccel"],
    }

    def eval(self) -> AebFcwResult:
        """执行评估逻辑"""
        # 1. 检查数据是否存在
        if not self.dataset:
            return self.eval_error("Dataset not loaded")

        # 2. 获取数据
        try:
            tap_table = self.table("/tap/as_cmd", remapping=False)
            vehicle_table = self.table("/mcu/vehicle", remapping=False)
        except Exception as e:
            return self.eval_error(f"Failed to load data: {str(e)}")

        # 3. 检查数据质量
        if tap_table.empty:
            return self.eval_error("TAP command data is empty")

        if vehicle_table.empty:
            self.add_warning("Vehicle data is empty, speed calculation may not be accurate")

        # 5. 执行计算逻辑
        try:
            # 检查AEB和FCW状态
            aeb_status = tap_table["lgsf.aebStatus"] == 6
            fcw_status = tap_table["lgsf.fcwMode"] == 6

            aeb_active = bool(aeb_status.any())
            fcw_active = bool(fcw_status.any())

            # 计算统计信息
            total_frames = len(tap_table)
            aeb_active_frames = int(aeb_status.sum())
            fcw_active_frames = int(fcw_status.sum())

            # 计算最大减速度
            max_deceleration = float(tap_table["lgsf.aebTarDec"].min())

            # 计算最大车速
            max_speed_kmh = float(vehicle_table["flWheelSpdMps"].max() * 3.6)

            # 计算停止距离
            stop_dist = None
            # 计算触发距离
            aeb_trigger_distance = None
            fcw_trigger_distance = None

            if aeb_active:
                try:
                    aeb_trigger_distance = float(tap_table.loc[aeb_status.idxmax(), "lgsf.lgsfTarget.posX"])
                except (IndexError, KeyError):
                    self.add_warning("AEB trigger distance calculation failed")

                try:
                    trigger_time = tap_table.loc[aeb_status.idxmax(), "timestamp"]
                    stop_time = vehicle_table.loc[
                        (vehicle_table["timestamp"] > trigger_time) & (vehicle_table["flWheelSpdMps"] <= 0.01),
                        "timestamp",
                    ].iloc[0]
                    stop_dist = float(
                        tap_table.loc[tap_table["timestamp"] >= stop_time, "lgsf.lgsfTarget.posX"].iloc[0]
                    )
                except (IndexError, KeyError):
                    self.add_warning("Stop distance calculation failed: Vehicle is not stopped")

            if fcw_active:
                try:
                    fcw_trigger_distance = float(tap_table.loc[fcw_status.idxmax(), "lgsf.lgsfTarget.posX"])
                except (IndexError, KeyError):
                    self.add_warning("FCW trigger distance calculation failed")

            # 检查数据合理性
            if max_deceleration > 0:
                self.add_warning(f"Unexpected positive deceleration: {max_deceleration}")

            if max_speed_kmh > 200:
                self.add_warning(f"Unusually high speed: {max_speed_kmh:.1f} km/h")

        except Exception as e:
            return self.eval_error(f"Computation failed: {str(e)}")

        # 6. 创建并返回结果
        result = self.create_result(
            passed=True,  # 这个metric主要用于数据收集，通常总是通过
            aeb_active=aeb_active,
            fcw_active=fcw_active,
            max_deceleration=max_deceleration,
            max_speed_kmh=max_speed_kmh,
            aeb_trigger_distance=aeb_trigger_distance,
            fcw_trigger_distance=fcw_trigger_distance,
            stop_dist=stop_dist,
            total_frames=total_frames,
            aeb_active_frames=aeb_active_frames,
            fcw_active_frames=fcw_active_frames,
        )

        return result
