from evaluation.core import BaseMetric, BaseMetricResult

import pandas as pd
import numpy as np
from typing import List, Optional
from dataclasses import dataclass


@dataclass
class BsdResult(BaseMetricResult):
    """Bsd 评估结果"""

    bsd_active: bool = False
    bsc_active: bool = False
    trigger_direction: str = ""

    trigger_left_level: Optional[int] = None
    trigger_left_x: Optional[float] = None
    trigger_left_y: Optional[float] = None
    trigger_left_vx: Optional[float] = None
    trigger_left_vy: Optional[float] = None
    trigger_left_ttc: Optional[float] = None

    trigger_right_level: Optional[int] = None
    trigger_right_x: Optional[float] = None
    trigger_right_y: Optional[float] = None
    trigger_right_vx: Optional[float] = None
    trigger_right_vy: Optional[float] = None
    trigger_right_ttc: Optional[float] = None

    trigger_turn_light: Optional[str] = None
    trigger_lvl1_ok: Optional[bool] = None
    trigger_lvl2_ok: Optional[bool] = None


class BsdMetric(BaseMetric[BsdResult]):
    RESULT_TYPE = BsdResult
    DESC = "Bsd激活评估"
    TOPICS = ["/tap/as_display", "/mcu/vehicle_processing"]

    TABLES = {
        "/tap/as_display": [
            "header.seq",
            "bsd.bsdWarnLeft",
            "bsd.bsdWarnRight",
            "bsd.bscSound",
            "bsd.targetBsd.ttc",
            "bsd.targetBsd.posX",
            "bsd.targetBsd.posY",
            "bsd.targetBsd.spdX",
            "bsd.targetBsd.spdY",
            "bsd.targetLca.ttc",
            "bsd.targetLca.posX",
            "bsd.targetLca.posY",
            "bsd.targetLca.spdX",
            "bsd.targetLca.spdY",
        ],
        "/mcu/vehicle_processing": ["turningLightSignal", "vehicleSpd"],
    }

    CHARTS = {
        "BSD_LEFT_RIGHT_STS": ["bsdWarnLeft", "bsdWarnRight", "bscSound", "turningLightSignal"],
        "LEFT_TTC_COLUMNS": ["targetBsd.ttc"],
        "LEFT_LGSAFE_COLUMNS": ["targetBsd.posX", "targetBsd.posY"],
        "LEFT_SPD_COLUMNS": ["targetBsd.spdX", "targetBsd.spdY"],
        "RIGHT_TTC_COLUMNS": ["targetLca.ttc"],
        "RIGHT_LGSAFE_COLUMNS": ["targetLca.posX", "targetLca.posY"],
        "RIGHT_SPD_COLUMNS": ["targetLca.spdX", "targetLca.spdY"],
    }

    def eval(self) -> BsdResult:
        # 2. 工具函数：按列前缀取一行数据
        def _get_xyspd(table, row, prefix):
            if row is None or f"{prefix}.posX" not in table.columns:
                return None, None, None, None, None
            x = table.loc[row, f"{prefix}.posX"]
            if pd.isna(x) or x == 0:  # 你也可以去掉“==0”判断
                return None, None, None, None, None
            y = table.loc[row, f"{prefix}.posY"]
            sx = table.loc[row, f"{prefix}.spdX"]
            sy = table.loc[row, f"{prefix}.spdY"]
            ttc = table.loc[row, f"{prefix}.ttc"]
            return x, y, sx, sy, ttc

        def unique_levels(df, col: str) -> List[int]:
            if col not in df.columns:
                return [0]
            s = pd.to_numeric(df[col], errors="coerce").dropna().astype("Int64")
            return s.unique().tolist() if not s.empty else [0]
            # 把不足条件写进字符串

        def lvl1_desc(trigger: bool, ok: bool, y, sx, ttc, ego_vx=0.0):
            if not trigger:
                return "无触发"
            if ok:
                return "pass"
            cond = []
            if y is None or abs(y) >= 5:
                cond.append("横向距离≥5m")
            if sx is None or sx <= ego_vx:
                cond.append("目标车速≤自车")
            if ttc is None or ttc > 3.5:
                cond.append("TTC>3.5s")
            return "；".join(cond) if cond else "pass"

        def _has_lvl2(series):  # 是否有 2 级触发
            return (series >= 2).any()

        table = self.table("/tap/as_display", remapping=True)
        vehicle = self.table("/mcu/vehicle_processing", remapping=True)
        left_lvl = unique_levels(table, "bsdWarnLeft")
        right_lvl = unique_levels(table, "bsdWarnRight")
        bsc_active = bool("bscSound" and (table["bscSound"] == 1).any())
        left_trigger = any(x >= 1 for x in left_lvl)
        right_trigger = any(x >= 1 for x in right_lvl)
        ego_vx_kmh = 0.0
        if left_trigger and right_trigger:
            direction = "双侧触发"
        elif left_trigger:
            direction = "左侧触发"
        elif right_trigger:
            direction = "右侧触发"
        else:
            direction = "无触发"

        # 1. 左右第一次触发时刻
        left_idx = (table["bsdWarnLeft"] >= 1).idxmax() if left_trigger else None
        right_idx = (table["bsdWarnRight"] >= 1).idxmax() if right_trigger else None

        # 3. 左右各自取数
        left_x, left_y, left_sx, left_sy, left_ttc = _get_xyspd(table, left_idx, "targetBsd")
        right_x, right_y, right_sx, right_sy, right_ttc = _get_xyspd(table, right_idx, "targetLca")

        # 4. 灯光逻辑只跟“最早触发”有关，保持原代码即可
        def _first_ge1(series):
            return (series >= 1).idxmax() if (series >= 1).any() else None

        def _last_ge2(series):
            return (series >= 2).idxmax() if (series >= 2).any() else None

        left1_idx = _first_ge1(table["bsdWarnLeft"])
        right1_idx = _first_ge1(table["bsdWarnRight"])
        left2_idx = _last_ge2(table["bsdWarnLeft"])
        right2_idx = _last_ge2(table["bsdWarnRight"])

        lvl1_start = min((x for x in [left1_idx, right1_idx] if x is not None), default=None)
        lvl2_end = max((x for x in [left2_idx, right2_idx] if x is not None), default=None)

        left_has_lvl2 = _has_lvl2(table["bsdWarnLeft"])
        right_has_lvl2 = _has_lvl2(table["bsdWarnRight"])

        # 取 2 级触发的起止时刻（与原来一致）
        left2_idx = _last_ge2(table["bsdWarnLeft"])
        right2_idx = _last_ge2(table["bsdWarnRight"])
        lvl2_start = min((x for x in [left1_idx, right1_idx] if x is not None), default=None)
        lvl2_end = max((x for x in [left2_idx, right2_idx] if x is not None), default=None)

        # 默认二级结果
        left_lvl2_ok = False
        right_lvl2_ok = False
        turn_light_at_trigger = "无2级触发"
        lvl2_final = "无2级触发"

        if lvl2_start is not None and lvl2_end is not None:
            ts_start = table.loc[lvl2_start, "timestamp"]
            ts_end = table.loc[lvl2_end, "timestamp"]
            if ts_start > ts_end:  # 容错
                ts_start, ts_end = ts_end, ts_start

            # 取区间内灯光值
            vehicle_df = vehicle[["timestamp", "turningLightSignal"]].dropna()
            window_vals = vehicle_df[(vehicle_df["timestamp"] >= ts_start) & (vehicle_df["timestamp"] <= ts_end)][
                "turningLightSignal"
            ].unique()

            left_turn = 1 in window_vals  # 左打灯
            right_turn = 3 in window_vals  # 右打灯

            # 左右分别判定
            if left_has_lvl2:
                left_lvl2_ok = left_turn
            if right_has_lvl2:
                right_lvl2_ok = right_turn

            # 拼文字
            if left_turn and right_turn:
                turn_light_at_trigger = "左右都有打开"
            elif left_turn:
                turn_light_at_trigger = "左打灯"
            elif right_turn:
                turn_light_at_trigger = "右打灯"
            else:
                turn_light_at_trigger = "无打灯"

            # 最终二级结论
            if left_lvl2_ok or right_lvl2_ok:
                lvl2_final = "pass"
            else:
                fail_reason = []
                if left_has_lvl2 and not left_turn:
                    fail_reason.append("左2级触发但无左打灯")
                if right_has_lvl2 and not right_turn:
                    fail_reason.append("右2级触发但无右打灯")
                lvl2_final = "；".join(fail_reason) if fail_reason else "无打灯"

                if lvl1_start is not None:  # first_idx 已是最早触发时刻
                    ts_trigger = table.loc[lvl1_start, "timestamp"]
                    # 在 vehicle 表里找离触发时刻最近的一条车速
                    vehicle_df = vehicle[["timestamp", "vehicleSpd"]].dropna()
                    if not vehicle_df.empty:
                        # 最近时间匹配
                        idx_nearest = (vehicle_df["timestamp"] - ts_trigger).abs().idxmin()
                        ego_vx_kmh = vehicle_df.loc[idx_nearest, "vehicleSpd"]

        left_lvl1_ok = False
        right_lvl1_ok = False
        if left_trigger and left_ttc is not None and left_x is not None and left_sx is not None:
            # 横向距离绝对值 < 5 m
            lat_ok = abs(left_y) < 5 if left_y is not None else False
            # 目标纵向车速 > 自车车速（自车车速这里用 0 占位，你可以换成真实车速）                     # TODO: 换成实际自车 vx
            spd_ok = left_sx > ego_vx_kmh
            # TTC < 3.5 s
            ttc_ok = left_ttc < 3.5
            left_lvl1_ok = lat_ok and spd_ok and ttc_ok

        if right_trigger and right_ttc is not None and right_x is not None and right_sx is not None:
            lat_ok = abs(right_y) < 5 if right_y is not None else False
            spd_ok = right_sx > ego_vx_kmh
            ttc_ok = right_ttc < 3.5
            right_lvl1_ok = lat_ok and spd_ok and ttc_ok
        left_lvl1_desc = lvl1_desc(left_trigger, left_lvl1_ok, left_y, left_sx, left_ttc)
        right_lvl1_desc = lvl1_desc(right_trigger, right_lvl1_ok, right_y, right_sx, right_ttc)
        # 双侧只要有一侧 pass 就算整体 pass
        lvl1_final = "pass" if (left_lvl1_ok or right_lvl1_ok) else left_lvl1_desc + " | " + right_lvl1_desc

        def round2(x):
            return round(x, 2) if x is not None else None

        # ---------------- 结果字典 ----------------
        result = self.create_result(
            passed=bool(left_trigger or right_trigger),
            bsd_active=bool(left_trigger or right_trigger),
            bsc_active=bsc_active,
            trigger_direction=direction,
            trigger_left_level=left_lvl,
            trigger_right_level=right_lvl,
            trigger_left_x=round2(left_x),
            trigger_left_y=round2(left_y),
            trigger_left_vx=round2(left_sx),
            trigger_left_vy=round2(left_sy),
            trigger_left_ttc=round2(left_ttc),
            trigger_right_x=round2(right_x),
            trigger_right_y=right_y,
            trigger_right_vx=round2(right_sx),
            trigger_right_vy=round2(right_sy),
            trigger_right_ttc=round2(right_ttc),
            trigger_turn_light=turn_light_at_trigger,
            trigger_lvl1_ok=lvl1_final,
            trigger_lvl2_ok=lvl2_final,
        )
        return result
