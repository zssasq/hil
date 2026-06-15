from dataclasses import dataclass
from pathlib import Path
from typing import List, Dict, Any, Optional
from evaluation.core import BaseMetric, BaseMetricResult
from evaluation.core.field import (
    count_field,
    mean_field,
    min_field,
    max_field,
    first_field,
    last_field,
    custom_field,
    dataclass_field,
)
import pandas as pd


@dataclass
class CNopLongAccResult(BaseMetricResult):
    """Metric评估结果"""

    noa_active: bool = dataclass_field(default=False)
    max_spd_kph: float = dataclass_field(default=0.0)
    max_dec_20mps: float = dataclass_field(default=0.0)
    max_dec_5_20mps: float = dataclass_field(default=0.0)
    max_dec_5mps: float = dataclass_field(default=0.0)
    max_jerk: float = dataclass_field(default=0.0)

    acc_check: bool = dataclass_field(default=False)
    jerk_check: bool = dataclass_field(default=False)

    # 定义字段 - 根据具体需求添加
    # custom_field_1: float = mean_field(default=0.0)
    # custom_field_2: int = count_field(default=0)
    """
    1.自车减速刹停无碰撞
    2.纵向减速度曲线符合：
    车速5m/s以下，纵向减速度请求≤ 5 m/s2（2s平均），
    车速20m/s以上，纵向减速度请求≤ 3.5 m/s2（2s平均），
    车速在5~20m/s之间，纵向减速度请求在上述边界的线性插值下。
    3. 纵向减速度请求jerk曲线符合：
    车速5m/s以下，纵向减速度请求jerk≤ 5 m/s3（1s平均），
    车速20m/s以上，纵向减速度请求jerk≤ 2.5 m/s3（1s平均），
    车速在5~20m/s之间，纵向减速度请求jerk在上述边界的线性插值下。"
    """


class CNopLongAccMetric(BaseMetric[CNopLongAccResult]):
    """CNop纵向加速度评估 （ssr_d_0150_01）"""

    RESULT_TYPE = CNopLongAccResult
    DESC = "Metric"
    TOPICS = [
        "/mcu/vehicle_processing",
        "/mcu/state_machine",
    ]

    TABLES = {
        "/mcu/vehicle_processing": ["vehicleSpd", "longitudinalAccel"],
        "/mcu/state_machine": ["mcuStateMachene"],
    }

    CHARTS = {}

    def eval(self) -> CNopLongAccResult:
        """
        判断纵向减速度及 jerk 是否符合法规要求：
        1. 纵向减速度 2 s 平均 ≤ 分段线性限值
        2. 纵向 jerk 1 s 平均 ≤ 分段线性限值

        Returns:
            评估结果
        """

        vehicle = self.table("/mcu/vehicle_processing", remapping=True)
        machine_state = self.table("/mcu/state_machine", remapping=True)
        if vehicle.empty or machine_state.empty:
            return self.eval_error("vehicle or machine_state is empty")

        # ---------- 4. 计算 ----------
        noa_active_mask = machine_state["mcuStateMachene"] == 10
        noa_active = bool(noa_active_mask.any())
        if not noa_active:
            return self.eval_error("NOA is not active")

        data = pd.merge_asof(machine_state[noa_active_mask], vehicle, on="timestamp", direction="backward")
        if data.empty:
            return self.eval_error("vehicle data is empty in the range of NOA active")

        # 4.1 jerk
        jerk_series = data["longitudinalAccel"].diff() / data["timestamp"].diff() * 1e9
        data["jerk"] = jerk_series.rolling(100, min_periods=1, center=True).mean()

        # 4.3 随车速变化的限值函数
        def acc_limit(v):
            """车速 v(m/s) -> 最大允许减速度(绝对值)"""
            if v <= 5:
                return 5.0
            if v >= 20:
                return 3.5
            return 5.0 - (v - 5) / 15 * (5.0 - 3.5)

        def jerk_limit(v):
            """车速 v(m/s) -> 最大允许 jerk(绝对值)"""
            if v <= 5:
                return 5.0
            if v >= 20:
                return 2.5
            return 5.0 - (v - 5) / 15 * (5.0 - 2.5)

        data["acc_limit"] = data["vehicleSpd"].apply(acc_limit)
        data["jerk_limit"] = data["vehicleSpd"].apply(jerk_limit)

        # 4.4 合规判断
        acc_check = bool((data["longitudinalAccel"].abs() <= data["acc_limit"]).any())
        jerk_check = bool((data["jerk"].abs() <= data["jerk_limit"]).any())

        # ---------- 5. 统计值 ----------

        max_spd_kph = data["vehicleSpd"].max() * 3.6
        max_jerk = data["jerk"].max()

        max_dec_20mps = data.loc[data["vehicleSpd"] >= 20, "longitudinalAccel"].max()
        max_dec_5_20mps = data.loc[(data["vehicleSpd"] > 5) & (data["vehicleSpd"] <= 20), "longitudinalAccel"].max()
        max_dec_5mps = data.loc[data["vehicleSpd"] <= 5, "longitudinalAccel"].max()

        # ---------- 6. 结果 ----------

        result = self.create_result(
            noa_active=noa_active,
            max_spd_kph=max_spd_kph,
            max_dec_20mps=max_dec_20mps,
            max_dec_5_20mps=max_dec_5_20mps,
            max_dec_5mps=max_dec_5mps,
            max_jerk=max_jerk,
            acc_check=acc_check,
            jerk_check=jerk_check,
        )

        return result
