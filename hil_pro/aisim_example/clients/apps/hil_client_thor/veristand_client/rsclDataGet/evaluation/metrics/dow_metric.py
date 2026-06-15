from evaluation.core import BaseMetric, BaseMetricResult

import pandas as pd
from typing import List, Optional
from dataclasses import dataclass


@dataclass
class DowResult(BaseMetricResult):
    """Dow 评估结果"""

    active: bool = False
    trigger_direction: str = ""
    trigger_left_level: Optional[int] = None
    trigger_right_level: Optional[int] = None

    trigger_left_x: Optional[float] = None
    trigger_left_y: Optional[float] = None
    trigger_left_vx: Optional[float] = None
    trigger_left_vy: Optional[float] = None
    trigger_left_ttc: Optional[float] = None
    left_door_opened_l1: Optional[bool] = None
    left_up_lvl2: Optional[bool] = None

    trigger_right_x: Optional[float] = None
    trigger_right_y: Optional[float] = None
    trigger_right_vx: Optional[float] = None
    trigger_right_vy: Optional[float] = None
    trigger_right_ttc: Optional[float] = None
    right_door_opened_l1: Optional[bool] = None
    right_up_lvl2: Optional[bool] = None

    trigger_lvl1_ok: Optional[bool] = None
    trigger_lvl2_ok: Optional[bool] = None


class DowMetric(BaseMetric[DowResult]):
    RESULT_TYPE = DowResult
    DESC = "Dow"
    TOPICS = ["/tap/as_display", "/canbus/vehicle_report"]

    TABLES = {
        "/tap/as_display": [
            "header.seq",
            "dow.dowLeftWarn",
            "dow.dowRightWarn",
            "dow.targetDow.ttc",
            "dow.targetDow.posX",
            "dow.targetDow.posY",
            "dow.targetDow.spdX",
            "dow.targetDow.spdY",
        ],
        "/canbus/vehicle_report": [
            "header.seq",
            "misc.doorFl",
            "misc.doorFr",
            "misc.doorRl",
            "misc.doorRr",
        ],
    }

    CHARTS = {
        "BSD_LEFT_STS": ["dowLeftWarn", "doorFl", "doorRl"],
        "BSD_RIGHT_STS": ["dowRightWarn", "doorFr", "doorRr"],
        "DOW_TTC_COLUMNS": ["ttc"],
        "DOW_LGSAFE_COLUMNS": ["posX", "posY"],
        "DOW_SPD_COLUMNS": ["spdX", "spdY"],
    }

    # ---------------- 主评估入口 ----------------
    def eval(self) -> DowResult:
        # ---------- 工具 ----------
        def _get_xyspd(table, row):
            if row is None or "posX" not in table.columns:
                return None, None, None, None, None
            x = table.loc[row, "posX"]
            if pd.isna(x) or x == 0:
                return None, None, None, None, None
            y = table.loc[row, "posY"]
            sx = table.loc[row, "spdX"]
            sy = table.loc[row, "spdY"]
            ttc = table.loc[row, "ttc"]
            return x, y, sx, sy, ttc

        def _first_ge1(series):
            return (series >= 1).idxmax() if (series >= 1).any() else None

        # ---------- 数据 ----------
        table = self.table("/tap/as_display", remapping=True)
        vehicle = self.table("/canbus/vehicle_report", remapping=True)

        left_lvl = (
            pd.to_numeric(table["dowLeftWarn"], errors="coerce").dropna().astype("Int64").unique().tolist()
            if "dowLeftWarn" in table.columns
            else [0]
        )
        right_lvl = (
            pd.to_numeric(table["dowRightWarn"], errors="coerce").dropna().astype("Int64").unique().tolist()
            if "dowRightWarn" in table.columns
            else [0]
        )

        left_trigger = any(x >= 1 for x in left_lvl)
        right_trigger = any(x >= 1 for x in right_lvl)
        direction = (
            "双侧都有触发"
            if left_trigger and right_trigger
            else "左侧触发" if left_trigger else "右侧触发" if right_trigger else "无触发"
        )

        left_idx = (table["dowLeftWarn"] >= 1).idxmax() if left_trigger else None
        right_idx = (table["dowRightWarn"] >= 1).idxmax() if right_trigger else None
        left_x, left_y, left_sx, left_sy, left_ttc = _get_xyspd(table, left_idx)
        right_x, right_y, right_sx, right_sy, right_ttc = _get_xyspd(table, right_idx)

        left1_idx = _first_ge1(table["dowLeftWarn"])
        right1_idx = _first_ge1(table["dowRightWarn"])

        # ==================== 一级条件判定（带原因） ====================
        def _lvl1_detail(trigger, y, sx, ttc):
            if not trigger:
                return False, "无触发"
            if y is None or sx is None or ttc is None:
                return False, "目标字段缺失"
            reasons = []
            if abs(y) >= 3.5:
                reasons.append("横向距离≥3.5m")
            if sx * 3.6 <= 5:
                reasons.append("目标车速≤5km/h")
            if ttc > 2.5:
                reasons.append("TTC>2.5s")
            if not reasons:
                return True, "pass"
            return False, "；".join(reasons)

        left_lvl1_ok, left_lvl1_desc = _lvl1_detail(left_trigger, left_y, left_sx, left_ttc)
        right_lvl1_ok, right_lvl1_desc = _lvl1_detail(right_trigger, right_y, right_sx, right_ttc)

        # 一级最终状态
        lvl1_final = (
            "pass" if (left_lvl1_ok or right_lvl1_ok) else (left_lvl1_desc if not right_lvl1_ok else right_lvl1_desc)
        )

        # ==================== 车门 1 级后打开判定 ====================
        left_door_opened_after_l1 = False
        if left1_idx is not None:
            ts_l1 = table.loc[left1_idx, "timestamp"]
            left_door_opened_after_l1 = (
                (vehicle[vehicle["timestamp"] >= ts_l1][["doorFl", "doorRl"]] == True).any().any()
            )

        right_door_opened_after_l1 = False
        if right1_idx is not None:
            ts_r1 = table.loc[right1_idx, "timestamp"]
            right_door_opened_after_l1 = (
                (vehicle[vehicle["timestamp"] >= ts_r1][["doorFr", "doorRr"]] == True).any().any()
            )

        # ==================== 二级失败细节 ====================
        left_no_door_after_l1 = False
        left_no_lvl2_after_door = False
        right_no_door_after_l1 = False
        right_no_lvl2_after_door = False

        ONE_SEC_NS = 1_000_000_000

        # ---------- 左侧 ----------
        if left_lvl1_ok:
            ts_l1 = table.loc[left1_idx, "timestamp"]
            left_door_open = (vehicle[vehicle["timestamp"] >= ts_l1][["doorFl", "doorRl"]] == True).any().any()
            if not left_door_open:
                left_no_door_after_l1 = True
            else:
                door_ts = (
                    vehicle[vehicle["timestamp"] >= ts_l1]
                    .loc[vehicle[["doorFl", "doorRl"]].any(axis=1), "timestamp"]
                    .iloc[0]
                )
                left_no_lvl2_after_door = (
                    table[
                        (table["timestamp"] >= door_ts)
                        & (table["timestamp"] <= door_ts + ONE_SEC_NS)
                        & (table["dowLeftWarn"] >= 2)
                    ].shape[0]
                    == 0
                )

        # ---------- 右侧 ----------
        if right_lvl1_ok:
            ts_r1 = table.loc[right1_idx, "timestamp"]
            right_door_open = (vehicle[vehicle["timestamp"] >= ts_r1][["doorFr", "doorRr"]] == True).any().any()
            if not right_door_open:
                right_no_door_after_l1 = True
            else:
                door_ts = (
                    vehicle[vehicle["timestamp"] >= ts_r1]
                    .loc[vehicle[["doorFr", "doorRr"]].any(axis=1), "timestamp"]
                    .iloc[0]
                )
                right_no_lvl2_after_door = (
                    table[
                        (table["timestamp"] >= door_ts)
                        & (table["timestamp"] <= door_ts + ONE_SEC_NS)
                        & (table["dowRightWarn"] >= 2)
                    ].shape[0]
                    == 0
                )

        # ==================== 二级最终判定 ====================
        if lvl1_final != "pass":
            lvl2_final = "fail"
        else:
            fail_reason = []
            if left_lvl1_ok:
                if left_no_door_after_l1:
                    fail_reason.append("左侧1级后车门未开")
                elif left_no_lvl2_after_door:
                    fail_reason.append("左侧开门后1s内未升2级")
            if right_lvl1_ok:
                if right_no_door_after_l1:
                    fail_reason.append("右侧1级后车门未开")
                elif right_no_lvl2_after_door:
                    fail_reason.append("右侧开门后1s内未升2级")
            lvl2_final = "pass" if not fail_reason else "；".join(fail_reason)

        def round2(x):
            return round(x, 2) if x is not None else None

        # ==================== 结果输出 ====================
        result = self.create_result(
            passed=bool(left_trigger or right_trigger),
            active=bool(left_trigger or right_trigger),
            trigger_direction=direction,
            trigger_left_level=left_lvl,
            trigger_right_level=right_lvl,
            trigger_left_x=round2(left_x),
            trigger_left_y=round2(left_y),
            trigger_left_vx=round2(left_sx),
            trigger_left_vy=round2(left_sy),
            trigger_left_ttc=round2(left_ttc),
            left_door_opened_l1=left_door_opened_after_l1,
            left_up_lvl2=left_no_lvl2_after_door,
            trigger_right_x=round2(right_x),
            trigger_right_y=round2(right_y),
            trigger_right_vx=round2(right_sx),
            trigger_right_vy=round2(right_sy),
            trigger_right_ttc=round2(right_ttc),
            right_door_opened_l1=right_door_opened_after_l1,
            right_up_lvl2=right_no_lvl2_after_door,
            trigger_lvl1_ok=lvl1_final,
            trigger_lvl2_ok=lvl2_final,
        )
        return result
