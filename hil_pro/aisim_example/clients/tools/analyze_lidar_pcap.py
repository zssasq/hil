from datetime import datetime, timezone
from scapy.all import rdpcap
import cstruct
import pandas as pd
import numpy as np
from dataclasses import dataclass, field, asdict
from typing import List, Dict, Optional, Tuple
import argparse
import matplotlib
matplotlib.use('Qt5Agg')
import matplotlib.pyplot as plt
import os


class Channel(cstruct.MemCStruct):
    __byte_order__ = cstruct.LITTLE_ENDIAN
    __def__ = """
        struct Channel{
            uint16_t m_distance; // 0x0000        // num/0.05, unit is mm.
            uint8_t  m_reflectivity; // 0x00    // value scope is 0 ~ 255
            uint8_t  m_reserved; // 0x00
        };
    """


class DataBlock(cstruct.MemCStruct):
    __byte_order__ = cstruct.LITTLE_ENDIAN
    __def__ = """
        struct DataBlock{
            uint16_t m_azimuth;     // m_azimuth = azimuth * 256, unit is degree.
            uint8_t m_reserved; // 0x00
            struct Channel m_block[100];
        };
    """


class DataBody(cstruct.MemCStruct):
    __byte_order__ = cstruct.LITTLE_ENDIAN
    __def__ = """
        struct DataBody{
            struct DataBlock m_data_block[2];
            uint32_t m_crc;
        };
"""


class DataHeader(cstruct.MemCStruct):
    __byte_order__ = cstruct.LITTLE_ENDIAN
    __def__ = """
        struct DataHeader{
            uint8_t m_channel_num; // 0x64
            uint8_t m_block_num; // 0x02
            uint8_t m_reserved1; // 0x01
            uint8_t m_dis_unit; // 0x05
            uint16_t m_reserved2; // 0x1902
        };
"""


class DataTime(cstruct.MemCStruct):
    __byte_order__ = cstruct.LITTLE_ENDIAN
    __def__ = """
        struct DataTime{
            uint8_t m_year; // 0
            uint8_t m_month; // 0
            uint8_t m_day; // 0
            uint8_t m_hour; // 0
            uint8_t m_minute; // 0
            uint8_t m_second; // 0
        };

"""


class DataTrailer(cstruct.MemCStruct):
    __byte_order__ = cstruct.LITTLE_ENDIAN
    __def__ = """
        struct DataTrailer{     
            uint8_t m_reserved1[10]; // {0x00, 0x00, 0x39, 0x00, 0x00, 0x00, 0x01, 0x00, 0x00, 0x00};
            uint8_t m_parity_flag;
            uint8_t m_reserved2[7]; // {0};
            int16_t m_motor_speed; // 0x2a1c
            uint32_t m_timestamp;
            uint8_t m_return_mode; // 0x37
            uint8_t m_factory_info; // 0x42
            struct DataTime m_data_time;
            uint32_t m_udp_sequence;
        };
"""


class UDPHeader(cstruct.MemCStruct):
    __byte_order__ = cstruct.LITTLE_ENDIAN
    __def__ = """
        struct UDPHeader{
            uint8_t m_start_packet1; // 0xEE
            uint8_t m_start_packet2; // 0xFF
            uint8_t m_version_major; // 0x04
            uint8_t m_version_minor; // 0x07
            uint16_t m_reserved; // 0x0000
        };
"""


class E2EHeader(cstruct.MemCStruct):
    __byte_order__ = cstruct.BIG_ENDIAN
    __def__ = """
        struct E2EHeader{
            uint16_t m_length; // 902
            uint16_t m_counter;
            uint32_t m_data_id; // 0x0000EFFE
            uint32_t m_crc;
        };
"""


class Security(cstruct.MemCStruct):
    __byte_order__ = cstruct.LITTLE_ENDIAN
    __def__ = """
        struct Security{
            uint8_t m_reserved[32]; // ={0};
        };
"""


class LidarPacket(cstruct.MemCStruct):
    __byte_order__ = cstruct.LITTLE_ENDIAN
    __def__ = """
        struct LidarPacket
        {
            struct UDPHeader m_udp_header;
            struct DataHeader m_data_header;
            struct DataBody m_data_body;
            struct DataTrailer m_data_trailer;
            struct E2EHeader m_e2e_header;
            struct Security m_security;
        };
    """


@dataclass
class PacketReport:
    frame_id: int = field(default=0)
    eth_time: float = field(default=0)
    motor_speed: int = field(default=0)
    e2e_counter: int = field(default=0)
    azimuth1: float = field(default=360)
    azimuth2: float = field(default=360)
    datetime: float = field(default=0)
    udp_seq: int = field(default=0)
    frame_type: int = field(default=0)
    return_mode: int = field(default=0)


def parse_lidar_pacap(file: str, output_dir: Optional[str]) -> None:
    packets = rdpcap(file, count=12000)

    reports: List[PacketReport] = []

    last_frame_type = -1
    frame_id = -1
    count = 0
    for packet in packets:
        if not packet.haslayer("UDP"):
            continue

        lidar_packet = LidarPacket(bytes(packet["UDP"].payload))
        packet_report = PacketReport()
        packet_report.frame_type = lidar_packet.m_data_trailer.m_parity_flag

        if packet_report.frame_type != last_frame_type:
            frame_id += 1
            last_frame_type = packet_report.frame_type

        packet_report.frame_id = frame_id
        packet_report.eth_time = float(packet.time)
        packet_report.motor_speed = lidar_packet.m_data_trailer.m_motor_speed
        packet_report.e2e_counter = lidar_packet.m_e2e_header.m_counter
        packet_report.azimuth1 = lidar_packet.m_data_body.m_data_block[0].m_azimuth
        packet_report.azimuth2 = lidar_packet.m_data_body.m_data_block[1].m_azimuth

        pkt_us = lidar_packet.m_data_trailer.m_timestamp
        pkg_dt = lidar_packet.m_data_trailer.m_data_time
        print(f"count = {count}, pkg_us = {pkt_us}, udp_seq = {lidar_packet.m_data_trailer.m_udp_sequence}")
        print("pkg_dt -> ",pkg_dt)
        date_time = datetime(
            pkg_dt.m_year + 1900,
            pkg_dt.m_month,
            pkg_dt.m_day,
            pkg_dt.m_hour,
            pkg_dt.m_minute,
            pkg_dt.m_second,
            pkt_us,
            tzinfo=timezone.utc,
        )
        packet_report.return_mode = lidar_packet.m_data_trailer.m_return_mode
        packet_report.datetime = date_time.timestamp()
        packet_report.udp_seq = lidar_packet.m_data_trailer.m_udp_sequence

        reports.append(packet_report)
        count += 1

    save_data = [asdict(report) for report in reports if report.frame_id > 0]

    if output_dir is None:
        output_dir = "."
    if output_dir.lower().endswith(".csv"):
        outfile = output_dir
    else:
        outfile = os.path.join(output_dir, "lidar_pcap.csv")
    pd.DataFrame(save_data).to_csv(outfile, index=False)


def analyze_lidar_pacap(file: str, output_dir: Optional[str]) -> None:
    data = pd.read_csv(file)
    export_lidar_params(data, output_dir)

    data.loc[:, ["azimuth1", "azimuth2"]] *= 1 / 256
    grouped_data = [
        (key, sub_df.reset_index(drop=True)) for key, sub_df in data.groupby("frame_id")
    ]

    delta_cols = ["eth_time", "datetime", "e2e_counter", "udp_seq"]
    delta_data = data[delta_cols].diff()
    plot_line_chart(delta_data, delta_cols)

    view_interval(data, grouped_data)
    view_azimuth(data, grouped_data)
    view_motor_speed(data, grouped_data)

    plt.show()


def export_lidar_params(data: pd.DataFrame, outdir: Optional[str] = None) -> None:
    grouped_data = [
        sub_df.reset_index(drop=True) for key, sub_df in data.groupby("frame_id")
    ]

    even_params = None
    odd_params = None

    for sub_data in grouped_data:
        if len(sub_data) != 600:
            continue

        params = sub_data[["azimuth1", "azimuth2", "motor_speed"]].copy()
        params["time_offset"] = ((sub_data["datetime"] - sub_data.iloc[0]["datetime"]) * 1000000).astype(int)

        if even_params is None and sub_data.iloc[0]["frame_type"] % 2 == 0:
            even_params = params

        if odd_params is None and sub_data.iloc[0]["frame_type"] % 2 == 1:
            odd_params = params

        if even_params is not None and odd_params is not None:
            break

    even_params["type"] = 0
    odd_params["type"] = 1

    lidar_params = pd.concat([even_params, odd_params])

    if outdir:
        if outdir.lower().endswith(".csv"):
            outfile = outdir
        else:
            outfile = os.path.join(outdir, "lidar_params.csv")
        lidar_params.to_csv(outfile, index=False)


def plot_line_chart(df: pd.DataFrame, columns: List[str], data_name: str = ""):
    figure = plt.figure(figsize=(14, 8))

    axes: List[plt.Axes] = figure.subplots(nrows=len(columns))

    desc = df.describe()
    for i, column in enumerate(columns):
        ax1 = axes[i]

        y_min = 1.1 * desc[column]["max"] - 0.1 * desc[column]["min"]
        y_max = 1.1 * desc[column]["min"] - 0.1 * desc[column]["max"]
        if y_min == y_max:
            y_min = desc[column]["mean"] * 0.9
            y_max = desc[column]["mean"] * 1.1

        ax1.vlines(
            np.arange(0, len(df[column]), step=600),
            ymin=y_min,
            ymax=y_max,
            colors=(0, 0.6, 0.5, 0.4),
        )

        ax1.plot(df[column], linestyle="-", linewidth=2)
        ax1.set_xlabel("Index")
        ax1.set_ylabel(f"{column}", color="blue")
        ax1.tick_params(axis="y", labelcolor="blue")

    figure.suptitle(f"{data_name or 'Interval or Step Size Analysis Chart'}")
    figure.tight_layout()


def view_interval(
    data: pd.DataFrame, grouped_data: List[Tuple[int, pd.DataFrame]]
) -> None:
    figure = plt.figure(figsize=(14, 8))
    axes: List[plt.Axes] = figure.subplots(nrows=3)

    frame_gaps = []
    frame_intervals = []
    last_frame_start, last_frame_end = None, None
    for frame_id, sub_data in grouped_data:
        sign = 1 if sub_data.iloc[0]["frame_type"] % 2 == 0 else -1
        datetime_delta = sub_data["datetime"].diff() * 1e6 * sign

        axes[0].plot(datetime_delta, label=f"{frame_id}")

        frame_start = sub_data.iloc[0]["datetime"]
        frame_end = sub_data.tail(1).iloc[0]["datetime"]
        if last_frame_end:
            gap = (frame_start - last_frame_end) * 1e6
            intervl = (frame_start - last_frame_start) * 1e6
            frame_gaps.append(gap)
            frame_intervals.append(intervl)

        last_frame_start = frame_start
        last_frame_end = frame_end

    axes[1].plot(frame_gaps)
    axes[2].plot(frame_intervals)

    axes[0].set_xlabel("data packet id")
    axes[0].set_ylabel("package interval(us)")
    axes[1].set_xlabel("frame id")
    axes[1].set_ylabel("frame gap(us)")
    axes[2].set_xlabel("frame id")
    axes[2].set_ylabel("frame interval(us)")

    figure.suptitle(f"Package Time Interval Analysis Chart")
    figure.legend(loc="lower center", ncol=10)
    figure.tight_layout(rect=[0, 0.08, 1, 1])


def view_azimuth(
    data: pd.DataFrame, grouped_data: List[Tuple[int, pd.DataFrame]]
) -> None:
    figure = plt.figure(figsize=(14, 8))
    axes: List[plt.Axes] = figure.subplots(nrows=3)

    for frame_id, sub_data in grouped_data:
        axes[0].plot(sub_data["azimuth1"], label=f"{frame_id}")
        axes[0].plot(sub_data["azimuth2"])

        axes[1].plot(sub_data["eth_time"], sub_data["azimuth1"])
        axes[1].plot(sub_data["eth_time"], sub_data["azimuth2"])

        axes[2].plot(sub_data["datetime"], sub_data["azimuth1"])
        axes[2].plot(sub_data["datetime"], sub_data["azimuth2"])

    axes[0].set_xlabel("data packet id")
    axes[0].set_ylabel("azimuth")
    axes[1].set_xlabel("eth_time")
    axes[1].set_ylabel("azimuth")
    axes[2].set_xlabel("datetime")
    axes[2].set_ylabel("azimuth")

    figure.suptitle(f"Azimuth Analysis Chart")
    figure.legend(loc="lower center", ncol=10)
    figure.tight_layout(rect=[0, 0.08, 1, 1])


def view_motor_speed(
    data: pd.DataFrame, grouped_data: List[Tuple[int, pd.DataFrame]]
) -> None:
    figure = plt.figure(figsize=(14, 8))
    axes: List[plt.Axes] = figure.subplots(nrows=3)

    for frame_id, sub_data in grouped_data:
        axes[0].plot(sub_data["motor_speed"], label=f"{frame_id}")

        axes[1].plot(sub_data["eth_time"], sub_data["motor_speed"])

        axes[2].plot(sub_data["datetime"], sub_data["motor_speed"])

    axes[0].set_xlabel("data packet id")
    axes[0].set_ylabel("motor_speed")
    axes[1].set_xlabel("eth_time")
    axes[1].set_ylabel("motor_speed")
    axes[2].set_xlabel("datetime")
    axes[2].set_ylabel("motor_speed")

    figure.suptitle(f"Motor Speed Analysis Chart")
    figure.legend(loc="lower center", ncol=10)
    figure.tight_layout(rect=[0, 0.08, 1, 1])


def main() -> None:

    parser = argparse.ArgumentParser("Analyze Lidar pcap")
    parser.add_argument("--file", "-f", type=str, help="input file, lidar pcap or csv file")
    parser.add_argument(
        "--out",
        "-o",
        type=str,
        default="/home/stit21/ws/hil/hil_pro/aisim_example/logs",
        help="output dir",
    )

    parser.add_argument(
        "--mode",
        "-m",
        type=str,
        choices=["gen", "ans"],
        default="ans",
        help="mode choice, gen: generate csv file from pcap, ans(default): analyze csv file",
    )
    args = parser.parse_args()

    if args.mode == "gen":
        # pcap_file = "/home/stit21/Downloads/X7200__H1400(标靶H1400).pcap"
        parse_lidar_pacap(args.file, args.out)
    else:
        analyze_lidar_pacap(args.file, args.out)


if __name__ == "__main__":
    main()
