from evaluation.core import BaseMetric, BaseMetricResult
import pandas as pd
from dataclasses import dataclass
from typing import Optional


@dataclass
class RctaResult(BaseMetricResult):
    """RCTA 和 RCTB 评估结果"""

    rcta_active: bool = False
    rcta_direction: str = ""

    rctb_brake: bool = False
    rctb_brake_direction: str = ""
    rctb_decel: Optional[float] = None

    target_ttc: Optional[float] = None
    target_x: Optional[float] = None
    target_y: Optional[float] = None


class RctaMetric(BaseMetric[RctaResult]):
    RESULT_TYPE = RctaResult
    DESC = "RCTA 和 RCTB 激活评估"
    TOPICS = ["/tap/as_display", "/tap/as_cmd"]

    TABLES = {
        "/tap/as_display": [
            "header.seq",
            "cta.rctaLeftWarn",
            "cta.rctaRightWarn",
            "cta.targetRcta.posX",
            "cta.targetRcta.posY",
            "cta.targetRcta.ttc",
        ],
        "/tap/as_cmd": [
            "header.seq",
            "ctb.rctbDecReq",
            "ctb.rctbCollisionDir",
        ],
    }

    CHARTS = {
        "RCTA_LEFT_COLUMNS": ["rctaLeftWarn"],
        "RCTA_RIGHT_COLUMNS": ["rctaRightWarn"],
        "RCTA_TARGETRCTA_COLUMNS": ["targetRcta.posX", "targetRcta.posY"],
        "RCTA_TTC_COLUMNS": ["targetRcta.ttc"],
        "RCTB_Req_COLUMNS": ["rctbDecReq"],
        "RCTB_DIR_COLUMNS": ["rctbCollisionDir"],
    }

    def eval(self) -> RctaResult:
        display_table = self.table("/tap/as_display", remapping=False)
        cmd_table = self.table("/tap/as_cmd", remapping=False)

        # 获取字段
        left_warn = display_table["cta.rctaLeftWarn"]
        right_warn = display_table["cta.rctaRightWarn"]
        pos_x = display_table["cta.targetRcta.posX"]
        pos_y = display_table["cta.targetRcta.posY"]
        ttc = display_table["cta.targetRcta.ttc"]

        dec_req = cmd_table["ctb.rctbDecReq"]
        collision_dir = cmd_table["ctb.rctbCollisionDir"]

        # 判断 rCTA 是否触发
        left_triggered = (left_warn >= 1).any()
        right_triggered = (right_warn >= 1).any()

        # 单侧触发才会显示警告
        if left_triggered:
            rcta_direction = "左侧警告"
        elif right_triggered:
            rcta_direction = "右侧警告"
        else:
            rcta_direction = "无警告"

        # 只要左侧或右侧触发就认为 rCTA 触发
        rcta_triggered = bool(left_triggered or right_triggered)

        # 判断 FCTB 是否触发（1=左，2=右）
        rctb_left = (collision_dir == 1).any()
        rctb_right = (collision_dir == 2).any()

        if rctb_left:
            rctb_direction = "左侧制动"
        elif rctb_right:
            rctb_direction = "右侧制动"
        else:
            rctb_direction = "无制动"

        # 只要左侧或右侧触发就认为 FCTB 触发
        rctb_triggered = bool(rctb_left or rctb_right)

        # 获取制动减速度（负值）
        neg_decel = dec_req[dec_req < 0]
        if not neg_decel.empty:
            decel_val = neg_decel.iloc[0]
            trigger_idx = neg_decel.index[0]

            target_x = round(pos_x.loc[trigger_idx], 2) if trigger_idx in pos_x.index else None
            target_y = round(pos_y.loc[trigger_idx], 2) if trigger_idx in pos_y.index else None
            target_ttc = round(ttc.loc[trigger_idx], 2) if trigger_idx in ttc.index else None
        else:
            decel_val = None
            target_x = None
            target_y = None
            target_ttc = None

        result = self.create_result(
            passed=rcta_triggered or rctb_triggered,
            rcta_active=rcta_triggered,
            rcta_direction=rcta_direction,
            rctb_brake=rctb_triggered,
            rctb_brake_direction=rctb_direction,
            rctb_decel=decel_val,
            target_ttc=target_ttc,
            target_x=target_x,
            target_y=target_y,
        )
        return result
