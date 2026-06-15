from evaluation.core import BaseMetric, BaseMetricResult
import pandas as pd
from dataclasses import dataclass
from typing import Optional


@dataclass
class FctaResult(BaseMetricResult):
    """FCTA 和 FCTB 评估结果"""

    fcta_active: bool = False
    fcta_direction: str = ""

    fctb_brake: bool = False
    fctb_brake_direction: str = ""
    fctb_decel: Optional[float] = None

    target_ttc: Optional[float] = None
    target_x: Optional[float] = None
    target_y: Optional[float] = None


class FctaMetric(BaseMetric[FctaResult]):
    RESULT_TYPE = FctaResult
    DESC = "FCTA 和 FCTB 激活评估"
    TOPICS = ["/tap/as_display", "/tap/as_cmd"]

    TABLES = {
        "/tap/as_display": [
            "header.seq",
            "cta.fctaLeftWarn",
            "cta.fctaRightWarn",
            "cta.targetFcta.posX",
            "cta.targetFcta.posY",
            "cta.targetFcta.ttc",
        ],
        "/tap/as_cmd": [
            "header.seq",
            "ctb.fctbDecReq",
            "ctb.fctbCollisionDir",
        ],
    }

    CHARTS = {
        "FCTA_LEFT_COLUMNS": ["fctaLeftWarn"],
        "FCTA_RIGHT_COLUMNS": ["fctaRightWarn"],
        "FCTA_TARGETFCTA_COLUMNS": ["targetFcta.posX", "targetFcta.posY"],
        "FCTA_TTC_COLUMNS": ["targetFcta.ttc"],
        "FCTB_Req_COLUMNS": ["fctbDecReq"],
        "FCTB_DIR_COLUMNS": ["fctbCollisionDir"],
    }

    def eval(self) -> FctaResult:
        display_table = self.table("/tap/as_display", remapping=False)
        cmd_table = self.table("/tap/as_cmd", remapping=False)

        # 获取字段
        left_warn = display_table["cta.fctaLeftWarn"]
        right_warn = display_table["cta.fctaRightWarn"]
        pos_x = display_table["cta.targetFcta.posX"]
        pos_y = display_table["cta.targetFcta.posY"]
        ttc = display_table["cta.targetFcta.ttc"]

        dec_req = cmd_table["ctb.fctbDecReq"]
        collision_dir = cmd_table["ctb.fctbCollisionDir"]

        # 判断 FCTA 是否触发
        left_triggered = (left_warn >= 1).any()
        right_triggered = (right_warn >= 1).any()

        # 单侧触发才会显示警告
        if left_triggered:
            fcta_direction = "左侧警告"
        elif right_triggered:
            fcta_direction = "右侧警告"
        else:
            fcta_direction = "无警告"

        # 只要左侧或右侧触发就认为 FCTA 触发
        fcta_triggered = bool(left_triggered or right_triggered)

        # 判断 FCTB 是否触发（1=左，2=右）
        fctb_left = (collision_dir == 1).any()
        fctb_right = (collision_dir == 2).any()

        if fctb_left:
            fctb_direction = "左侧制动"
        elif fctb_right:
            fctb_direction = "右侧制动"
        else:
            fctb_direction = "无制动"

        # 只要左侧或右侧触发就认为 FCTB 触发
        fctb_triggered = bool(fctb_left or fctb_right)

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
            passed=fcta_triggered or fctb_triggered,
            fcta_active=fcta_triggered,
            fcta_direction=fcta_direction,
            fctb_brake=fctb_triggered,
            fctb_brake_direction=fctb_direction,
            fctb_decel=decel_val,
            target_ttc=target_ttc,
            target_x=target_x,
            target_y=target_y,
        )
        return result
