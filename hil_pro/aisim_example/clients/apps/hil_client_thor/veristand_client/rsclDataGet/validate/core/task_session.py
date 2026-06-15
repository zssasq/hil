import abc
import os
import time
import logging
import subprocess
import weakref
import pty
import select
import threading

from typing import Optional, List, Iterable
from .utils import run_every


class TaskSession(abc.ABC):
    """任务会话的抽象基类"""

    def __init__(
        self,
        name: str,
        cmds: Iterable[str],
        log_file: Optional[str] = None,
        *args,
        **kwargs,
    ):
        self._name = name
        self._cmds = cmds
        self._log_file = log_file

        self._finalizer = weakref.finalize(self, self._cleanup)

    @abc.abstractmethod
    def start(self):
        """启动任务"""
        pass

    @abc.abstractmethod
    def stop(self):
        """停止任务"""
        pass

    @abc.abstractmethod
    def wait(self, timeout: float):
        """等待任务结束"""
        pass

    def wait_for_ready(self, timeout: float = 60) -> bool:
        now = start_time = time.perf_counter()
        deadline = start_time + timeout
        while now < deadline:
            now = time.perf_counter()
            if self.check_ready():
                logging.info(f"Session {self._name} ready")
                return True
            run_every(1, logging.info, f"wait for {self._name} ready {now-start_time:.3f}s")
            time.sleep(0.05)
        logging.warning(f"Session ({self._name}) start timeout")
        return False

    def _cleanup(self):
        try:
            logging.info(f"Cleaning up session: {self._name}")
            self.stop()
            self.wait()
        except Exception as e:
            logging.error(f"Error cleaning session {self._name}: {e}")

    @abc.abstractmethod
    def check_ready(self) -> bool:
        logging.debug("Default check ready, always true")
        return True


class ProcessSession(TaskSession):
    def __init__(self, name: str, cmds: Iterable[str], use_pty: bool = False, *args, **kwargs):
        super().__init__(name, cmds, *args, **kwargs)
        self._proc: Optional[subprocess.Popen] = None
        self._use_pty = use_pty
        self._pty_master = None
        self._pty_slave = None
        self._log_thread = None

    def check_ready(self) -> bool:
        """检查进程是否就绪（可以根据 stdout 或 socket 检测实现）"""
        return True

    def start(self):
        if self._use_pty:
            self._proc = self._start_with_pty()
        else:
            self._proc = self._start_with_pipe()

        log_cmd = " ".join(self._cmds)
        logging.info(f"Process session '{self._name}' ({log_cmd}) started: pid={self._proc.pid}")

        if self._log_file:
            self._start_process_log()

    def _start_with_pipe(self):
        stdout = subprocess.PIPE if self._log_file else subprocess.DEVNULL
        return subprocess.Popen(
            self._cmds,
            stdin=subprocess.DEVNULL,
            stdout=stdout,
            stderr=subprocess.STDOUT,
            text=True,
            bufsize=1,
        )

    def _start_with_pty(self):
        # for read subprocess stdout, avoid buffer overflow
        if not self._log_file:
            self._log_file = os.devnull
        self._pty_master, self._pty_slave = pty.openpty()
        return subprocess.Popen(
            self._cmds,
            stdin=self._pty_slave,
            stdout=self._pty_slave,
            stderr=self._pty_slave,
            universal_newlines=True,
        )

    def _write_log(self):
        with open(self._log_file or os.devnull, "w") as fp:
            while True:
                line = self._read_output()
                if line is None:
                    break
                fp.write(line)

        logging.debug(f"Process seesion ({self._name}) log thread stopped")

    def _start_process_log(self):
        if self._log_thread is None:
            logging.debug(f"start session({self._name}) log thread, log: {self._log_file}")
            self._log_thread = threading.Thread(target=self._write_log)
            self._log_thread.start()

    def output_process(self, output: str):
        pass

    def _read_output(self) -> Optional[str]:
        if self._proc is None or self._proc.poll() is not None:
            return None

        rfile = self._pty_master if self._use_pty else self._proc.stdout.fileno()
        rlist, _, _ = select.select([rfile], [], [], 0)
        if rlist:
            output = os.read(rlist[0], 1024).decode(errors="ignore")
            self.output_process(output)
            return output
        else:
            return ""

    def stop(self):
        if self._proc:
            self._proc.terminate()
            logging.info(f"Terminating Process session '{self._name}'")

    def wait(self, timeout: float = 10.0):
        if self._proc is None:
            logging.warning(f"Process session '{self._name}' not started")
            return 1
        if self._proc.poll() is not None:
            logging.warning(f"Process session '{self._name}' has stoped")
            return self._proc.poll()

        now = start_time = time.perf_counter()
        deadline = start_time + timeout
        while now < deadline and self._proc.poll() is None:
            now = time.perf_counter()
            run_every(
                2,
                logging.info,
                f"wait seesion ({self._name}) finish {now-start_time:.3f}s",
            )
            time.sleep(0.5)

        try:
            self._proc.terminate()
            code = self._proc.wait(timeout=0.1)
            logging.info(f"Process session ({self._name}) finish")
            return code
        except subprocess.TimeoutExpired:
            logging.warning(f"Process session ({self._name}) wait timeout")
            return None
        except Exception as e:
            logging.error(e)


class TmuxSession(TaskSession):
    def __init__(self, name: str, cmds: Iterable[str], *args, **kwargs):
        super().__init__(name, cmds, *args, **kwargs)

    def check_ready(self) -> bool:
        """检查进程是否就绪（可以根据 stdout 或 socket 检测实现）"""
        return True

    def start(self):
        if os.system(f"tmux has-session -t {self._name} 2>/dev/null") == 0:
            os.system(f"tmux kill-session -t {self._name}")
            time.sleep(1)

        run_cmd = " ".join(self._cmds)
        session_cmd = f"tmux new-session -d -s {self._name} {run_cmd}"
        code = os.system(session_cmd)
        logging.info(f"Tmux session '{self._name}' ({run_cmd}) started, ret={code}")

        if self._log_file:
            os.system(f"tmux capture-pane -t {self._name} -p > {self._log_file}")

    def stop(self):
        os.system(f"tmux send-keys -t {self._name} C-c")
        logging.info(f"Tmux session '{self._name}' sent Ctrl+C")

    def wait(self, timeout: float = 10):
        interval: float = 0.5
        deadline = time.perf_counter() + timeout
        while time.perf_counter() < deadline:
            if os.system(f"tmux has-session -t {self._name} 2>/dev/null"):
                logging.info(f"Tmux session '{self._name}' ended")
                return True
            time.sleep(interval)
        logging.warning(f"Tmux session '{self._name}' did not end in time")
        os.system(f"tmux kill-session -t {self._name}")

        return False
