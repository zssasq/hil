import sys
import os
import subprocess
import threading
from typing import List, Dict
import time
import signal
import traceback

from PyQt5.QtWidgets import (
    QApplication,
    QWidget,
    QVBoxLayout,
    QPushButton,
    QListWidget,
    QTextEdit,
    QLineEdit,
    QFileDialog,
    QTabWidget,
    QLabel,
    QSplitter,
    QHBoxLayout,
    QSpacerItem,
    QSizePolicy,
    QCheckBox,
    QMessageBox,
    QMainWindow,
)
from PyQt5.QtCore import (
    QThread,
    QRunnable,
    pyqtSignal,
    Qt,
    QObject,
    QMutex,
    QWaitCondition,
    QMutexLocker,
    pyqtProperty,
    QPropertyAnimation,
    QSequentialAnimationGroup,
    QEasingCurve,
)
from PyQt5.QtGui import QPainter, QColor, QBrush, QTextCursor, QTextCharFormat

from sim_control.launcher.base import (
    TestCase,
    TestCaseRunner,
    Status,
    BaseComponent,
    CommonComponent,
)
from sim_control.launcher import process
from sim_control.launcher import utils

from sim_control.main_cli import start_scenario_runner_process

STYLE_SHEET = """
XOSCApp {
    /*background: green;*/
}

ProcessWidget {
    border: 2px solid gray;
    border-radius: 8px;
    padding: 0;
}
TestcaseWidget {
    border: 2px solid gray; 
    border-radius: 8px;
}

ControlWidget QPushButton {
    width: 120px;
    height: 30px;
}
   
QSplitter::handle {
    background: #cccccc;
}
"""


def handle_exception(exc_type, exc_value, exc_traceback):
    if issubclass(exc_type, KeyboardInterrupt):
        sys.exit(0)
    if exc_type is not None:
        tb_str = "".join(traceback.format_exception(exc_type, exc_value, exc_traceback))
        print(tb_str)
        QMessageBox.critical(None, "Unhandled Exception", tb_str)


class StatusCircle(QWidget):
    StatusColor: Dict[Status, QColor] = {
        Status.ready: QColor("gray"),
        Status.pending: QColor("orange"),
        Status.starting: QColor("blue"),
        Status.running: QColor("green"),
        Status.terminating: QColor("purple"),
        Status.terminated: QColor("red"),
        Status.success: QColor("lightgreen"),
        Status.failed: QColor("darkred"),
    }

    def get_color_by_status(self, status):
        return StatusCircle.StatusColor.get(status, QColor("black"))

    def __init__(self, status=Status.ready, parent=None):
        super().__init__(parent)
        self._current_size: int = 50
        self._status: Status = status
        self.__initUI()
        self.setFixedSize(60, 60)

        self.animation_group: QPropertyAnimation = None
        self.update_status(self._status)

    def __initUI(self):
        self.setAutoFillBackground(True)

    # Define the rotation_angle property to be animated
    @pyqtProperty(int)
    def current_size(self) -> int:
        return self._current_size

    @current_size.setter
    def current_size(self, value: int):
        self._current_size = value
        self.update()

    def update_status(self, status: Status):
        self._status = status
        if self._status in (Status.pending, Status.starting, Status.running, Status.terminating):
            self.__start_animation()
        else:
            self.__stop_animation()
        self.update()

    def __start_animation(self):
        if self.animation_group is None:
            grow_animation = QPropertyAnimation(self, b"current_size", self)
            grow_animation.setDuration(1000)
            grow_animation.setStartValue(50)
            grow_animation.setEndValue(55)
            grow_animation.setEasingCurve(QEasingCurve.InOutQuad)  # 弹性效果

            shrink_animation = QPropertyAnimation(self, b"current_size", self)
            shrink_animation.setDuration(1000)
            shrink_animation.setStartValue(55)
            shrink_animation.setEndValue(50)
            shrink_animation.setEasingCurve(QEasingCurve.InOutQuad)  # 弹性效果

            self.animation_group = QSequentialAnimationGroup()
            self.animation_group.addAnimation(grow_animation)
            self.animation_group.addAnimation(shrink_animation)
            self.animation_group.setLoopCount(-1)  # 无限循环
        self.animation_group.start()

    def __stop_animation(self):
        if self.animation_group is not None:
            self.animation_group.stop()
        self._current_size = 50

    def paintEvent(self, event):
        painter = QPainter(self)
        painter.setRenderHint(QPainter.Antialiasing)
        color = self.get_color_by_status(self._status)
        painter.setBrush(QColor(color))
        painter.setPen(Qt.NoPen)

        diameter = self._current_size
        radius = diameter // 2
        painter.drawEllipse(
            self.width() // 2 - radius, self.height() // 2 - radius, diameter, diameter
        )


class ControlWidget(QWidget):
    on_start = pyqtSignal(str)
    on_stop = pyqtSignal(str)

    def __init__(self, name: str, parent: QWidget = None) -> None:
        super().__init__(parent)
        self._name = name

        layout = QVBoxLayout()
        layout.setContentsMargins(0, 0, 0, 0)
        layout.setSpacing(5)
        self.btn_start = QPushButton(f"Start {name}")
        self.btn_stop = QPushButton(f"Stop {name}")

        layout.addWidget(self.btn_start)
        layout.addWidget(self.btn_stop)

        self.setLayout(layout)

        # 绑定点击事件
        self.btn_start.clicked.connect(self._on_start)
        self.btn_stop.clicked.connect(self._on_stop)

        self.setAttribute(Qt.WA_StyledBackground, True)

    def _on_start(self):
        self.on_start.emit(self._name)

    def _on_stop(self):
        self.on_stop.emit(self._name)


class ProcessWidget(QWidget):
    on_start = pyqtSignal(str)
    on_stop = pyqtSignal(str)

    def __init__(self, name, status: Status = Status.ready):
        super().__init__()
        self.process_name = name
        self._status = status

        layout = QHBoxLayout()

        self._control_widget = control_widget = ControlWidget(name)
        control_widget.on_start.connect(self._on_start)
        control_widget.on_stop.connect(self._on_stop)

        layout.addWidget(control_widget)

        spacer = QSpacerItem(40, 20, QSizePolicy.Expanding, QSizePolicy.Minimum)
        layout.addItem(spacer)
        self.circle = StatusCircle(status=status)

        layout.addWidget(self.circle)
        self.setLayout(layout)

        self.setAttribute(Qt.WA_StyledBackground, True)
        self.setStatus(status)

    @property
    def status(self) -> Status:
        return self._status

    def _on_start(self):
        self.on_start.emit(self.process_name)

    def _on_stop(self):
        self.on_stop.emit(self.process_name)

    def setStatus(self, status: Status):
        self._status = status
        self.circle.update_status(status)

        if status == Status.terminating:
            self._control_widget.btn_start.setEnabled(False)
            self._control_widget.btn_stop.setEnabled(False)
        elif status in (Status.pending, Status.starting, Status.running):
            self._control_widget.btn_start.setEnabled(False)
            self._control_widget.btn_stop.setEnabled(True)
        else:
            self._control_widget.btn_start.setEnabled(True)
            self._control_widget.btn_stop.setEnabled(False)


class TestcaseWidget(QWidget):
    on_start = pyqtSignal(str)
    on_stop = pyqtSignal(str)

    def __init__(self, name, status: Status = Status.ready):
        super().__init__()
        self.process_name = name
        self._status = status

        self._testcase: str = None
        self._is_record: bool = False

        layout = QVBoxLayout()

        ctl_layout = QHBoxLayout()
        self._control_widget = control_widget = ControlWidget(name)
        control_widget.on_start.connect(self._on_start)
        control_widget.on_stop.connect(self._on_stop)
        ctl_layout.addWidget(control_widget)

        spacer = QSpacerItem(40, 20, QSizePolicy.Expanding, QSizePolicy.Minimum)
        ctl_layout.addItem(spacer)

        self.ui_record_checkbox = QCheckBox("record rsclbag")
        ctl_layout.addWidget(self.ui_record_checkbox)

        layout.addLayout(ctl_layout)

        self._label_status = QLabel("No testcase")
        layout.addWidget(self._label_status)

        self.setLayout(layout)

        self.setAttribute(Qt.WA_StyledBackground, True)
        self.setStatus(status)

    @property
    def record(self) -> bool:
        return self.ui_record_checkbox.isChecked()

    def setRecord(self, checked: bool) -> None:
        self.ui_record_checkbox.setChecked(checked)

    @property
    def testcase(self) -> str:
        return self._testcase

    def setTestcase(self, testcase: str) -> None:
        self._testcase = testcase
        self._label_status.setText(testcase)
        self.setStatus(self._status)

    def setStatus(self, status: Status):
        self._status = status
        if status == Status.terminating:
            self._control_widget.btn_start.setEnabled(False)
            self._control_widget.btn_stop.setEnabled(False)
        elif status in (Status.pending, Status.starting, Status.running):
            self._control_widget.btn_start.setEnabled(False)
            self._control_widget.btn_stop.setEnabled(True)
        else:
            # 只有当 testcase 选中才能开始
            self._control_widget.btn_start.setEnabled(bool(self._testcase))
            self._control_widget.btn_stop.setEnabled(False)

    def _on_start(self):
        self.on_start.emit(self.process_name)

    def _on_stop(self):
        self.on_stop.emit(self.process_name)


class WorkSignals(QObject):
    output_updated = pyqtSignal(str)
    status_changed = pyqtSignal(Status)


class Worker(QThread):
    output_updated = pyqtSignal(str)
    status_changed = pyqtSignal(Status)
    finished = pyqtSignal(str)

    def __init__(
        self,
        name: str,
        command: List[str],
        state_view: ProcessWidget = None,
        output_view: QTextEdit = None,
        container_name: str = None,
        term_command: List[str] = None,
        term_signal: signal.Signals = None,
        **kw_args,
    ):
        super().__init__()
        self._name = name
        self._command = command
        self._proc = None
        self._kw_args = kw_args

        self._status = Status.ready
        self._state_view = state_view
        self._container_name = container_name

        self._term_command = term_command
        self._term_signal = term_signal

        if state_view:
            self.status_changed.connect(lambda status: state_view.setStatus(status))

        if output_view:
            self.output_updated.connect(lambda line: output_view.append(utils.strip_ansi(line)))

    def update_status(self) -> None:
        if self._proc is None:
            return

        status = self._proc.poll()
        if status is None:
            self.status_changed.emit(Status.running)
        else:
            stat = Status.success if status == 0 else Status.failed
            self.status_changed.emit(stat)
            self.output_updated.emit(f"process exit with {status}")

    def run(self):
        """执行外部进程并发出输出信号"""
        print("start thread: ", " ".join(self._command))
        self.run_before()
        self.execv_process()
        self.execv_after()
        self.read_output()

        print("thread finished", self._name)

        if self._proc:
            self._proc.wait()
        self.run_after()

    def run_before(self) -> None:
        self.status_changed.emit(Status.starting)

    def run_after(self) -> None:
        self.finished.emit(self._name)
        self.status_changed.emit(Status.terminated)

    def execv_after(self) -> None:
        pass

    def execv_process(self):
        if self._container_name:
            command = ["docker", "exec", self._container_name] + self._command
        else:
            command = self._command

        self._proc = subprocess.Popen(
            command,
            stdout=subprocess.PIPE,
            stderr=subprocess.STDOUT,
            text=True,
            preexec_fn=os.setsid,
            universal_newlines=True,
            bufsize=1,
            **self._kw_args,
        )

    def read_output(self) -> None:
        try:
            for line in iter(self._proc.stdout.readline, ""):
                if line:
                    self.output_updated.emit(line)
                else:
                    break
        except:
            traceback.print_exc()

    def terminate(self):
        self.terminate_before()
        term_command = self._term_command or self._command
        if self._container_name:
            print("start terminate container process", self._name)
            process.try_stop_container_process(
                self._container_name, term_command, self._term_signal
            )

        if self._proc:
            process.try_stop_Popen(self._proc, self._term_signal)

        if term_command:
            process.try_stop_process(term_command, self._term_signal)

        if self.isRunning():
            print("start terminate thread ", self._name)
            self.quit()
            self.wait()

        print("finish terminate ", self._name)
        self.terminate_after()

    def terminate_before(self):
        self.status_changed.emit(Status.terminating)

    def terminate_after(self):
        self.status_changed.emit(Status.terminated)


class CarlaWorker(Worker):
    def __init__(self, name, state_view=None, output_view=None):
        command = ["bash", "/opt/carla-simulator/CarlaUE4.sh", "-quality-level=Low"]
        super().__init__(name, command, state_view, output_view, None, None)
        self._check_command = "/opt/carla-simulator/CarlaUE4.sh"

    def update_status(self):
        pid = process.get_process_id(self._check_command)
        print("carla pid: ", pid)
        status = Status.running if pid else Status.failed
        self.status_changed.emit(status)


class RsclNodeWorker(Worker):
    def __init__(self, name: str, state_view: ProcessWidget = None, output_view: QTextEdit = None):
        command = [
            "setsid",
            "bash",
            "/home/sensetime/ws/hil/hil_lite/resources/hil_online.sh",
        ]

        super().__init__(
            name,
            command,
            state_view,
            output_view,
            process.CONTAINER_NAME,
            term_signal=signal.SIGINT,
        )

    def update_status(self) -> None:
        proc = subprocess.run(
            ["docker", "exec", self._container_name, "daemon_cli", "status"],
            stdout=subprocess.PIPE,
            stderr=subprocess.STDOUT,
        )
        output = proc.stdout.decode()
        print("daemon_cli :", proc.returncode)
        self.output_updated.emit(output)

        status = Status.running if output.find("False") == -1 else Status.failed
        self.status_changed.emit(status)

    def run(self) -> None:
        self.run_before()
        self.execv_process()
        self.read_output()

    def terminate(self):
        super().terminate()
        subprocess.check_output(["docker", "exec", self._container_name, "daemon_cli", "stop"])
        self.status_changed.emit(Status.terminated)
        self.finished.emit(self._name)


class WorkerMonitor(QObject):
    def __init__(self) -> None:
        super().__init__()
        self._running = False
        self._thread: threading.Thread = None
        self._workers: Dict[str, Worker] = {}

        self._lock = threading.RLock()

    def add_worker(self, name: str, worker: Worker) -> None:
        if worker is not None:
            worker.finished.connect(self._remove_worker)
            with self._lock:
                self._workers[name] = worker

    @utils.log_function_call
    def _remove_worker(self, name: str):
        with self._lock:
            if name in self._workers:
                del self._workers[name]

    def get_work_by_name(self, name: str) -> Worker:
        with self._lock:
            return self._workers.get(name)

    def start(self):
        if not self._running:
            self._thread = threading.Thread(target=self._thread_work)
            self._thread.start()

    def termintor(self):
        self._running = False

        with self._lock:
            workers = self._workers.copy()

        for _, worker in workers.items():
            worker.terminate()

        print("work stoped, stoping monitor")
        if self._thread and self._thread.is_alive():
            self._thread.join()

        self._thread = None

    def _thread_work(self):
        self._running = True

        while self._running:
            with self._lock:
                works = self._workers.copy()
            for _, worker in works.items():
                worker.update_status()
            time.sleep(5)


class ScenarioRunnerWork(Worker):
    def __init__(self, runner: "GuiTestCaseRunner", xosc: str, output_view: QTextEdit = None):
        project_root = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
        super().__init__("scenario_runner", None, None, output_view, cwd=project_root)
        self._xosc = xosc
        self._runner: GuiTestCaseRunner = runner

    def run(self):
        print("run scenario_runner")
        self.run_before()
        self._proc = start_scenario_runner_process(self._xosc, **self._kw_args)
        self.execv_after()
        for line in iter(self._proc.stdout.readline, ""):
            if line:
                self.output_updated.emit(line)
                if line.startswith("ScenarioManager: Running scenario"):
                    self._runner.update_status_and_wake(Status.starting)
            else:
                break

        self.run_after()


class WaitWork(Worker):
    def __init__(
        self,
        runner: "GuiTestCaseRunner",
        name: str,
        command: List[str],
        container_name: str = None,
        output_view: QTextEdit = None,
        term_command: List[str] = None,
        term_signal: signal.Signals = None,
        **kw_args,
    ):
        super().__init__(
            name, command, None, output_view, container_name, term_command, term_signal, **kw_args
        )

        self._runner: GuiTestCaseRunner = runner

    def run(self):
        self.run_before()
        while True:
            with QMutexLocker(self._runner._lock):
                self._runner._wc.wait(self._runner._lock)
                status = self._runner._status

            if status in (Status.starting, Status.running, Status.terminating, Status.terminated):
                break

        if status == Status.starting:
            self._run_process()
        self.run_after()

    def _run_process(self):
        self.run_before()
        print("testcase: start process", self._name)
        self.execv_process()
        self.execv_after()
        self.read_output()


class SimControlWorker(WaitWork):
    def __init__(self, runner: "GuiTestCaseRunner", xosc: str, output_view: QTextEdit = None):
        project_root = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
        sim_control_app = os.path.join(project_root, "sim_control/", "AEBTest_PNC.py")
        command = ["poetry", "run", "python", sim_control_app, "--xosc", xosc]

        super().__init__(runner, "sim_control", command, None, output_view, cwd=project_root)

    def execv_after(self):
        self._runner.update_status(Status.running)


class BagRecordWorker(WaitWork):
    def __init__(self, runner: "GuiTestCaseRunner", bagname: str, output_view: QTextEdit = None):
        command = ["rsclbag", "record", bagname]
        term_command = "rsclbag"
        super().__init__(
            runner,
            "bag_record",
            command,
            process.CONTAINER_NAME,
            output_view,
            term_command=term_command,
            term_signal=signal.SIGINT,
        )
        self._bag_name = bagname

    def run_before(self) -> None:
        super().run_before()
        bag_dir = os.path.dirname(self._bag_name)
        subprocess.run(
            ["docker", "exec", self._container_name, "bash", "-c", f"mkdir -p {bag_dir}"]
        )


class GuiTestCaseRunner(TestCaseRunner):
    def __init__(self, ui_widget: QTabWidget, signals: WorkSignals = None) -> None:
        self._lock = QMutex()
        self._wc = QWaitCondition()
        self._status = Status.ready
        self._works: List[Worker] = []
        self._work_signal = signals

        self._init_ui(ui_widget)

    def update_status(self, status: Status):
        with QMutexLocker(self._lock):
            self._status = status
            self._work_signal.status_changed.emit(status)

    def update_status_and_wake(self, status: Status):
        with QMutexLocker(self._lock):
            self._status = status
            self._work_signal.status_changed.emit(status)
            self._wc.wakeAll()

    def _init_ui(self, ui_widget: QTabWidget):
        self._ui_text_scenario_runner = QTextEdit()
        self._ui_text_scenario_runner.setReadOnly(True)
        ui_widget.addTab(self._ui_text_scenario_runner, "ScenarioRunner")

        self._ui_text_sim_control = QTextEdit()
        self._ui_text_sim_control.setReadOnly(True)
        ui_widget.addTab(self._ui_text_sim_control, "SimControl")

        self._ui_text_rsclbag_record = QTextEdit()
        self._ui_text_rsclbag_record.setReadOnly(True)
        ui_widget.addTab(self._ui_text_rsclbag_record, "RsclRecord")

    def start(self, testcase: TestCase) -> None:
        self._ui_text_rsclbag_record.clear()
        self._ui_text_scenario_runner.clear()
        self._ui_text_sim_control.clear()

        xosc = testcase.name
        self.update_status(Status.pending)
        self._works.append(ScenarioRunnerWork(self, xosc, self._ui_text_scenario_runner))
        self._works.append(SimControlWorker(self, xosc, self._ui_text_sim_control))

        if testcase.is_record:
            bagname = utils.get_bag_path(xosc)
            self._works.append(BagRecordWorker(self, bagname, self._ui_text_rsclbag_record))

        for work in self._works:
            work.start()

    def stop(self) -> None:
        print("terminate testcase runner")
        self.update_status_and_wake(Status.terminating)

        for work in self._works:
            work.terminate()

        self._works.clear()
        self.update_status(Status.terminated)


class XOSCApp(QWidget):
    def __init__(self):
        super().__init__()
        self.init_ui()
        self.current_process_thread = None
        self.root_directory = ""
        self._work_monitor = WorkerMonitor()
        self._work_monitor.start()

        work_signals = WorkSignals()
        self._testcase_runner = GuiTestCaseRunner(self.tab_widget, work_signals)
        work_signals.status_changed.connect(lambda st: self._ui_testcase.setStatus(st))

    def init_ui(self):
        # 整体布局
        layout = QVBoxLayout()
        layout.setContentsMargins(0, 0, 0, 0)

        # 顶部左右分割部分
        top_splitter = QSplitter(Qt.Horizontal)
        top_splitter.setHandleWidth(10)

        # 左侧的文件选择
        left_layout = QVBoxLayout()

        ui_dir_layout = QHBoxLayout()
        self.ui_label_root_directory = QLineEdit()
        self.ui_label_root_directory.setPlaceholderText("Please select testcase root directory")
        self.ui_label_root_directory.setReadOnly(True)
        self.ui_label_root_directory.setSizePolicy(QSizePolicy.Expanding, QSizePolicy.Fixed)
        ui_dir_layout.addWidget(self.ui_label_root_directory)

        self.button_select_directory = QPushButton("选择场景")
        self.button_select_directory.setObjectName("button_select_directory")
        self.button_select_directory.clicked.connect(self.select_directory)
        ui_dir_layout.addWidget(self.button_select_directory)

        left_layout.addLayout(ui_dir_layout)

        self.list_widget_files = QListWidget()
        self.list_widget_files.itemSelectionChanged.connect(self.on_testcase_select_changed)
        left_layout.addWidget(self.list_widget_files)

        left_widget = QWidget()
        left_widget.setLayout(left_layout)
        top_splitter.addWidget(left_widget)

        # 右侧的控制按钮和状态显示
        right_layout = QVBoxLayout()

        proc_status_layout = QVBoxLayout()
        self.ui_proc_carla = ProcessWidget("Simulator")
        self.ui_proc_carla.on_start.connect(self.on_start_simulator)
        self.ui_proc_carla.on_stop.connect(self.on_stop_simulator)

        self.ui_proc_rscl = ProcessWidget("ADS")
        self.ui_proc_rscl.on_start.connect(self.on_start_ads)
        self.ui_proc_rscl.on_stop.connect(self.on_stop_ads)

        proc_status_layout.addWidget(self.ui_proc_carla)
        proc_status_layout.addWidget(self.ui_proc_rscl)
        right_layout.addLayout(proc_status_layout)

        self._ui_testcase = TestcaseWidget("Test")
        self._ui_testcase.on_start.connect(self.on_start_testcase)
        self._ui_testcase.on_stop.connect(self.on_stop_testcase)
        right_layout.addWidget(self._ui_testcase)

        spacer = QSpacerItem(40, 20, QSizePolicy.Minimum, QSizePolicy.Expanding)
        right_layout.addItem(spacer)

        right_widget = QWidget()
        right_widget.setLayout(right_layout)
        top_splitter.addWidget(right_widget)

        top_splitter.setStretchFactor(0, 3)
        top_splitter.setStretchFactor(1, 2)

        # 主 Splitter 用于分割顶部（左右布局）和底部 TabWidget
        main_splitter = QSplitter(Qt.Vertical)
        main_splitter.setHandleWidth(10)
        main_splitter.addWidget(top_splitter)

        # 底部 Tab Panel for output
        self.tab_widget = QTabWidget()
        self.text_output_carla = QTextEdit()
        self.text_output_carla.setReadOnly(True)
        self.tab_widget.addTab(self.text_output_carla, "Carla")

        self.text_output_rscl = QTextEdit()
        self.text_output_rscl.setReadOnly(True)
        self.tab_widget.addTab(self.text_output_rscl, "ADS")

        # 添加输出部分
        main_splitter.addWidget(self.tab_widget)

        # 设置比例
        main_splitter.setStretchFactor(0, 3)  # 上部分占较大比例
        main_splitter.setStretchFactor(1, 1)  # 底部输出部分较小

        # 将主 splitter 添加到整体布局中
        layout.addWidget(main_splitter)
        self.setLayout(layout)
        self.setWindowTitle("XOSC File Runner")
        self.setGeometry(300, 100, 800, 600)

    def select_directory(self):
        """选择根目录并列出 .xosc 文件"""
        self.root_directory = QFileDialog.getExistingDirectory(self, "Select Directory")
        if self.root_directory:
            self.update_file_list()
            self.ui_label_root_directory.setText(self.root_directory)

    def update_file_list(self):
        """更新 ListView 中的文件列表"""
        self.list_widget_files.clear()
        files = sorted(os.listdir(self.root_directory))
        for file in files:
            if file.endswith(".xosc"):
                self.list_widget_files.addItem(file)

    def on_testcase_select_changed(self):
        selected_item = self.list_widget_files.currentItem()
        testcase = selected_item.text() if selected_item else None
        self._ui_testcase.setTestcase(testcase)

    def on_start_simulator(self):
        proc_key = "carla"
        if self._work_monitor.get_work_by_name(proc_key) is None:
            self.text_output_carla.clear()
            work = CarlaWorker(proc_key, self.ui_proc_carla, self.text_output_carla)
            work.start()
            self._work_monitor.add_worker(proc_key, work)

    def on_stop_simulator(self):
        proc_key = "carla"
        if self._work_monitor.get_work_by_name(proc_key) is not None:
            self._work_monitor.get_work_by_name(proc_key).terminate()

    def on_start_ads(self):
        proc_key = "rscl_nodes"
        if self._work_monitor.get_work_by_name(proc_key) is None:
            self.text_output_rscl.clear()
            work = RsclNodeWorker(proc_key, self.ui_proc_rscl, self.text_output_rscl)
            work.start()
            self._work_monitor.add_worker(proc_key, work)

    def on_stop_ads(self):
        proc_key = "rscl_nodes"
        if self._work_monitor.get_work_by_name(proc_key) is not None:
            self._work_monitor.get_work_by_name(proc_key).terminate()

    def on_start_testcase(self):
        """启动子进程并显示输出"""
        testcase_file = self._ui_testcase.testcase
        if not testcase_file:
            print("No testcase")
            return

        testcase_path = os.path.join(self.root_directory, testcase_file)
        is_record = self._ui_testcase.record

        testcase = TestCase(name=testcase_path, is_record=is_record)
        self._testcase_runner.start(testcase)

    def on_stop_testcase(self):
        self._testcase_runner.stop()

    def update_output(self, output):
        """更新子进程的输出到 TextEdit 中"""
        self.text_output_carla.append(output)

    def closeEvent(self, event):
        print("closed")
        self._work_monitor.termintor()
        event.accept()


if __name__ == "__main__":
    sys.excepthook = handle_exception
    utils.reset_env()
    app = QApplication(sys.argv)
    app.setStyleSheet(STYLE_SHEET)
    window = XOSCApp()
    window.show()
    sys.exit(app.exec_())
