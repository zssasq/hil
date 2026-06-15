import subprocess
import signal
import shlex
import time
import os
import psutil

from .base import CMD, CONTAINER_NAME
from .utils import get_clean_command


def get_process_id(command: str) -> int:
    try:
        pid = subprocess.check_output(["pgrep", "-f", command]).strip()
        return int(pid.decode()) if pid else 0
    except subprocess.CalledProcessError:
        return 0


def try_stop_process(command: CMD, try_signal: signal.Signals = signal.SIGTERM) -> None:
    signales = [signal.SIGINT, signal.SIGTERM, signal.SIGKILL]
    try_signal = try_signal or signal.SIGTERM
    sig_index = signales.index(try_signal)

    command = shlex.join(get_clean_command(command))
    pid = get_process_id(command)

    if not psutil.pid_exists(pid):
        return

    pgid = os.getpgid(pid)
    os.killpg(pgid, try_signal)

    time.sleep(1)
    while psutil.pid_exists(pid):
        sig_index = sig_index + 1 if sig_index + 1 < len(signales) else sig_index
        try_signal = signales[sig_index]
        os.killpg(pgid, try_signal)
        time.sleep(1)


def try_stop_Popen(proc: subprocess.Popen, term_signal: signal.Signals = signal.SIGTERM):
    if proc is None or proc.poll() is not None:
        "process has terminated"
        return

    print("start terminate proc ", proc.args)

    signales = [signal.SIGINT, signal.SIGTERM, signal.SIGKILL]
    try_signal = term_signal or signal.SIGTERM
    sig_index = signales.index(try_signal)
    pgid = os.getpgid(proc.pid)

    try_count = 1
    while proc.poll() is None:
        os.killpg(pgid, try_signal)
        try:
            proc.wait(1)
        except subprocess.TimeoutExpired:
            pass

        sig_index = sig_index + 1 if sig_index + 1 < len(signales) else sig_index
        try_signal = signales[sig_index]

        try_count += 1

        if try_count > 3:
            break
    else:
        return


def get_container_process_id(container_name: str, command: str) -> str:
    try:
        process_id = subprocess.check_output(
            ["docker", "exec", container_name, "pgrep", "-f", command]
        ).strip()
        return process_id.decode()
    except subprocess.CalledProcessError:
        return None


def get_container_process_gid(container_name: str, pid: str) -> str:
    """获取容器中的进程的 group id"""
    try:
        pgid = subprocess.check_output(
            ["docker", "exec", container_name, "ps", "-o", "pgid=", "-p", pid]
        ).strip()
        return pgid.decode()
    except subprocess.CalledProcessError:
        return None


def stop_docker_process(
    container_name: str, process_id: str, term_signal: signal.Signals = signal.SIGTERM
) -> None:
    res = subprocess.run(
        ["docker", "exec", container_name, "kill", f"-{term_signal}", str(process_id)]
    )
    print(res.returncode)


def stop_docker_process_group(
    container_name: str, pgid: str, term_signal: signal.Signals = signal.SIGTERM
) -> None:
    res = subprocess.run(["docker", "exec", container_name, "kill", f"-{term_signal}", f"-{pgid}"])
    print(res.returncode)


def try_stop_container_process(
    container_name: str, command: CMD, try_signal: signal.Signals = signal.SIGTERM
) -> None:
    signales = [signal.SIGINT, signal.SIGTERM, signal.SIGKILL]
    try_signal = try_signal or signal.SIGTERM
    sig_index = signales.index(try_signal)

    command = shlex.join(get_clean_command(command))

    print("try to stop container proc: ", command)

    pid = get_container_process_id(container_name, command)

    if pid:
        pgid = get_container_process_gid(container_name, pid)
        if not pgid:
            return

        stop_docker_process_group(container_name, pgid, try_signal)

        time.sleep(1)
        while get_container_process_id(container_name, command):
            sig_index = sig_index + 1 if sig_index + 1 < len(signales) else sig_index
            try_signal = signales[sig_index]
            stop_docker_process_group(container_name, pgid, try_signal)
            time.sleep(1)
    # pass
