import time
import inspect
import argparse

from typing import Callable, TypeVar, Tuple, Dict, Any
from typing_extensions import ParamSpec

_P = ParamSpec("P")
_R = TypeVar("R")


def run_every(interval: float, func: Callable[_P, _R], *args: _P.args, **kwargs: _P.kwargs) -> _R:
    """
    以指定的时间间隔执行函数
    """
    if not hasattr(run_every, "_last_call_times"):
        run_every._last_call_times = {}
    last_time = run_every._last_call_times

    frame = inspect.currentframe().f_back
    f_name, f_line = frame.f_code.co_filename, frame.f_lineno

    now = time.perf_counter()

    key = (f_name, f_line)
    last_exec_time = last_time.get(key, 0)

    if now - last_exec_time >= interval:
        last_time[key] = now
        return func(*args, **kwargs)


def parse_args_with_extras(parser: argparse.ArgumentParser) -> Tuple[argparse.Namespace, Dict[str, Any]]:
    args, extras = parser.parse_known_args()

    def auto_cast(val: str):
        """自动类型转换：bool/int/float/str"""
        if val.lower() in {"true", "false"}:
            return val.lower() == "true"
        try:
            return int(val)
        except ValueError:
            try:
                return float(val)
            except ValueError:
                return val

    extra_dict = {}
    key = None
    for item in extras:
        if item.startswith("--"):
            key = item.lstrip("-")
            extra_dict[key] = True
        else:
            if key is not None:
                extra_dict[key] = auto_cast(item)
                key = None

    return args, extra_dict
