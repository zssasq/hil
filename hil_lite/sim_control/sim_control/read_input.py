# -*- coding: utf-8 -*-
"""
Created on Fri Sep 20 16:13:43 2024

@author: chenzijian
"""

import pandas as pd
import re
import os


def parse_spd_loc(xodr_path):

    data_raw = pd.read_csv(xodr_path, error_bad_lines=False)
    # data_raw = pd.read_csv(xodr_path,on_bad_lines='skip')
    egospd_not_find_flg = True
    egotarx_not_find_flg = True
    egotary_not_find_flg = True
    egotarz_not_find_flg = True
    egotarR_not_find_flg = True
    egostartx_not_find_flg = True
    egostarty_not_find_flg = True
    egostartz_not_find_flg = True
    tarx = tary = tarz = 0
    R = 1000
    for i in range(len(data_raw)):
        index = 0
        if "ego_speed" in data_raw.iloc[i, 0] and egospd_not_find_flg:
            match_ego_speed = re.search(r'value="([^"]*)"', data_raw.iloc[i, 0])
            if match_ego_speed:
                ego_speed = match_ego_speed.group(1)
                print(ego_speed)
                egospd_not_find_flg = False
        if (
            "tar_des_x" in data_raw.iloc[i, 0]
            and egotarx_not_find_flg
            or "ego_des_x" in data_raw.iloc[i, 0]
            and egotarx_not_find_flg
        ):
            matchx = re.search(r'value="(-?\d+\.?\d*)"', data_raw.iloc[i, 0])
            if matchx:
                # 提取匹配的内容
                tarx = matchx.group(1)
                egotarx_not_find_flg = False
        if (
            "tar_des_y" in data_raw.iloc[i, 0]
            and egotary_not_find_flg
            or "ego_des_y" in data_raw.iloc[i, 0]
            and egotary_not_find_flg
        ):
            # match_y = re.search(r'value="(\d+\.?\d*)"', data_raw.iloc[i, 0])

            match_y = re.search(r'value="(-?\d+\.?\d*)"', data_raw.iloc[i, 0])
            if match_y:
                # 提取匹配的内容
                tary = match_y.group(1)
                egotary_not_find_flg = False
        if (
            "tar_des_z" in data_raw.iloc[i, 0]
            and egotarz_not_find_flg
            or "ego_des_z" in data_raw.iloc[i, 0]
            and egotarz_not_find_flg
        ):

            matchz = re.search(r'value="(-?\d+\.?\d*)"', data_raw.iloc[i, 0])
            if matchz:
                # 提取匹配的内容
                tarz = matchz.group(1)
                egotarz_not_find_flg = False
        if "ego_start_x" in data_raw.iloc[i, 0] and egostartx_not_find_flg:
            matchx1 = re.search(r'value="(-?\d+\.?\d*)"', data_raw.iloc[i, 0])
            if matchx1:
                # 提取匹配的内容
                startx = matchx1.group(1)
                egostartx_not_find_flg = False
        if "ego_start_y" in data_raw.iloc[i, 0] and egostarty_not_find_flg:
            matchy1 = re.search(r'value="(-?\d+\.?\d*)"', data_raw.iloc[i, 0])
            if matchy1:
                # 提取匹配的内容
                starty = matchy1.group(1)
                egostarty_not_find_flg = False
        if "ego_start_z" in data_raw.iloc[i, 0] and egostartz_not_find_flg:
            matchz1 = re.search(r'value="(-?\d+\.?\d*)"', data_raw.iloc[i, 0])
            if matchz1:

                # 提取匹配的内容
                startz = matchz1.group(1)
                egostartz_not_find_flg = False
        else:
            startz = 0.2
            egostartz_not_find_flg = False

        if "t_radius" in data_raw.iloc[i, 0] and egotarR_not_find_flg:

            matchR = re.search(r'value="(-?\d+\.?\d*)"', data_raw.iloc[i, 0])
            if matchR:
                # 提取匹配的内容
                R = matchR.group(1)
                egotarR_not_find_flg = False

    return (
        float(ego_speed) * 3.6,
        list(map(float, [tarx, tary, tarz])),
        list(map(float, [startx, starty, startz])),
        float(ego_speed) * 3.6 / float(R),
    )


def read_scene_data(xodr_path):
    scenaio_input = os.path.join(
        os.path.dirname(os.path.abspath(__file__)), "data", "scenario_input.xlsx"
    )
    with open(scenaio_input, "rb") as f:
        df = pd.read_excel(f)

    xosc_filename = os.path.basename(xodr_path)
    tar_scene_name = xosc_filename[:-5]

    tar_index = df.index[df["scenario"].str.contains(tar_scene_name)]

    if len(tar_index) == 0:
        return 0, 0, 0

    tar_yawrate = df["yawrate"].iloc[tar_index].iloc[0]

    tar_SWC = df["SWC"].iloc[tar_index].iloc[0]
    tar_lateral_acc = df["lat_acc"].iloc[tar_index].iloc[0]
    return (tar_yawrate, tar_SWC, tar_lateral_acc)


if __name__ == "__main__":
    xodr_path = "/home/stit21/ws/xosc/AEB-CCFT-30kph.xosc"
    s, [x, y, z], [x1, y1, z1], yawrate = parse_spd_loc(xodr_path)
    print(s, [x, y, z], [x1, y1, z1], yawrate)

    # read_scene_data("/home/stit21/ws/AEB_TsetCase/AEBCases0930/AEB-CSFAO-50-60kph.xosc")
