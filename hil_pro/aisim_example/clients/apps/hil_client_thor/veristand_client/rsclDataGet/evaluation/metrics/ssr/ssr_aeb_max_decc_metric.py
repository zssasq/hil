from dataclasses import dataclass
from pathlib import Path
from typing import List, Dict, Any, Optional
from evaluation.core import BaseMetric, BaseMetricResult
from evaluation.core.field import count_field, mean_field, min_field, max_field, first_field, last_field, custom_field

import pandas as pd


@dataclass
class AebMaxDeccResult(BaseMetricResult):
    """AEB 最大减速度评估结果"""

    aeb_active: bool = False
    max_decc_80kph: Optional[float] = None
    max_decc_60kph_80kph: Optional[float] = None
    max_decc_0_60kph: Optional[float] = None


class AebMaxDeccMetric(BaseMetric[AebMaxDeccResult]):
    """AEB 最大减速度评估 （ssr_a_0150_01）"""

    RESULT_TYPE = AebMaxDeccResult
    DESC = "AEB 最大减速度评估"
    TOPICS = ["/tap/as_cmd", "/mcu/vehicle_processing"]

    TABLES = {
        "/tap/as_cmd": ["lgsf.aebStatus", "lgsf.aebTarDec"],
        "/mcu/vehicle_processing": ["vehicleSpd"],
    }

    CHARTS = {}

    def eval(self) -> AebMaxDeccResult:
        """
        执行评估逻辑

        Returns:
            评估结果
        """

        tap_cmd = self.table("/tap/as_cmd", remapping=True)
        mcu_vehicle = self.table("/mcu/vehicle_processing", remapping=True)

        if tap_cmd.empty:
            return self.eval_error("tap_cmd is empty")
        if mcu_vehicle.empty:
            return self.eval_error("mcu_vehicle is empty")

        aeb_status = tap_cmd["aebStatus"]

        aeb_active_mask = aeb_status == 6
        aeb_active = aeb_active_mask.any()
        if not aeb_active:
            return self.eval_error("AEB is not active")

        tap_cmd_aeb_active = tap_cmd.loc[aeb_active_mask]

        ts_range_aeb_active = tap_cmd.loc[aeb_active_mask, "timestamp"]

        mcu_vehicle = mcu_vehicle.loc[
            mcu_vehicle["timestamp"].between(ts_range_aeb_active.iloc[0], ts_range_aeb_active.iloc[-1])
        ]
        if mcu_vehicle.empty:
            return self.eval_error("vehicle data is empty in the range of AEB active")

        merged_data = pd.merge_asof(tap_cmd_aeb_active, mcu_vehicle, on="timestamp", direction="backward")

        merged_data["speed_kph"] = merged_data["vehicleSpd"] * 3.6

        speed_mask = merged_data["vehicleSpd"] > 80 / 3.6
        max_dec1 = merged_data.loc[speed_mask, "aebTarDec"].min()

        speed_mask = merged_data["vehicleSpd"].between(60 / 3.6, 80 / 3.6, inclusive="right")
        max_dec2 = merged_data.loc[speed_mask, "aebTarDec"].min()

        speed_mask = merged_data["vehicleSpd"] <= 60 / 3.6
        max_dec3 = merged_data.loc[speed_mask, "aebTarDec"].min()

        passed = bool(
            (pd.isna(max_dec1) or max_dec1 < 0.4)
            and (pd.isna(max_dec2) or max_dec2 < 0.8)
            and (pd.isna(max_dec3) or max_dec3 < 1)
        )

        self.add_chart(merged_data, "aeb_tar_dec", x="timestamp", y=["aebTarDec"])
        self.add_chart(merged_data, "vehicle_speed", x="timestamp", y=["vehicleSpd"])
        self.add_chart(merged_data, "speed_kph", x="timestamp", y=["speed_kph"])

        result = self.create_result(
            passed=passed,
            aeb_active=aeb_active,
            max_decc_80kph=max_dec1,
            max_decc_60kph_80kph=max_dec2,
            max_decc_0_60kph=max_dec3,
        )

        return result
