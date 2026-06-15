from evaluation.core import BaseMetric, BaseMetricResult
from dataclasses import dataclass


@dataclass
class HNOPResult(BaseMetricResult):
    """HNOP 评估结果"""

    hnop_active: bool = False


class HNOPMetric(BaseMetric[HNOPResult]):
    RESULT_TYPE = HNOPResult
    DESC = "hnop测试分析"
    TOPICS = [
        "/mcu/state_machine",
        "/mcu/vehicle_processing",
        "/decision_planning/planning_state",
        "/perception/fusion/object",
        "/canbus/vehicle_report",
        "/amap/nav_realtime/info",
    ]

    TABLES = {
        "/mcu/state_machine": ["timestamp", "mcuStateMachene"],
        "/mcu/vehicle_processing": ["timestamp", "vehicleSpd", "setSpeed", "longitudinalAccel", "latAccel"],
        "/decision_planning/planning_state": [
            "timestamp",
            "cIPV",
            "laneChangeState.hmiChangingState",
            "laneChangeState.hmiLaneBiasFlag",
        ],
        "/perception/fusion/object": [
            "timestamp",
            "perceptionObjectList.trackId",
            "perceptionObjectList.motionInfo.center.x",
            "perceptionObjectList.motionInfo.center.y",
            "perceptionObjectList.motionInfo.velocity.x",
        ],
        "/canbus/vehicle_report": ["timestamp", "misc.doorFl", "misc.driverSeatBeltst", "steering.angleActual"],
        "/amap/nav_realtime/info": ["timestamp", "naviType"],
    }
    CHARTS = {
        "hnop_st--active=10": ["mcuStateMachene"],
        "speed--m/s": [
            "vehicleSpd",
            "setSpeed",
            "velocity.x[0]",
            "velocity.x[1]",
            "velocity.x[2]",
            "velocity.x[3]",
            "velocity.x[4]",
            "velocity.x[5]",
        ],
        "accel": ["longitudinalAccel", "latAccel"],
        "relativedistance--x": [
            "center.x[0]",
            "center.x[1]",
            "center.x[2]",
            "center.x[3]",
            "center.x[4]",
            "center.x[5]",
        ],
        "relativedistance--y": ["y[0]", "y[1]", "y[2]", "y[3]", "y[4]", "y[5]"],
        "steeringangle": ["angleActual"],
        "lateraction": ["hmiChangingState", "hmiLaneBiasFlag"],
        "amap_nav_realtime_info": ["naviType"],
    }

    def eval(self) -> HNOPResult:
        hnopst = self.table("/mcu/state_machine", remapping=False)
        hnop_status = hnopst["mcuStateMachene"] == 10
        hnop_active = bool(hnop_status.any())

        result = self.create_result(
            hnop_active=hnop_active,
            passed=hnop_active,
        )

        return result
