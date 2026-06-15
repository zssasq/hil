import time
import inspect
from functools import wraps

from typing import Callable, TypeVar
from typing_extensions import ParamSpec


_P = ParamSpec("P")
_R = TypeVar("R")


def rate_limited(func: Callable[_P, _R]) -> Callable[_P, _R]:
    """
    控制函数的调用次数, 防止过于频繁的调用

    在调用时，使用 interval = x 指定函数的执行间隔
    """
    last_time = {}

    @wraps(func)
    def wrapper(*args: _P.args, interval: float = 1.0, **kwargs: _P.kwargs) -> _R:
        """
        interval: float
        """
        frame = inspect.currentframe().f_back
        f_name, f_line = frame.f_code.co_filename, frame.f_lineno

        now = time.perf_counter()
        # key = func  # 这里可以改成按不同标识分开，比如 (func, id) 等
        # last_exec_time, last_interval = last_time.get(key, (0, None))

        # if last_interval != interval:  # 如果调用时间隔参数变了，就重置
        #     last_exec_time = 0

        # if now - last_exec_time >= interval:
        #     last_time[key] = (now, interval)
        #     return func(*args, **kwargs)

        key = (f_name, f_line)
        last_exec_time = last_time.get(key, 0)

        if now - last_exec_time >= interval:
            last_time[key] = now
            return func(*args, **kwargs)

    return wrapper
