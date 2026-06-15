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
        # hcp_dir = pathlib.Path(__file__).parent.parent.parent / "configs/hcp"
        hcp_dir = pathlib.Path(__file__).parent / "configs/hcp"
        print("path: ",hcp_dir)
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
            # raise DatasetError(f"hcp version is not match to rsclbag file")
            print(f"hcp version is not match to rsclbag file")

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
        
        # print("=== parse_message_fields called ===")
        # print("message_name:", message_name)
        # print("struct_name:", self.udp_message_structs.get(message_name))
        # print("fields:", fields)
        # print("message type:", type(message))
        # print("message len:", len(message) if message else "None")
        # print("message head:", message[:32].hex() if message else None)

        
        struct_name, _ = self.udp_message_structs[message_name]

        return self.parse_data_fields(message, struct_name, fields)

    def  parse_udp_message(
        self, message: Dict[str, Any], message_name: str, fields: Optional[List[str]] = None
    ) -> Dict[str, Any]:
        if message_name in self.udp_message_structs and message_name.endswith("udp") and "udpData" in message:
            parsed_data = self.parse_message_fields(message["udpData"], message_name, fields)
            del message["udpData"]
            message.update(parsed_data)
            return message
        else:
            return message
