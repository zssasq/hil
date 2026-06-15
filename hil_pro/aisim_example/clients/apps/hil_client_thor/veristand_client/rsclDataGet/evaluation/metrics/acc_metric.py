import pandas as pd
from evaluation.core import BaseMetric, BaseMetricResult
from dataclasses import dataclass


@dataclass
class ACCResult(BaseMetricResult):
    """ACC 评估结果"""

    acc_active: bool = False


class ACCMetric(BaseMetric[ACCResult]):
    RESULT_TYPE = ACCResult

    DESC = "acc测试分析"
    TOPICS = [
        "/mcu/state_machine",
        "/mcu/vehicle_processing",
        "/decision_planning/planning_state",
        "/perception/fusion/object",
        "/canbus/vehicle_report",
    ]

    TABLES = {
        "/mcu/state_machine": ["timestamp", "mcuStateMachene"],
        "/mcu/vehicle_processing": ["timestamp", "vehicleSpd", "setSpeed"],
        "/decision_planning/planning_state": ["timestamp", "cIPV"],
        "/perception/fusion/object": [
            "timestamp",
            "perceptionObjectList.trackId",
            "perceptionObjectList.motionInfo.center.x",
            "perceptionObjectList.motionInfo.velocity.x",
        ],
        "/canbus/vehicle_report": ["timestamp", "misc.doorFl", "misc.driverSeatBeltst"],
    }
    CHARTS = {
        "acc_st": ["mcuStateMachene"],
        "speed": ["vehicleSpd", "setSpeed", "velocity.x[0]", "velocity.x[1]"],
        # "can": ["doorFl","driverSeatBeltst"],
        "relativedistance": ["center.x[0]", "center.x[1]"],
        # "object_1": ["center.x[1]"],
    }

    def eval(self) -> ACCResult:
        accst = self.table("/mcu/state_machine", remapping=False)
        acc_status = accst["mcuStateMachene"] == 4
        acc_active = bool(acc_status.any())

        spd = self.table("/mcu/vehicle_processing", remapping=False)

        # if acc_active:
        #     active_indices = acc_status[acc_status].index
        #     active_vehicle_spd = spd.loc[active_indices, "vehicleSpd"] * 3.6
        #     active_set_speed = spd.loc[active_indices, "setSpeed"]  * 3.6
        #     speed_error = active_set_speed - active_vehicle_spd
        result = self.create_result(
            acc_active=acc_active,
            passed=acc_active,
        )
        return result
