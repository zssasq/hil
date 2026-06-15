import json
import os
from dataclasses import dataclass, field
from typing import List
import struct
import cstruct
import pandas as pd
import argparse
import numpy as np

CURRENT_DIR = os.path.dirname(os.path.abspath(__file__))
PROJECT_DIR = os.path.dirname(os.path.dirname(CURRENT_DIR))


HRES = 0.1


class Header(cstruct.CStruct):
    __byte_order__ = cstruct.LITTLE_ENDIAN
    __def__ = """
        struct Header {
            uint8_t pack0;
            uint8_t pack1;
            uint8_t major;
            uint8_t minor;
            char reserved[2];
            uint8_t channel_num;
            uint16_t resolution;
        };
    """


@dataclass
class LidarCorrection:
    """
    奇偶帧的定义和区别：
        0 — 偶数帧（摆镜沿角度增方向转动）
        1 — 奇数帧（摆镜沿角度减方向转动）

    """

    channel_num: int = field(default=0)
    resolution: int = field(default=0)
    even_azimuth_offset: List[float] = field(default_factory=list)
    odd_azimuth_offset: List[float] = field(default_factory=list)
    elevation: List[float] = field(default_factory=list)

    even_firetime: List[int] = field(default_factory=list)
    odd_firetime: List[int] = field(default_factory=list)

    def __repr__(self) -> str:
        repr = f"AngleCorrection object: channel = {self.channel_num} , resolution = {self.resolution}"
        repr += "\n Detail"
        repr += f"\n{'channel':^10}\t{'even_offset':^10}\t{'odd_offset':^10}\t{'elevation':^10}\t{'even_firetime':^10}\t{'odd_firetime':^10}"
        for channel_id, (
            even_offset,
            odd_offset,
            elevation,
            even_firetime,
            odd_firetime,
        ) in enumerate(
            zip(
                self.even_azimuth_offset,
                self.odd_azimuth_offset,
                self.elevation,
                self.even_firetime,
                self.odd_firetime,
            ),
            1,
        ):
            repr += f"\n{channel_id:10.6f}\t{even_offset:10.6f}\t{odd_offset:10.6f}\t{elevation:10.6f}\t{even_firetime:10}\t{odd_firetime:10}"

        return repr

    def read_angle_correction(self, file: str) -> None:
        header = Header()

        def convert_to_deg(x, resolution):
            return [v / resolution for v in x]

        with open(file, mode="rb") as fp:
            header.unpack(fp.read(header.sizeof()))
            self.channel_num = header.channel_num
            self.resolution = header.resolution

            assert fp.tell() == header.sizeof()
            assert fp.tell() == 9, f"current offset:{fp.tell()}"
            num = self.channel_num
            self.even_azimuth_offset = convert_to_deg(
                struct.unpack(f"<{num}h", fp.read(num * 2)), self.resolution
            )
            self.odd_azimuth_offset = convert_to_deg(
                struct.unpack(f"<{num}h", fp.read(num * 2)), self.resolution
            )
            self.elevation = convert_to_deg(
                struct.unpack(f"<{num}h", fp.read(num * 2)), self.resolution
            )

    def read_firetime_correction(self, file: str) -> None:
        data = pd.read_csv(file)

        cols = data.columns.to_list()
        assert len(cols) >= 3, 'Firetime correction file error, columns less than 3'
    
        assert (
            len(data) == self.channel_num
        ), "Firetime correction channel number is not equal Angle correction channel number"

        self.even_firetime = list([0] * self.channel_num)
        self.odd_firetime = list([0] * self.channel_num)

        unit = 1
        if cols[1].find('(us)') or cols[2].find('(us)'):
            unit = 1e-6
        else:
            unit = 1e-9

        for _, row in data.iterrows():
            channel_idx = int(row["Channel"] - 1)
            self.even_firetime[channel_idx] = row.iloc[1] * unit
            self.odd_firetime[channel_idx] =  row.iloc[2] * unit

    def to_dataframe(self, frame_type=None):
        if frame_type == 0:
            return pd.DataFrame(
                {
                    "azimuth_offset": self.even_azimuth_offset,
                    "elevation": self.elevation,
                    "firetime": self.even_firetime,
                }
            )
        elif frame_type == 1:
            return pd.DataFrame(
                {
                    "azimuth_offset": self.odd_azimuth_offset,
                    "elevation": self.elevation,
                    "firetime": self.odd_firetime,
                }
            )
        else:
            return pd.DataFrame(
                {
                    "even_azimuth_offset": self.even_azimuth_offset,
                    "odd_azimuth_offset": self.odd_azimuth_offset,
                    "elevation": self.elevation,
                    "even_firetime": self.even_firetime,
                    "odd_firetime": self.odd_firetime,
                }
            )


def generate_scanning_pattern(
    lidar_params: pd.DataFrame, correction: LidarCorrection, output: str
):
    """
    h = alpha + alpha_offset(channel_id) + delta_t(channel_id) * w
    v = episilon(channel_id)

    Block 1 : t0
    Block 2 : t0 + HRes/ Motor Speed
    已知数据块 m 的开始时间为 T(m)，其中 m ∈ {1, 2}，则数据块 m 中，通道 n 的激光器发光时刻为
        t(m, n) = T(m) + Δt(n)，其中 n ∈ {1, 2, …, 100}。

    生成扫描模式的json文件
    """



    def gen_frame_lasers(params, correction, laser_id:int=0, offset:float=0):
        gen_lasers = []
        pkg_num = len(params)

        block_offsets = []
        for i in range(0, pkg_num * 2):
            pkg_id, block_id = i // 2, i % 2

            block_offset_s = (
                offset
                + (params.iloc[pkg_id]["time_offset"]) * 1e-6
                + block_id * HRES / abs(params.iloc[pkg_id]["motor_speed"] * 0.125)
            )

            block_offsets.append(block_offset_s * 1e6)

            fire_time_s = block_offset_s + correction["firetime"]
            elevation_deg = correction["elevation"]
            azimuth_deg = 90 - (
                params.iloc[pkg_id][f"azimuth{block_id+1}"] / 256
                + correction["azimuth_offset"]
                + correction["firetime"] * params.iloc[pkg_id]["motor_speed"] * 0.125
            )

            for fire_time, azimuth, elevation in zip(
                fire_time_s, azimuth_deg, elevation_deg
            ):
                laser = {
                    "TimeOffsetS": fire_time,
                    "AzimuthDeg": azimuth,
                    "ElevationDeg": elevation,
                    "LaserId": laser_id,
                    "MaxDistanceDegradation": 1.0,
                }
                gen_lasers.append(laser)
                laser_id += 1


        block_offsets = np.array(block_offsets)

        block_offsets = block_offsets[1:] - block_offsets[:-1]
        print(block_offsets)


        
        return gen_lasers

    # 开始生成
   

    # 偶数帧
    params = lidar_params[lidar_params["type"] == 0]
    even_lasers = gen_frame_lasers(params, correction.to_dataframe(0), 0, 0)


    # 奇数帧
    params = lidar_params[lidar_params["type"] == 1]
    odd_lasers = gen_frame_lasers(params, correction.to_dataframe(1), 120000, 0.1)

    print(
        f"偶数帧:{len(even_lasers)}(0-119999), 奇数帧:{len(odd_lasers)}(120000-239999)"
    )

    # 根据 lasers 的 offset 排序
    even_lasers = sorted(even_lasers, key=lambda laser: laser['TimeOffsetS'])
    odd_lasers = sorted(odd_lasers, key=lambda laser: laser['TimeOffsetS'])
    assert even_lasers[-1]['TimeOffsetS'] < odd_lasers[0]['TimeOffsetS']
    print(f"even frame time: start = {even_lasers[0]['TimeOffsetS']:.7f}, end = {even_lasers[-1]['TimeOffsetS']:.7f}")
    print(f"odd  frame time: start = {odd_lasers[0]['TimeOffsetS']:.7f}, end = {odd_lasers[-1]['TimeOffsetS']:.7f}")

    lasers = even_lasers + odd_lasers
    # 对 timeoffsetS 处理，保证最后一个laser的时间为 0.2s
    time_offset = min(0.2 - odd_lasers[-1]['TimeOffsetS'], 0.1 - even_lasers[-1]['TimeOffsetS']) - 0.000001
    print(f"time offset = {time_offset}")
    for laser in lasers:
        laser['TimeOffsetS'] += time_offset

    print(f'last laser id: {lasers[119999]["LaserId"]}')

    assert lasers[119999]['TimeOffsetS'] < 0.1 , f'even frame TimeOffset gt 0.1s'
    assert lasers[120000]['TimeOffsetS'] >= 0.1, f'odd frame TimeOffset lt 0.1s'

    lasers_id_mapping = [l['LaserId'] for l in lasers]
    gen_lasers_id_mapping(lasers_id_mapping)


    # 添加锚点 0.2s
    lasers.append({
        "TimeOffsetS": 0.2,
        "AzimuthDeg": 0,
        "ElevationDeg": 0,
        "LaserId": 240000,
        "MaxDistanceDegradation": 1.0,
    })
    scanning_pattern = {"ScanningPattern": []}
    scanning_pattern["ScanningPattern"].append({"Lasers": lasers})
    save_json(scanning_pattern, output)


def gen_lasers_id_mapping(lasers_id_map:List[int]):
    # 检查每个packets[i] 中的所有laser时间是否早于 packets[i+1]
    group_size = 100
    grouped_lasers_id = [x // group_size for x in lasers_id_map]
    lasers_group_cnt = len(lasers_id_map) // group_size

    unique_group_id = []
    for i in range(lasers_group_cnt):
        laser_group = grouped_lasers_id[i * group_size: (i+1) * group_size]

        assert len(set(laser_group)) == 1
        unique_group_id.append(laser_group[0])
    
    print('check lasers id success inside data packet')

    # 检查奇数和偶数帧内，laser 的发光时间是否一致
    channel_size = 100
    grouped_lasers_id = [x % channel_size for x in lasers_id_map]

    def check_channel_mapping(data, typ):
        g_size = len(data) //channel_size
        for i in range(1, g_size):
            prev = data[(i-1) * channel_size : i * channel_size]
            cur  = data[i * channel_size : (i+1) * channel_size]

            assert prev == cur

        print(f'checkeck channel order successful in {typ} frame')


    half_size = len(lasers_id_map) // 2
    check_channel_mapping(grouped_lasers_id[:half_size], 'even')
    check_channel_mapping(grouped_lasers_id[half_size:] , 'odd')

    even_mapping = grouped_lasers_id[:channel_size]
    odd_mapping =  grouped_lasers_id[-channel_size:]


    assert len(even_mapping)  == len(odd_mapping) == channel_size

    print(f'even frame id mapping({channel_size}): {even_mapping}')
    print(f'odd  frame id mapping({channel_size}): {odd_mapping}')




def save_json(data, output: str):
    try:
        if output.lower().endswith(".json"):
            filename = output
        else:
            filename = os.path.join(output, "atx_flash_lidar.json")

        with open(filename, "w") as file:
            json.dump(data, file, indent=4)
            print(f"JSON数据已成功保存到文件 {filename}")
    except Exception as e:
        print(f"保存JSON数据时发生错误：{e}")


if __name__ == "__main__":
    parser = argparse.ArgumentParser("Generate Lidar Scan Pattern Config")
    parser.add_argument(
        "--input",
        "-f",
        type=str,
        default=f"{PROJECT_DIR}/logs/lidar_params.csv",
        help="lidar params file",
    )
    parser.add_argument(
        "--output",
        "-o",
        type=str,
        default=f"{PROJECT_DIR}/logs/atx_flash_lidar.json",
        help="output dir or file",
    )
    args = parser.parse_args()

    angle_file = os.path.join(CURRENT_DIR, "data", "0321-correction.dat")

    angle_correction = LidarCorrection()
    angle_correction.read_angle_correction(angle_file)

    firetime_file = os.path.join(CURRENT_DIR, "data", "0321-firetime.csv")
    angle_correction.read_firetime_correction(firetime_file)

    lidar_params = pd.read_csv(args.input)

    lasers = generate_scanning_pattern(lidar_params, angle_correction, args.output)
