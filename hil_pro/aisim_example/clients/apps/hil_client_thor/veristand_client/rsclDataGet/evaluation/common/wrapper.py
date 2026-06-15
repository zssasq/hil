import os
from functools import wraps
import time
from typing import Optional, Callable, Any, Dict, List

from contextlib import redirect_stdout


def suppress_print(func, *args, **kwargs):
    with open(os.devnull, "w") as f, redirect_stdout(f):
        return func(*args, **kwargs)


def timeit(tag: Optional[str] = None, tag_bind: Optional[str] = None):
    def decorator(func: Callable):
        arg_names = func.__code__.co_varnames
        arg_index = arg_names.index(tag_bind) if tag_bind in arg_names else -1

        @wraps(func)
        def wrapper(*args, **kwargs):
            start = time.time()
            result = func(*args, **kwargs)
            end = time.time()

            extra_info = ""
            if tag:
                extra_info = f"({tag})"
            if tag_bind:
                if tag_bind in kwargs:
                    extra_info += f"({tag_bind}={kwargs[tag_bind]})"
                elif arg_index > -1 and arg_index < len(args):
                    extra_info += f"({tag_bind}={args[arg_index]})"

            print(f"[{func.__name__}]{extra_info} finished in {end - start:.4f} s")
            return result

        return wrapper

    return decorator
