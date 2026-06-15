import yaml
import logging

from typing import List, Dict, Any, Union, Tuple, Optional, get_args, get_origin
from dataclasses import dataclass, field, fields


@dataclass
class RuntimeConfig:
    log_level: str = field(default="info")
    log_file: Optional[str] = field(default=None)
    has_board: bool = field(default=False)
    board_ip: Optional[str] = field(default=None)
    board_user: Optional[str] = field(default=None)
    board_password: Optional[str] = field(default=None)
    result_dir: Optional[str] = field(default="/data/senseauto_data/rss_result")
    replay_mode: str = field(default="thor/offline_Main_HNOP_bynav")


GLOBAL_CONFIG = RuntimeConfig()


def is_instance_of(value, annotation) -> bool:
    """运行时检查 value 是否符合 annotation 类型"""
    if annotation is Any:
        return True

    origin = get_origin(annotation)
    args = get_args(annotation)

    # 普通类型 (int, str, etc.)
    if origin is None:
        return isinstance(value, annotation)

    # Union / Optional
    if origin is Union:
        return any(is_instance_of(value, arg) for arg in args)

    # List[T]
    if origin is list or origin is List:
        if not isinstance(value, list):
            return False
        if not args:  # 没有泛型参数
            return True
        return all(is_instance_of(v, args[0]) for v in value)

    # Dict[K, V]
    if origin is dict or origin is Dict:
        if not isinstance(value, dict):
            return False
        if not args:
            return True
        k_type, v_type = args
        return all(is_instance_of(k, k_type) and is_instance_of(v, v_type) for k, v in value.items())

    # Tuple[T1, T2, ...]
    if origin is tuple or origin is Tuple:
        if not isinstance(value, tuple):
            return False
        if not args:
            return True
        if len(args) == 2 and args[1] is Ellipsis:  # Tuple[T, ...]
            return all(is_instance_of(v, args[0]) for v in value)
        if len(value) != len(args):
            return False
        return all(is_instance_of(v, t) for v, t in zip(value, args))

    return isinstance(value, annotation)


def load_runtime_config(yaml_file: str, **config: RuntimeConfig) -> RuntimeConfig:
    global GLOBAL_CONFIG

    def update_config(config_dict: Dict[str, Any]):
        for f in fields(RuntimeConfig):
            if f.name in config_dict:
                v = config_dict.get(f.name)
                if is_instance_of(v, f.type):
                    setattr(GLOBAL_CONFIG, f.name, v)

    try:
        with open(yaml_file, "r") as f:
            content: dict = yaml.safe_load(f)
            update_config(content)
    except Exception as e:
        logging.exception(e)

    try:
        update_config(config)
    except Exception as e:
        logging.exception(e)
    finally:
        return GLOBAL_CONFIG
