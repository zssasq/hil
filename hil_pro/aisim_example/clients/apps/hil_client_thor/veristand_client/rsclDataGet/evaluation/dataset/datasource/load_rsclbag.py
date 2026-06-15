# coding=utf-8
import pathlib
import json
import re
import logging
import struct

import multiprocessing
import pandas as pd
from typing import List, Dict, Tuple, Any, Set, Iterable, Callable, Optional
from contextlib import contextmanager
import numpy as np


from evaluation.dataset import utils
from evaluation.common.exceptions import DatasetError


class UdpMessageParser:
    def __init__(self):

        self.defaultTypeParse = {
            "char": "b",
            "signed char": "b",
            "unsigned char": "B",
            "short": "h",
            "short int": "h",
            "signed short": "h",
            "signed short int": "h",
            "unsigned short": "H",
            "unsigned short int": "H",
            "int": "i",
            "int32": "i",
            "signed int": "i",
            "unsigned int": "I",
            "float32": "f",
            "float": "f",
            "double": "d",
            "long": "q",
            "long int": "q",
            "unsigned long": "Q",
            "unsigned long int": "Q",
            "signed long": "q",
            "signed long int": "q",
            "long long": "q",
            "long long int": "q",
            "unsigned long long": "Q",
            "unsigned long long int": "Q",
            "signed long long": "q",
            "signed long long int": "q",
            "bool": "?",
            "boolean": "?",
        }

        self.udp_message_structs = {
            ## tap相关
            "/perception/fusion/object/as_debug": ("UDPFusionStream_t", 0x1),
            "/perception/nv_cameras/object/as_debug": ("UDPVisionStream_t", 0x3),
            "/perception/fusionlane/as_debug": ("UDPAsLaneStream_t", 0x21),
            "/mcu/vehicle/as_debug": ("UDPAsFromVehicle_t", 0x29),
            "/tap/as_core_out/as_debug": ("UDPAsCoreOut_t", 0x2A),
            "/perception/nv_cameras/gop_object/as_debug": ("UDPGopFusionStream_t", 0x2B),
            ## 转发节点相关
            "/perception/fusionlane/udp": ("UDPLaneStream_t", 0x2),
            "/decision_planning/trajectory/udp": ("UDPTajectory_t", 0xA),
            "/scenario_model/reference_lanes/udp": ("UDPReferenceLanes_t", 0xE),
            "/scenario_model/relative_localization/udp": ("UDPReletiveLocalization_t", 0xF),
            "/decision_planning/planning_state/udp": ("UDPNOPSOC2MCU_t", 0x11),
            "/canbus/vehicle_command/udp": ("UDPVehicleCmd_t", 0x12),
            "/localization/odomstate_info/udp": ("UDPOdomStateInfo_t", 0x13),
            "/pap_state_machine/pap_parkingreq/udp": ("UDPPAPParkingReq_t", 0x14),
            "/pap_em/em_state/udp": ("UDPEmState_t", 0x15),
            "/perception/center_camera_fov30/object/udp": ("UDPVisionStream_t", 0x16),
            "/tap/as_core_out/udp": ("UDPCoreOut_t", 0x22),
            "/mcu/vehicle/udp": ("STA_FROM_VEHICLE_UDP_T", 0x1),
            "/mcu/sensor_bus_object/udp": ("STA_From_Sensor_BusObject_UDP_T", 0x2),
            "/mcu/control_platform/udp": ("STA_CONTROL_UDP_T", 0x4),
            "/mcu/referline/udp": ("STA_FROM_REFERLINE_UDP_T", 0x5),
            "/mcu/control2hmi/udp": ("STA_CONTROL2HMI_UDP_T", 0x6),
            "/mcu/nop_status/udp": ("STA_NOPMCU2SOC_UDP_T", 0x7),
            "/mcu/trajectory/udp": ("STA_TRAJECTORY_UDP_T", 0x8),
            "/mcu/vehicle_processing/udp": ("STA_FROMVEHICLETOSOC_UDP_T", 0x9),
            "/mcu/state_machine/udp": ("STA_MCUNOPSTATEMACHINE_UDP_T", 0xA),
            "/mcu/papstatus_out/udp": ("STA_MCUPAPSTATUS_UDP_T", 0xF1),
            "/mcu/lowctrl/udp": ("STA_LOWCTRL_T", 0xF8),
        }
        self.hcp_config = {}

        self._load_hcp_config()

    def _load_hcp_config(self):
        hcp_dir = pathlib.Path(__file__).parent.parent.parent / "configs/hcp"
        hcp_files = hcp_dir.glob("*.hcp")
        for hcp_file in hcp_files:
            with open(hcp_file, "r", encoding="utf-8") as f:
                hcp_config = json.load(f)
                for struct_name, offset_config in hcp_config["offset"].items():
                    self.hcp_config[struct_name] = {"offset": offset_config, "max_offset": hcp_config["max_offset"]}

    def parse_data_fields(self, data: bytes, struct_name: str, fields: Optional[List[str]] = None) -> Dict[str, Any]:
        res = {}
        offset_config, max_offset = self.hcp_config[struct_name].values()

        if max_offset != len(data):
            raise DatasetError(f"hcp version is not match to rsclbag file")

        if fields is None:
            fields = offset_config.keys()

        for field in fields:
            field = field.replace(struct_name + ".", "")
            f_path = struct_name + "." + field
            offset, _, d_type = offset_config[f_path]
            fmt = "<" + self.defaultTypeParse[d_type]
            (value,) = struct.unpack_from(fmt, data, offset=offset)

            res[field] = value

        return res

    def parse_message_fields(
        self, message: bytes, message_name: str, fields: Optional[List[str]] = None
    ) -> Dict[str, Any]:
        struct_name, _ = self.udp_message_structs[message_name]

        return self.parse_data_fields(message, struct_name, fields)

    def parse_udp_message(
        self, message: Dict[str, Any], message_name: str, fields: Optional[List[str]] = None
    ) -> Dict[str, Any]:
        if message_name in self.udp_message_structs and message_name.endswith("udp") and "udpData" in message:
            parsed_data = self.parse_message_fields(message["udpData"], message_name, fields)
            del message["udpData"]
            message.update(parsed_data)
            return message
        else:
            return message


def chain_func(*funcs: Callable) -> Callable:
    """
    将多个函数组合成一个链式函数。
    要求：所有函数签名相同（至少第一个参数一致）。
    返回的函数会依次执行所有函数，前一个的输出作为下一个的输入。
    """

    def chained(*args, **kwargs) -> Any:
        result = None
        for i, func in enumerate(funcs):
            if i == 0:
                result = func(*args, **kwargs)
            else:
                result = func(result)
        return result

    return chained


def flatten_chunk_and_concat(df_list) -> pd.DataFrame:
    result_df = pd.concat(df_list, axis=0)
    return result_df


def remove_numbers(s):
    return re.sub(r"\[\d+\]", "", s)


def remove_last_str(col: str):
    str_list = col.split(".")
    str_columns = ""
    for i in range(len(str_list) - 1):
        if i == 0:
            str_columns = str_list[0]
        else:
            str_columns = str_columns + "." + str_list[i]
    return str_columns


def flatten_data(
    message_list: List[Any], output: str, topic_sort_filed: List[str] = [], max_workers: int = 4
) -> pd.DataFrame:
    CHUNK_SIZE = 500

    with multiprocessing.Pool(processes=max_workers) as pool:
        result_dfs = []
        for result in pool.imap(
            utils.flatten_list, [message_list[n : n + CHUNK_SIZE] for n in range(0, len(message_list), CHUNK_SIZE)]
        ):
            result_dfs.append(result)
            if len(result_dfs) >= 20:  # Adjust this number based on your memory capacity
                df = flatten_chunk_and_concat(result_dfs)
                result_dfs = [df]
        result_df = flatten_chunk_and_concat(result_dfs)

    # 字段排序
    # result_df.sort_values(by=topic_sort_filed, ascending=True, inplace=True)

    i_cols = topic_sort_filed
    other_cols = sorted(col for col in result_df.columns if col not in i_cols)
    sorted_cols = i_cols + other_cols

    result: pd.DataFrame = result_df[sorted_cols]

    return result


def merge_indexed_cols(data: pd.DataFrame, primery_cols: List[str] = []) -> pd.DataFrame:
    columns_dict: Dict[str, List[str]] = {}
    for col in data.columns:
        col_no_index = remove_numbers(col)
        if col_no_index not in columns_dict:
            columns_dict[col_no_index] = [col]
        else:
            columns_dict[col_no_index].append(col)

    for key in columns_dict:
        if len(columns_dict[key]) > 1:
            # apply func to each row
            # merge indexed cols to one cols
            merge_cols = lambda row: np.array([row[col] for col in columns_dict[key]])
            remove_nan = lambda item: item[~np.isnan(item)]

            data[key] = data.apply(chain_func(merge_cols, remove_nan), axis=1)

    other_cols = sorted(col for col in columns_dict if col not in primery_cols)
    sorted_cols = primery_cols + other_cols

    return data[sorted_cols]


@contextmanager
def _bag_reader(bag_file: str, topic_names: Set[str]):
    """上下文管理器，确保资源正确释放"""
    try:
        import rsclpy
    except ImportError as e:
        raise ImportError(
            "rsclpy is required but not installed. "
            "Please install it with: source /opt/senseauto_active/senseauto-rscl/resource/scripts/setup.sh"
        ) from e

    attr = rsclpy.BagReaderAttribute()
    attr.included_channels = topic_names
    bag_reader = rsclpy.BagReader(bag_file, attr)

    try:
        if not bag_reader.is_valid():
            raise DatasetError(f"Invalid rsclbag file: {bag_file}")
        yield bag_reader
    finally:
        del bag_reader


def read_bag(bag_file: str, topic_names: Iterable[str]) -> Dict[str, List[Any]]:
    logging.debug(f"load rsclbag: {bag_file}, {topic_names}")

    topic_names_set = set(topic_names)
    message_list = {}
    parser = UdpMessageParser()
    with _bag_reader(bag_file, topic_names_set) as bag_reader:
        channel_list = bag_reader.get_channel_list()
        channels = topic_names_set.intersection(channel_list)

        if len(channels) == 0:
            logging.warning(f"No matching channels found in {bag_file}")
            return message_list

        message_list = {channel_name: [] for channel_name in channels}

        while True:
            message_data = bag_reader.read_next_message()
            if not message_data:
                break

            message_name = message_data.channel_name
            assert message_name in topic_names_set, f"topic {message_name} not in {topic_names_set}"

            message = message_data.message_json
            if message is None:
                logging.warning(f"[警告] topic={message_name} 的消息解析为 None，已跳过")
                continue

            message["record_ns"] = message_data.timestamp
            message["timestamp"] = message_data.message_header.stamp
            message["seq_num"] = message_data.message_header.seq

            message = parser.parse_udp_message(message, message_name)
            message_list[message_name].append(message)

    for topic_name, messages in message_list.items():
        logging.debug(f"\tchannel: {topic_name}, {len(messages)}")

    logging.info("parse finished!")
    return message_list


def read_bags(rsclbag_dir: str, topic_names: Set[str]) -> Dict[str, List[Any]]:
    bag_dir_p = pathlib.Path(rsclbag_dir)

    readed_topics = {}
    bag_num = 0
    for bag_file in bag_dir_p.glob("*.rsclbag"):
        readed_topics.update(read_bag(str(bag_file), topic_names))
        bag_num += 1

    logging.info(f"load {bag_num} rsclbag from {rsclbag_dir}, load {len(readed_topics)} channels")
    for topic_name, messages in readed_topics.items():
        logging.debug(f"\tchannel: {topic_name}, {len(messages)}")

    not_existed_topics = set(topic_names) - set(readed_topics)
    if not_existed_topics:
        logging.warning(f"Not found topics: {not_existed_topics}")

    return readed_topics


def topic_name_to_file(topic_name: str) -> str:
    return topic_name


def get_topic_sort_field(topic_name: str) -> str:
    return topic_name


def rsclbag_to_csv(bag_path: str, topics_names: Set[str], output_dir: str):
    # 创建以bag文件名命名的输出目录
    bag_output_dir = pathlib.Path(output_dir)
    bag_output_dir.mkdir(parents=True, exist_ok=True)

    grouped_message = read_bag(bag_path, topics_names)
    for topic_name in topics_names:
        csv_file_name = topic_name_to_file(topic_name)
        topic_sort_filed = get_topic_sort_field(topic_name)
        output_csv_file = bag_output_dir / f"{csv_file_name}.csv"
        message_list = grouped_message[topic_name]
        if message_list:
            flatten_data(message_list, output_csv_file, topic_sort_filed, 3)
        else:
            logging.warning("topic data is null")

    logging.info("*" * 10 + "converting finished" + "*" * 10)


def rsclbags_to_csv(bag_dir: str, topic_names: Set[str], output_dir: str, grouped: bool = False):
    bag_dir_p = pathlib.Path(bag_dir)

    for bag_file in bag_dir_p.glob("*.rsclbag"):
        logging.info(f"process {bag_file}")
        bag_name = bag_file.stem
        if grouped:
            bag_output_dir = pathlib.Path(output_dir) / bag_name
        else:
            bag_output_dir = pathlib.Path(output_dir)
        rsclbag_to_csv(str(bag_file), topic_names, str(bag_output_dir))
