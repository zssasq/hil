from evaluation.core import BaseMetric, BaseMetricResult
from evaluation.core.field import count_field, mean_field, min_field, max_field, first_field, last_field, custom_field
import pandas as pd
from typing import Optional
from dataclasses import dataclass


@dataclass
class RCWResult(BaseMetricResult):
    """RCW 评估结果"""

    active: bool = False
    trigger_ttc: Optional[float] = None
    trigger_x: Optional[float] = None
    trigger_y: Optional[float] = None
    max_speed_kmh: float = 0.0


class RCWMetric(BaseMetric[RCWResult]):
    RESULT_TYPE = RCWResult
    DESC = "RCW（后向碰撞预警）激活评估"
    TOPICS = ["/tap/as_display", "/mcu/vehicle"]

    TABLES = {
        "/tap/as_display": [
            "header.seq",
            "rcw.rcwCollisionWarn",
            "rcw.targetRcw.ttc",
            "rcw.targetRcw.posX",
            "rcw.targetRcw.posY",
        ],
        "/mcu/vehicle": ["vehSpdDrvnAvg", "longAccel"],
    }

    CHARTS = {
        "RCW_COLUMNS": ["rcwCollisionWarn"],
        "TTC_COLUMNS": ["targetRcw.ttc"],
        "OBJECT_COLUMNS": ["targetRcw.posX", "targetRcw.posY"],
        "VehicleInfo": ["vehSpdDrvnAvg", "longAccel"],
    }

    def eval(self) -> RCWResult:
        # 获取 /tap/as_display 和 /mcu/vehicle 的数据
        table = self.table("/tap/as_display", remapping=False)

        # RCW 是否触发
        rcw_status = table["rcw.rcwCollisionWarn"] == 1  # 触发警告
        rcw_active = bool(rcw_status.any())  # 判断是否有任何一帧触发

        # 获取触发时的 TTC、X 和 Y 坐标
        trigger_ttc = trigger_x = trigger_y = None
        if rcw_active:
            idx = (table["rcw.rcwCollisionWarn"] == 1).idxmax()  # 获取触发警告的帧
            trigger_ttc = table.loc[idx, "rcw.targetRcw.ttc"] if "rcw.targetRcw.ttc" in table.columns else None
            trigger_x = table.loc[idx, "rcw.targetRcw.posX"] if "rcw.targetRcw.posX" in table.columns else None
            trigger_y = table.loc[idx, "rcw.targetRcw.posY"] if "rcw.targetRcw.posY" in table.columns else None

        # 获取自车最大车速
        max_speed = self.dataset.column("/mcu/vehicle", "vehSpdDrvnAvg").max()

        def round2(x):
            return round(x, 2) if x is not None else None

        # 结果输出
        result = self.create_result(
            passed=rcw_active,
            active=rcw_active,
            trigger_ttc=trigger_ttc,
            trigger_x=round2(trigger_x),
            trigger_y=round2(trigger_y),
            max_speed_kmh=round2(max_speed),
        )
        return result
