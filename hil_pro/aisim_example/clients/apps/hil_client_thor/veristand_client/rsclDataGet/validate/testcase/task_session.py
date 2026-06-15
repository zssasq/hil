import os
from typing import Optional

from validate.core.task_session import ProcessSession
from validate.testcase.runtime_conf import GLOBAL_CONFIG


class ReplaySession(ProcessSession):
    def __init__(
        self,
        name: str,
        data_path: str,
        has_board: bool = True,
        use_pty: bool = False,
        log_file: Optional[str] = None,
        *args,
        **kwargs,
    ):

        cmds = [
            "run_replay",
            "--data_path",
            data_path,
            "--mode",
            GLOBAL_CONFIG.replay_mode,
        ]
        if has_board:
            cmds += [
                "--board_ip",
                GLOBAL_CONFIG.board_ip,
                "--board_user",
                GLOBAL_CONFIG.board_user,
                "--board_password",
                GLOBAL_CONFIG.board_password,
            ]
        super().__init__(name, cmds, use_pty, *args, **kwargs)
        self._log_file = log_file or os.devnull
        self._ready = False
        self._buf = ""

    def check_ready(self) -> bool:
        return self._ready

    def output_process(self, output: str):
        if output is None:
            return
        self._buf += output
        if "[Information]" in self._buf:
            self._ready = True

        if len(self._buf) > 128:
            self._buf = self._buf[-128]
