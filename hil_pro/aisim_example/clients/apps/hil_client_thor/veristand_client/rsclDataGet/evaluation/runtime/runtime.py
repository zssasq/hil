import yaml
import logging
import argparse

from pathlib import Path
from typing import List, Dict, Any, Union, Tuple, Optional, get_args, get_origin, Literal
from dataclasses import dataclass, field, fields

from .logger import init_logger


@dataclass
class RuntimeConfig:
    log_level: str = field(default="debug")
    log_file: Optional[str] = field(default=None)
    output_dir: Optional[str] = field(default="/data/senseauto_data/eval_result")

    export_table: bool = field(default=True)
    export_plot: Literal["png", "html", "all", "none"] = field(default="png")
    # None, csv, json
    export_summary: Optional[Literal["csv", "json"]] = field(default="csv")

    begin_time: float = field(default=0)
    end_time: float = field(default=70)


RUNTIME_CONFIG = RuntimeConfig()


def _is_instance_of(value, annotation) -> bool:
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
        return any(_is_instance_of(value, arg) for arg in args)

    # List[T]
    if origin is list or origin is List:
        if not isinstance(value, list):
            return False
        if not args:  # 没有泛型参数
            return True
        return all(_is_instance_of(v, args[0]) for v in value)

    # Dict[K, V]
    if origin is dict or origin is Dict:
        if not isinstance(value, dict):
            return False
        if not args:
            return True
        k_type, v_type = args
        return all(_is_instance_of(k, k_type) and _is_instance_of(v, v_type) for k, v in value.items())

    # Tuple[T1, T2, ...]
    if origin is tuple or origin is Tuple:
        if not isinstance(value, tuple):
            return False
        if not args:
            return True
        if len(args) == 2 and args[1] is Ellipsis:  # Tuple[T, ...]
            return all(_is_instance_of(v, args[0]) for v in value)
        if len(value) != len(args):
            return False
        return all(_is_instance_of(v, t) for v, t in zip(value, args))

    # Literal
    if origin is Literal:
        return value in args
    return isinstance(value, (annotation, origin))


def load_runtime_config(yaml_file: Optional[str], **config: Any) -> RuntimeConfig:
    global RUNTIME_CONFIG

    def parse_field_value(target_type, v: str) -> Any:
        origin = get_origin(target_type)
        args = get_args(target_type)

        print(f"target_type: {target_type}, origin: {origin}, args: {args}, v: {v}")

        if origin is None:
            if target_type is type(None):
                if v.lower() in ["none", "null", "nil"]:
                    return None
                else:
                    raise ValueError(f"value {v} is not None")
            elif target_type is bool:
                if v.lower() in ["true", "yes", "1", "on"]:
                    return True
                elif v.lower() in ["false", "no", "0", "off"]:
                    return False
                else:
                    raise ValueError(f"value {v} is not a boolean")

            return target_type(v)
        elif origin is Union:
            for f in args:
                try:
                    return parse_field_value(f, v)
                except Exception as e:
                    # logging.exception(e)
                    continue
            raise ValueError(f"value {v} is not in union {args}")
        elif origin is Literal:
            if v in args:
                return v
            else:
                raise ValueError(f"value {v} is not one of allowed values: {args}")

        elif origin is List or origin is Dict or origin is Tuple:
            raise ValueError(f"Not supported type: {origin}")
        else:
            return target_type(v)

    def update_config(config_dict: Dict[str, Any]):
        for f in fields(RuntimeConfig):
            if f.name not in config_dict:
                continue

            try:
                v = config_dict.get(f.name)
                val = parse_field_value(f.type, v)
                setattr(RUNTIME_CONFIG, f.name, val)
            except Exception as e:
                logging.warning(f"failed to parse field {f.name} with value {v}")
                logging.exception(e)

    try:
        if yaml_file:
            with open(yaml_file, "r") as f:
                content: dict = yaml.safe_load(f)
                update_config(content)
    except FileNotFoundError:
        pass
    except Exception as e:
        logging.exception(e)
    try:
        update_config(config)
    except Exception as e:
        logging.exception(e)
    finally:
        return RUNTIME_CONFIG


def parse_args_with_extras(parser: argparse.ArgumentParser) -> Tuple[argparse.Namespace, Dict[str, Any]]:
    args, extras = parser.parse_known_args()

    extra_dict = {}
    key = None
    for item in extras:
        if item.startswith("--"):
            key = item.lstrip("-")
            extra_dict[key] = True
        else:
            if key is not None:
                extra_dict[key] = item
                key = None

    return args, extra_dict


def init_runtime(parser: argparse.ArgumentParser) -> argparse.Namespace:
    parser.add_argument("-c", "--config", type=Path, help="runtime config")
    args, extra = parse_args_with_extras(parser)

    load_runtime_config(args.config, **extra)
    init_logger(RUNTIME_CONFIG.log_level, RUNTIME_CONFIG.log_file)
    logging.debug(f"init runtime, log_level = {RUNTIME_CONFIG.log_level}, log_file = {RUNTIME_CONFIG.log_file}")

    logging.info(RUNTIME_CONFIG)

    return args
