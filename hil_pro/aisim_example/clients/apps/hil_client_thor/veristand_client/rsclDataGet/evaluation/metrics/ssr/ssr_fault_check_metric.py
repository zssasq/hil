from typing import Iterable, Optional
import pandas as pd
import numpy as np
from dataclasses import dataclass

from evaluation.core import BaseMetric, BaseMetricResult
from evaluation.core.field import count_field, mean_field, max_field, min_field


@dataclass
class SsrFaultCheckResult(BaseMetricResult):
    """SSR 故障检查评估结果"""

    # 基础信息
    fault_id: int = 0
    total_duration: float = 0.0
    total_frames: int = count_field(default=0)
    jump_count: int = count_field(default=0)
    matched_fault_count: int = count_field(default=0)

    # 帧间隔统计
    max_frame_interval: float = max_field(default=0.0)
    min_frame_interval: float = min_field(default=0.0)
    avg_frame_interval: float = mean_field(default=0.0)


class SsrFaultCheckMetric(BaseMetric[SsrFaultCheckResult]):
    """SSR 故障检查评估系统"""

    RESULT_TYPE = SsrFaultCheckResult
    DESC = "检查诊断是否正确发出"

    TOPICS = ["fault_list"]

    TABLES = {}
    CHARTS = {}

    def __init__(self, *args, fault_id: int, topic: str, **kwargs):
        super().__init__(*args, **kwargs)
        self.fault_id = fault_id
        self.topic_name = topic
        self.add_table(topic, ["header.time.nanoSec", "record_ns"])

    def eval(self) -> SsrFaultCheckResult:
        """执行评估逻辑"""

        # 1. 检查数据是否存在
        if not self.dataset:
            return self.eval_error("Dataset not loaded")

        # 2. 载入故障表
        try:
            fault_list = self.dataset.table("fault_list")
        except Exception as e:
            return self.eval_error(f"Failed to load fault list: {str(e)}")

        if fault_list.empty:
            return self.eval_error("没有找到故障表")

        # 3. 过滤指定故障ID
        fault_list = fault_list[fault_list["Fault"] == str(self.fault_id)].reset_index(drop=True)
        if fault_list.empty:
            return self.eval_error(f"没有找到故障ID {self.fault_id} 的记录")

        # 4. 获取主题数据
        try:
            topic_df = self.table(self.topic_name, remapping=True)
        except Exception as e:
            return self.eval_error(f"Failed to load topic data: {str(e)}")

        if topic_df.empty:
            return self.eval_error(f"Topic {self.topic_name} data is empty")

        # 5. 执行计算逻辑
        try:
            # 计算帧间隔
            topic_df["frame_interval"] = topic_df["timestamp"].diff() * 1e-6
            topic_df["time_s"] = (topic_df["timestamp"] - self.dataset.time_start) * 1e-9
            topic_df = topic_df[topic_df["frame_interval"] > 0].reset_index(drop=True)

            if topic_df.empty:
                return self.eval_error("No valid frame intervals found")

            # 查找帧间隔跳变的位置
            jump_positions, topic_df = self.detect_jumps(topic_df, "frame_interval", window=3, ratio=0.5)

            # 关联故障（根据时间戳关联）
            matched_cols = pd.merge_asof(
                topic_df["record_ns"],
                fault_list["timestamp"],
                left_on="record_ns",
                right_on="timestamp",
                direction="forward",
                tolerance=int(10 * 1e9),
            )

            topic_df["fault"] = ((topic_df["jump"] == 1) & (matched_cols["timestamp"].notna())).astype(int)
            matched_fault_count = int(topic_df["fault"].sum())

            # 计算统计信息
            frame_interval_desc = topic_df["frame_interval"].describe()
            total_frames = len(topic_df)
            jump_count = len(jump_positions)
            total_duration = topic_df["time_s"].iloc[-1] if total_frames else 0.0

            # 判断是否通过
            passed = jump_count == matched_fault_count

            # 计算帧间隔统计
            max_frame_interval = frame_interval_desc.get("max", 0.0)
            min_frame_interval = frame_interval_desc.get("min", 0.0)
            avg_frame_interval = frame_interval_desc.get("mean", 0.0)

        except Exception as e:
            return self.eval_error(f"Computation failed: {str(e)}")

        # 6. 导出图表和数据
        try:
            self.add_chart(topic_df, "fault", x="time_s", y="fault")
            self.add_chart(topic_df, "frame interval", x="time_s", y="frame_interval")
            self.export_table(topic_df, "FpsCheck")
        except Exception as e:
            self.add_warning(f"Failed to export charts and tables: {str(e)}")

        # 7. 创建并返回结果
        result = self.create_result(
            passed=passed,
            fault_id=self.fault_id,
            total_duration=total_duration,
            total_frames=total_frames,
            jump_count=jump_count,
            matched_fault_count=matched_fault_count,
            max_frame_interval=max_frame_interval,
            min_frame_interval=min_frame_interval,
            avg_frame_interval=avg_frame_interval,
        )

        return result

    def detect_jumps(self, df: pd.DataFrame, series: str, window: int = 3, ratio: float = 0.3, keep: str = "first"):
        """
        检测数据跳变

        Args:
            df: 数据框
            series: 要检测的列名
            window: 滑动窗口大小
            ratio: 阈值比例（局部均值 * ratio）
            keep: 保留策略 {"first", "max"}
                "first" → 保留连续区间中的第一个
                "max"   → 保留连续区间中差分最大的点
        """
        try:
            df["local_mean"] = df[series].rolling(window, center=True, min_periods=1).mean()
            df["diff"] = df[series].diff().abs()
            df["jump"] = (df["diff"] > df["local_mean"].abs() * ratio).astype(int)

            jump_indices = df.index[df["jump"] == 1].tolist()
            final_jumps = []

            if jump_indices:
                group = [jump_indices[0]]
                for idx in jump_indices[1:]:
                    if idx == group[-1] + 1:
                        group.append(idx)
                    else:
                        if keep == "first":
                            final_jumps.append(group[0])
                        elif keep == "max":
                            max_idx = df.loc[group, "diff"].idxmax()
                            final_jumps.append(max_idx)
                        group = [idx]

                if keep == "first":
                    final_jumps.append(group[0])
                elif keep == "max":
                    max_idx = df.loc[group, "diff"].idxmax()
                    final_jumps.append(max_idx)

            return final_jumps, df

        except Exception as e:
            self.add_warning(f"Jump detection failed: {str(e)}")
            return [], df
