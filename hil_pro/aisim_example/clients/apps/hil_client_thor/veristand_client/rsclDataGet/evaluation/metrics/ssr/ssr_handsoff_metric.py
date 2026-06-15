from dataclasses import dataclass
from typing import List, Dict, Any, Optional
from evaluation.core import BaseMetric, BaseMetricResult
from evaluation.core.field import count_field, mean_field, min_field, max_field, first_field, last_field, custom_field


@dataclass
class SsrHandsOffResult(BaseMetricResult):
    """脱手检测评估结果"""

    # 基础信息
    hands_off_count: int = count_field(default=0)
    avg_hands_off_duration: float = mean_field(default=0.0)
    max_hands_off_duration: float = max_field(default=0.0)
    min_hands_off_duration: float = min_field(default=0.0)

    # 通过率相关
    pass_rate: float = mean_field(default=0.0)
    total_tests: int = count_field(default=0)
    passed_tests: int = count_field(default=0)

    # 报警级别
    alert_level_1_count: int = count_field(default=0)
    alert_level_2_count: int = count_field(default=0)
    alert_level_3_count: int = count_field(default=0)
    most_common_alert_level: int = custom_field(
        default=0, agg_func=lambda values: max(set(values), key=values.count) if values else 0
    )

    # 时间相关
    first_hands_off_time: float = first_field(default=0.0)
    last_hands_off_time: float = last_field(default=0.0)

    # 自定义聚合：严重程度分数
    severity_score: float = custom_field(
        default=0.0,
        agg_func=lambda values: sum(v * (i + 1) for i, v in enumerate(values)) / len(values) if values else 0.0,
    )


class SsrHandsOffMetric(BaseMetric[SsrHandsOffResult]):
    """脱手检测评估系统 - 简化返回类型"""

    RESULT_TYPE = SsrHandsOffResult
    DESC = "脱手检测评估"
    TOPICS = ["/mcu/vehicle_processing", "/canbus/vehicle_report"]
    TABLES = {
        "/mcu/vehicle_processing": ["vehicleSpd", "evphandsoffalert"],
        "/canbus/vehicle_report": ["steering.torqueActual"],
    }
    CHARTS = {
        "MCU": ["vehicleSpd", "evphandsoffalert"],
        "CANBUS": ["torqueActual"],
    }

    def eval(self) -> SsrHandsOffResult:
        """执行评估逻辑 - 直接返回结果"""
        # 1. 检查数据是否存在
        if not self.dataset:
            return self.eval_error("Dataset not loaded")

        # 2. 检查必需的主题是否存在
        required_topics = ["/mcu/vehicle_processing", "/canbus/vehicle_report"]
        for topic in required_topics:
            if not self.dataset.has_topic(topic):
                return self.eval_error(f"Required topic not found: {topic}")

        # 3. 获取数据
        try:
            veh_df = self.table("/mcu/vehicle_processing", remapping=True)
            can_df = self.table("/canbus/vehicle_report", remapping=True)
        except Exception as e:
            return self.eval_error(f"Failed to load data: {str(e)}")

        # 4. 检查数据质量
        if veh_df.empty:
            return self.eval_error("Vehicle processing data is empty")

        if can_df.empty:
            self.add_warning("CAN bus data is empty, some features may not work properly")

        # 5. 检查必需字段
        required_fields = ["evphandsoffalert", "vehicleSpd"]
        for field in required_fields:
            if field not in veh_df.columns:
                return self.eval_error(f"Required field not found: {field}")

        # 6. 检查数据时间范围
        if "timestamp" in veh_df.columns:
            time_range = veh_df["timestamp"].max() - veh_df["timestamp"].min()
            if time_range < 10:  # 少于10秒的数据
                self.add_warning(f"Data time range too short: {time_range:.2f}s")

        # 7. 执行计算逻辑
        try:
            # 计算脱手次数
            hands_off_mask = veh_df["evphandsoffalert"] > 0
            hands_off_count = hands_off_mask.sum()

            # 检查计算结果是否合理
            if hands_off_count > len(veh_df) * 0.8:  # 脱手次数超过80%的数据点
                self.add_warning(f"Unusually high hands-off count: {hands_off_count}/{len(veh_df)}")

            # 计算平均脱手时长
            if hands_off_count > 0:
                hands_off_durations = veh_df[hands_off_mask]["evphandsoffalert"]
                avg_duration = hands_off_durations.mean()
                max_duration = hands_off_durations.max()
                min_duration = hands_off_durations.min()

                # 检查时长是否合理
                if max_duration > 300:  # 超过5分钟
                    self.add_warning(f"Unusually long hands-off duration: {max_duration:.2f}s")
            else:
                avg_duration = 0.0
                max_duration = 0.0
                min_duration = 0.0

            # 计算通过率
            total_tests = len(veh_df)
            passed_tests = len(veh_df[veh_df["evphandsoffalert"] == 0])
            pass_rate = passed_tests / total_tests if total_tests > 0 else 0.0

            # 检查通过率是否合理
            if pass_rate < 0.1:  # 通过率低于10%
                self.add_warning(f"Very low pass rate: {pass_rate:.2%}")

            # 计算报警级别统计
            alert_level_1_count = len(veh_df[veh_df["evphandsoffalert"] == 1])
            alert_level_2_count = len(veh_df[veh_df["evphandsoffalert"] == 2])
            alert_level_3_count = len(veh_df[veh_df["evphandsoffalert"] == 3])

            # 计算时间相关指标
            first_hands_off_time = veh_df["timestamp"].min() if "timestamp" in veh_df.columns else 0.0
            last_hands_off_time = veh_df["timestamp"].max() if "timestamp" in veh_df.columns else 0.0

            # 计算严重程度分数
            severity_score = (
                (alert_level_1_count * 1 + alert_level_2_count * 2 + alert_level_3_count * 3) / total_tests
                if total_tests > 0
                else 0.0
            )

            # 检查严重程度分数是否合理
            if severity_score > 2.0:  # 严重程度分数过高
                self.add_warning(f"High severity score: {severity_score:.2f}")

        except Exception as e:
            return self.eval_error(f"Computation failed: {str(e)}")

        # 8. 创建并返回结果
        result = self.create_result(
            passed=pass_rate > 0.8,  # 通过率大于80%认为通过
            hands_off_count=hands_off_count,
            avg_hands_off_duration=avg_duration,
            max_hands_off_duration=max_duration,
            min_hands_off_duration=min_duration,
            pass_rate=pass_rate,
            total_tests=total_tests,
            passed_tests=passed_tests,
            alert_level_1_count=alert_level_1_count,
            alert_level_2_count=alert_level_2_count,
            alert_level_3_count=alert_level_3_count,
            most_common_alert_level=1,  # 简化实现
            first_hands_off_time=first_hands_off_time,
            last_hands_off_time=last_hands_off_time,
            severity_score=severity_score,
        )

        return result
