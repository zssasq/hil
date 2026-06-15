import time
import os
import logging

from typing import Any, Optional, List, Tuple, Dict, Union, Literal
from functools import partial,lru_cache
from copy import deepcopy

import sys
# 把 rsclDataGet 加入 sys.path
BASE_DIR = os.path.dirname(os.path.abspath(__file__))  # rsclDataGet
sys.path.append(BASE_DIR)

import rsclpy
import capnp

from validate.common.safe_value import SafeValue

from udp_praser_lib import UdpMessageParser
import re

"""
全局的mapping配置, 指定 topic 对应的消息类型
"""
TOPIC_SCHEMA_MAPPING = {
    "/sensor/imu": ("ad_sensor/sensor.capnp", "Imu"),
    "/mcu/vehicle_processing": ("ad_planning/planning.capnp", "Vehicleprocessing"),
    # "/tap_as_cmd": ("ad_tap/as_command.capnp", "AsCmdLgSafe"),
    "/canbus/vehicle_report": ("ad_vehicle/vehicle.capnp", "VehicleReport"),
    "/sensor/camera/center_camera_fov30/encode": ("ad_gac/camera.capnp", "CameraEncodedStruct"),
    "/sensor/camera/center_camera_fov120/encode": ("ad_gac/camera.capnp", "CameraEncodedStruct"),
    "/sensor/camera/left_front_camera/encode": ("ad_gac/camera.capnp", "CameraEncodedStruct"),
    "/sensor/camera/right_front_camera/encode": ("ad_gac/camera.capnp", "CameraEncodedStruct"),
    "/sensor/camera/left_rear_camera/encode": ("ad_gac/camera.capnp", "CameraEncodedStruct"),
    "/sensor/camera/right_rear_camera/encode": ("ad_gac/camera.capnp", "CameraEncodedStruct"),
    "/sensor/camera/rear_camera/encode": ("ad_gac/camera.capnp", "CameraEncodedStruct"),
    # "/mcu/nop_status": ("", ""),
    "/mcu/state_machine": ("ad_planning/planning.capnp", "MCUStateMachineInfo"),
    # "/parking/uic_fsm/cmd": ("", ""),
    "/tap/as_display": ("ad_tap/as_display.capnp", "AsDisplay"),
    "/tap/as_cmd": ("ad_tap/as_command.capnp", "AsCommand"),
    "/tap/as_debug": ("ad_tap/as_debug.capnp", "ActiveSafetyDebug"),
    "/decision_planning/planning_state": ("ad_planning/planning.capnp", "PlanningState"),
    "/perception/fusion/object": ("perception/perception.capnp", "ObjectFrame"),
    # UDP
    "/mcu/control_platform/udp": ("ad_mcu/amcu.capnp","UdpRaw"),
}

@lru_cache(maxsize=128)
def parse_field_path(path: str) -> List[Tuple[str, Union[int, Literal["*"], None]]]:
    """将路径 'a.b[1].c[*]' 解析为 [('a', None), ('b', 1), ('c', '*')]"""
    parts = []
    for part in path.split("."):
        while part:
            m = re.match(r"([^\[\]]+)(?:\[(.*?)\])?", part)
            if not m:
                break
            key, idx = m.groups()
            if idx == "*":
                parts.append((key, "*"))
            elif idx is not None:
                parts.append((key, int(idx)))
            else:
                parts.append((key, None))
            part = part[m.end() :]
    return parts


def get_by_path(
    obj: Any, path: List[Tuple[str, Union[int, Literal["*"], None]]], p_idx: int = 0, default: Any = None
) -> Any:
    """根据路径提取数据"""
    if obj is None or p_idx >= len(path):
        return deepcopy(obj) if obj is not None else default

    key, idx = path[p_idx]

    if key not in obj:
        return default
    value = obj[key]

    # 情况一：明确索引
    if isinstance(idx, int):
        if not isinstance(value, list) or idx >= len(value):
            return default
        return get_by_path(value[idx], path, p_idx + 1, default)

    # 情况二：通配符或省略
    elif idx == "*" or (idx is None and isinstance(value, list)):
        path[p_idx] = (key, "*")
        return [get_by_path(v, path, p_idx + 1, default) for v in value]

    # 情况三：普通字段
    else:
        return get_by_path(value, path, p_idx + 1, default)


def get_nested_value(data: Dict[str, Any], field: str, default: Any = None) -> Any:
    """
    从嵌套字典中获取值

    Args:
        data: 嵌套字典
        field: 字段路径列表，如 'a.b.c', 'a.b[1].c[*]'
        default: 默认值

    Returns:
        获取到的值
    """

    if field in data:
        return data[field]

    path = parse_field_path(field)
    return get_by_path(data, path, default=default)


class InjectClient:
    def __init__(self, mapping_list: List[str] = [], sub_list: List[str] = []):
        self._node = None
        self._client = None

        self._mapping_list = mapping_list
        self._sub_list = sub_list

        self._context = {}
        self._rscl_subs = []

        self.udp_parser = None
        self.init_client()

    def init_client(self):
        rsclpy.init()
        while not rsclpy.ok():
            time.sleep(1)
            logging.info("等待Injection Client 节点初始化...")

        node = rsclpy.Node("pyfault_injection_node")
       

        # 需要 import 对应的 capnp 文件，并按照 field 从回调中取值
        # sub callback 按照设置将值保存在一个 context 中，topic:field 方式取值
        import_dirs = [
            "/opt/senseauto_active/senseauto-msgs/",
            "/opt/senseauto_active/senseauto-msgs/ad_msg_idl/",
            os.path.dirname(os.path.dirname(capnp.__file__)),
        ]

        def sub_callback(topic_name: str, data: Any):
            # logging.info(f'Sub topic: {topic_name}')
            self._context[topic_name] = data

        capnp_cache = {}
        for topic in self._sub_list:
            logging.info(f"Subscribe {topic}")
            schema_file, cls_name = TOPIC_SCHEMA_MAPPING.get(topic)

            if schema_file in capnp_cache:
                message_capnp = capnp_cache[schema_file]
                logging.info(f"load schema({schema_file}) from cache")
            else:
                capnp_file = os.path.join("/opt/senseauto_active/senseauto-msgs/ad_msg_idl/", schema_file)
                message_capnp = capnp.load(capnp_file, imports=import_dirs)
                capnp_cache[schema_file] = message_capnp

            message_cls = getattr(message_capnp, cls_name, None)

            sub = node.create_subscriber(topic, message_cls, partial(sub_callback, topic))
            self._rscl_subs.append(sub)

        while not rsclpy.ok():
            time.sleep(1)
            logging.info("等待Injection Client 节点初始化...")

        self._node = node
        # self._client = client
        self.udp_parser = UdpMessageParser()
        time.sleep(1)


    def stop(self):
        self.cleanup()
        rsclpy.shutdown()
        rsclpy.waitforshutdown()

    def get_topic_value(self, topic: str, field: str, default: Any = None) -> SafeValue:
        # def get_nested(ori_obj, path: str, _default: Any):
        #     import re

        #     parts = re.split(r"\.(?![^\[]*\])", path)
        #     obj = ori_obj
        #     for p in parts:
        #         if obj is None:
        #             return None
        #         match = re.match(r"(\w+)(\[(\d+)\])?", p)
        #         if not match:
        #             raise ValueError(f"Invalid path segment: {p}")

        #         attr = match.group(1)
        #         index = match.group(3)

        #         obj = getattr(obj, attr, _default)

        #         if obj and index is not None:
        #             index = int(index)
        #             obj = obj[int(index)] if index < len(obj) else _default
        #     return obj

        topic_msg = self._context.get(topic)
        # if (field=='CA_Data.AES_ESA.AES_ESA_Mode'):

        if topic_msg is None:
            return SafeValue(default)

        try:
            topic_msg = topic_msg.to_dict()
        except RuntimeError as e:
            return SafeValue(default)

        # if topic_msg is not None:
        #     topic_msg = topic_msg.to_dict()
        # else:
        #     return SafeValue(0)
        topic_msg = self.udp_parser.parse_udp_message(topic_msg, topic)
            
        v = get_nested_value(topic_msg, field, default)
        return SafeValue(v)

    def get_topic_value_safe(self, topic: str, field: str, for_logic: bool = False, default: Any = None) -> Any:
        val = self.get_topic_value(topic, field, default)

        if val is None:
            if for_logic:
                return False
            return None
        return val

    def send_command(self, cmd: str, *args):
        op_dispatch = {
            "r": self.repeat_command,
            "rep": self.repeat_command,
            "repeat": self.repeat_command,
            "f": self.freq_command,
            "s": self.stop_command,
            "set": self.update_command,
            "unset": self.update_command,
        }

        if not cmd in op_dispatch:
            raise TypeError(f"Dont supported cmd: {cmd} {args}")

        op_func = op_dispatch.get(cmd)
        return op_func(*args)

    def repeat_command(self, topic: str, state: bool):
        req = self._build_command("pub", [topic])
        response = self._client.send_request(req)

        value = "on" if state else "off"
        req = self._build_command("repeat", [value])
        response = self._client.send_request(req)

        logging.debug(response.cmd)

    def freq_command(self, topic: str, freq: int):
        req = self._build_command("p", [topic])
        response = self._client.send_request(req)
        logging.debug(f"select channel {topic}:{response}")
        req = self._build_command("freq", [str(freq)])
        response = self._client.send_request(req)

        logging.info(f"InjectClient: set {topic} freq {freq}, res {response}")

    def stop_command(self, topic: str, state: bool):
        cmd = "stop" if state else "start"
        req = self._build_command(cmd, [topic])
        response = self._client.send_request(req)

        logging.debug(response.cmd)

    def update_command(self, topic: Optional[str] = None, field: Optional[str] = None, value: Optional[Any] = None):
        if topic is None:
            req = self._build_command("clear", [topic])
            response = self._client.send_request(req)
        else:
            req = self._build_command("pub", [topic])
            response = self._client.send_request(req)

            if field is not None:
                field = field.replace(".", "::")
                req = self._build_command("set", [str(field), str(value)])
            else:
                req = self._build_command("unset", [])

            response = self._client.send_request(req)

        logging.debug(response.cmd)

    def _build_command(self, cmd: str, value_list: List[str]):
        message = inject_command_capnp.InjectionCommand.new_message()
        message.cmd = cmd
        values = message.init("values", len(value_list))
        for i, value in enumerate(value_list):
            values[i] = str(value)
        logging.debug(f"build message: {message}")
        return message

    def format_command(self, req):
        values_str = ", ".join(f'"{v}"' for v in req.values)
        return f"Req Command: {req.cmd} (values: [{values_str}])"

    def cleanup(self):
        """清理函数, 发送clear命令"""
        try:
            if self._client:
                logging.info("发送清除命令...")
                req = self._build_command("clear", [])
                self._client.send_request(req)
                logging.info("已发送清除命令")
        except Exception as e:
            logging.info(f"发送清除命令时出错: {e}")
