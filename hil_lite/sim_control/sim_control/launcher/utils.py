import shlex
from typing import List
import os
from datetime import datetime
import functools
import re

from .base import CMD, CONTAINER_NAME

IGNORE_COMMANDS = {"bash", "/bin/bash", "sh", "/bin/sh", "setsid", "nohup", "env", "sudo", "exec"}
IGNORE_ARGUMENTS_AFTER = {
    "bash": ["-c"],
    "sh": ["-c"],
}


def get_clean_command(cmds: CMD) -> List[str]:
    """清理命令列表，去掉忽略的命令和参数"""
    clean_cmd = []
    previous_cmd = None

    if isinstance(cmds, str):
        cmds = shlex.split(cmds)

    for cmd in cmds:
        if previous_cmd in IGNORE_ARGUMENTS_AFTER and cmd in IGNORE_ARGUMENTS_AFTER[previous_cmd]:
            previous_cmd = None
            continue

        if cmd in IGNORE_COMMANDS:
            previous_cmd = cmd
            continue

        previous_cmd = None
        clean_cmd.append(cmd)

    return clean_cmd


def reset_env() -> None:
    try:
        ret_code = os.system("sudo pkill -f CarlaUE4")
        ret_code = os.system(f"docker restart {CONTAINER_NAME}")
        print(ret_code)
    except Exception:
        return None


def get_bag_path(xosc: str) -> str:
    bagname = os.path.splitext(os.path.basename(xosc))[0]
    today = datetime.now()
    today_str = f"{today.month:02d}{today.day:02d}"
    time_str = f"{today_str}{today.hour:02d}{today.minute:02d}"
    bagpath = f"ws/record/{today_str}/{time_str}_{bagname}"
    return bagpath


def log_function_call(func):
    @functools.wraps(func)
    def wrapper(*args, **kwargs):
        print(f"Calling function: {func.__name__}")
        print(f"Arguments: {args}, Keyword Arguments: {kwargs}")

        result = func(*args, **kwargs)

        print(f"Return value: {result}")
        return result

    return wrapper


ANSI_ESCAPE = re.compile(r"\x1B\[[0-?9;]*[mK]")


def strip_ansi(text):
    """去除 ANSI 控制码"""
    return ANSI_ESCAPE.sub("", text).strip()


def format_text_with_color(text):
    """根据 ANSI 控制码格式化文本"""
    color_mapping = {
        "30": "black",
        "31": "red",
        "32": "green",
        "33": "yellow",
        "34": "blue",
        "35": "magenta",
        "36": "cyan",
        "37": "white",
        "40": "black",
        "41": "red",
        "42": "green",
        "43": "yellow",
        "44": "blue",
        "45": "magenta",
        "46": "cyan",
        "47": "white",
    }

    styles = {
        "1": "font-weight: bold;",
        "4": "text-decoration: underline;",
    }

    html = ""

    for part in text.split("\033"):
        if not part:
            continue

        if ";" in part:
            code, part_text = part.split("m", 1)
            code = code.strip()
            for c in code.split(";"):
                c = c.strip()
                if c in color_mapping:
                    color = color_mapping[c]
                    html += f'<span style="color:{color};">'
                elif c in styles:
                    html += f'<span style="{styles[c]}">'
            html += part_text
            html += "</span>" * len(code.split(";"))
        else:
            html += part

    return html.replace("\n", "<br>")
