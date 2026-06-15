import time
import logging
import os

from pathlib import Path
from abc import ABC, abstractmethod
from dataclasses import dataclass, field, fields
from typing import List, Dict, Any, Union, Tuple, Optional, get_args, get_origin

from validate.common.oss_client import download_data
from validate.core.utils import parse_args_with_extras
from validate.core.task_scheduler import TaskScheduler
from validate.core.task_session import TmuxSession, ProcessSession
from validate.core.rscl_conf_manager import update_rscl_mapping
from validate.testcase.runtime_stub1 import condition_dt
from validate.testcase.inject_client import InjectClient
from validate.testcase.task_session import ReplaySession
from validate.testcase.runtime_conf import GLOBAL_CONFIG, load_runtime_config


@dataclass
class TestcaseMeta:
    name: str
    author: str
    data_url: str
    data_path: str
    mapping_topics: List[str]
    subscribe_topics: List[str]
    record_path: str


class Runtime(ABC):
    def __init__(self, meta: TestcaseMeta, *args, **kwargs) -> None:
        self._meta = meta
        self.t0 = None
        self.context = {}

        self.task_scheduler = TaskScheduler()
        self.inject_client: InjectClient = None

        self.record_session: ProcessSession = None
        self.replay_session: ReplaySession = None
        self.inject_session: ProcessSession = None

        self._init_logger()

        self.reset_env()
        self.init_components()

    @property
    def t(self) -> float:
        if self.t0 is None:
            return -1
        return time.time() - self.t0

    @abstractmethod
    def prepare(self):
        pass

    @abstractmethod
    def run_steps(self):
        pass

    @abstractmethod
    def run_expects(self):
        pass

    def _init_logger(self):
        level_name = GLOBAL_CONFIG.log_level.upper()
        level = logging._nameToLevel.get(level_name, logging.INFO)

        log_file = GLOBAL_CONFIG.log_file
        if log_file:
            logging.basicConfig(
                level=level,
                format="%(asctime)s [%(levelname)s] %(filename)s:%(lineno)d - %(message)s",
                filename=log_file,
            )
        else:
            logging.basicConfig(
                level=level,
                format="%(asctime)s [%(levelname)s] %(filename)s:%(lineno)d - %(message)s",
            )

    def reset_env(self):
        if not Path(self._meta.data_path).is_dir():
            download_data(self._meta.data_url, self._meta.data_path)

        topics = self._meta.mapping_topics
        topic_mapping = [(t, t + "/mock") for t in topics]
        exclude_nodes = ["InjectionComponent"]

        x86_conf_file = "/opt/senseauto/senseauto-config/active/resource_cfg/rscl_config/mdc-x86/rscl.pb.txt"
        update_rscl_mapping(x86_conf_file, None, topic_mapping, exclude_nodes)

        if not GLOBAL_CONFIG.has_board:
            return

        board_conf_file = "/opt/senseauto/senseauto-config/active/resource_cfg/rscl_config/mdc/rscl.pb.txt"
        board_tmp_file = "/tmp/rscl.pb.txt"
        update_rscl_mapping(board_conf_file, board_tmp_file, topic_mapping, exclude_nodes)

        cmd = f"sshpass -p {GLOBAL_CONFIG.board_password} scp -o StrictHostKeyChecking=False {board_tmp_file} {GLOBAL_CONFIG.board_user}@{GLOBAL_CONFIG.board_ip}:{board_tmp_file}"
        logging.info(cmd)
        os.system(cmd)

        cmd = f"sshpass -p {GLOBAL_CONFIG.board_password} ssh -o StrictHostKeyChecking=False {GLOBAL_CONFIG.board_user}@{GLOBAL_CONFIG.board_ip} sudo cp {board_tmp_file} {board_conf_file}"
        logging.info(cmd)
        os.system(cmd)

    def init_components(self):
        meta = self._meta

        replay_session = ReplaySession("replay_session", meta.data_path, has_board=GLOBAL_CONFIG.has_board)
        replay_session.start()
        replay_session.wait_for_ready()
        self.replay_session = replay_session

        record_dir = Path(GLOBAL_CONFIG.result_dir, meta.record_path)
        record_dir.mkdir(parents=True, exist_ok=True)
        record_bag = str(record_dir / meta.name)
        record_session = ProcessSession("record", ["rsclbag", "record", record_bag])
        record_session.start()
        self.record_session = record_session

        inject_session = ProcessSession(
            "inject", ["/opt/senseauto_active/senseauto-rscl/example/injection"], use_pty=True
        )
        inject_session.start()
        inject_session.wait_for_ready()
        self.inject_session = inject_session

        self.inject_client = InjectClient(meta.mapping_topics, meta.subscribe_topics)

    def session_post(self):
        """
        Session完成后，需要将板端日志拷贝至目标位置
        """

        if not GLOBAL_CONFIG.has_board:
            return

        runtime_fault = "/data/fm/senseauto_runtime_fault_list"
        record_dir = Path(GLOBAL_CONFIG.result_dir, self._meta.record_path)

        cmd = f"sshpass -p {GLOBAL_CONFIG.board_password} scp -o StrictHostKeyChecking=False {GLOBAL_CONFIG.board_user}@{GLOBAL_CONFIG.board_ip}:{runtime_fault} {record_dir}"
        logging.info(f"copy log: {runtime_fault}")
        os.system(cmd)

    def run(self):
        self.prepare()
        self.run_steps()
        self.replay_session.wait(150)

        self.inject_session.stop()
        self.inject_session.wait()

        self.record_session.stop()
        self.record_session.wait(30)

        self.session_post()

        self.run_expects()
