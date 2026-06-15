#!/usr/bin/env python3
import os
import subprocess
import time
import json
import csv
from pathlib import Path
from datetime import datetime
import argparse
import signal
import logging 
import xml.etree.ElementTree as ET

HTTPCLIENT_PROJECT_DIR  = "/home/sensetime/ws/hil/hil_pro/aisim_example"  # 用于 httpcmd_auto.py 工作目录
SCRIPT_PATH             = "/home/sensetime/ws/hil/hil_pro/aisim_example/scripts/run_client.sh"
NODES_SCRIPT_PATH       = "/home/sensetime/ws/hil/hil_pro/aisim_example/scripts/run_thor_nodes.sh"
SCENARIO_DIR            = Path("/home/sensetime/ws/hil/hil_pro/aisim_example/clients/data/scenarios/scenarios_dev/")

DATE_TAG = datetime.now().strftime("%m%d")
LOG_ROOT = Path(f"/home/sensetime/ws/logs/HILSim_{DATE_TAG}")
LOG_ROOT.mkdir(parents=True, exist_ok=True)

# DURATION_TIME = 70  # 每个场景运行秒数，包括约10秒的启动时间
SLEEP_BETWEEN_CASES = 2  # 每个场景之间等待秒数
KILL_TIMEOUT = 2 # 杀死进程允许的等待时间

# 初始化 logging
log_fmt = "%(asctime)s.%(msecs)03d [%(levelname)s] %(message)s"
logging.basicConfig(
    level=logging.INFO,
    format=log_fmt,
    datefmt="%Y-%m-%d %H:%M:%S"
)
logger = logging.getLogger(__name__)

class Scenario:
    """表示一个场景，包括 map/xosc/json/adas_state"""
    def __init__(self, map_name: str, xosc_path: str, json_path: str, adas_state: str, runtime = float):
        self.map_name = map_name
        self.xosc_path = xosc_path
        self.json_path = json_path
        self.adas_state = adas_state
        self.runtime = runtime

    def __str__(self):
        return (f"Scenario(map={self.map_name}, "
                f"xosc={self.xosc_path}, "
                f"json={self.json_path}, "
                f"adas_state='{self.adas_state}')")

class NodeManager:
    """负责启动和停止 run_nodes.sh"""
    def __init__(self, script_path: str, wait_time: int = 15):
        self.script_path = script_path
        self.wait_time = wait_time
        self.process = None

    def start(self):
        logger.info("    [EXEC][1] run_thor_nodes.sh ...")
        with open("/tmp/logs/run_thor_nodes.log", mode='w') as fp:
            self.process = subprocess.Popen(
                [self.script_path, "-m", "online_thor_hil_pilot"],
                stdout=fp,
                stderr=subprocess.STDOUT,
                preexec_fn=os.setsid
            )
        logger.info(f"    [WAIT][1] {self.wait_time}s for run_nodes.sh to initialize ...")
        time.sleep(self.wait_time)

    def stop(self):
        if self.process and self.process.poll() is None:
            self.process.terminate()
            try:
                self.process.wait(timeout=KILL_TIMEOUT)
                logger.info("    [STOP][5] run_nodes.sh terminated ...")
            except subprocess.TimeoutExpired:
                self.process.kill()
                logger.info("    [KILL][5] run_nodes.sh killed due to timeout")

# 进程清理管理
class ProcessCleaner:
    """检查并清理残留进程 rsclbag / thor 记录到 cleanup.log"""

    def __init__(self, logs_dir: Path):
        self.logs_dir = logs_dir
        self.cleanup_log_file = logs_dir / "cleanup.log"

    def _write_log(self, msg: str):
        timestamp = datetime.now().strftime('%Y-%m-%d %H:%M:%S')
        with open(self.cleanup_log_file, "a", encoding="utf-8") as clog:
            clog.write(f"[{timestamp}] {msg}\n")

    def _kill_process_by_name(self, name: str) -> int:
        """杀掉指定进程名，返回杀掉的数量"""
        try:
            # 获取进程 PID
            res = subprocess.run(f"pgrep -f {name}", shell=True, stdout=subprocess.PIPE, text=True)
            pids = [pid for pid in res.stdout.strip().splitlines() if pid.isdigit()]
            killed_count = 0
            for pid in pids:
                try:
                    os.kill(int(pid), signal.SIGKILL)
                    killed_count += 1
                    self._write_log(f"已杀掉 {name} 进程 PID: {pid}")
                except Exception as e:
                    self._write_log(f"杀 {name} 进程 PID {pid} 失败: {e}")
            if not pids:
                self._write_log(f"未发现 {name} 进程")
            return killed_count
        except Exception as e:
            self._write_log(f"检查 {name} 进程出错: {e}")
            return 0

    def run(self) -> bool:
        cleaned = False
        self._write_log("\n=== Cleanup process check start ===")
        time.sleep(5)  # 确保进程状态稳定

        # 杀 thor 进程
        if self._kill_process_by_name("thor") > 0:
            cleaned = True
        else:
            self._write_log("no thor process to kill")
        # 杀 rsclbag 进程
        if self._kill_process_by_name("rsclbag") > 0:
            cleaned = True
        else:
            self._write_log("no rsclbag process to kill")
        
        self._write_log("=== Cleanup process check end ===")
        logger.info(f"[CLEANUP] cleanup.log written to {self.cleanup_log_file}")
        return cleaned

class RecorderManager:
    def __init__(self, case_dir: Path, case_name: str):
        self.process = None
        self.case_dir = case_dir
        self.case_name = case_name
        self.bag_path = None

    def start(self):
        bag_name = "dmppcl"
        self.bag_path = self.case_dir / bag_name

        excluded_topics = [
            "/sensor/camera/center_camera_fov120/raw",
            "/sensor/camera/center_camera_fov30/raw",
            "/sensor/camera/front_camera_fov195/raw",
            "/sensor/camera/left_camera_fov195/raw",
            "/sensor/camera/left_front_camera/raw",
            "/sensor/camera/left_rear_camera/raw",
            "/sensor/camera/rear_camera/raw",
            "/sensor/camera/rear_camera_fov195/raw",
            "/sensor/camera/right_camera_fov195/raw",
            "/sensor/camera/right_front_camera/raw",
            "/sensor/camera/right_rear_camera/raw",
            "/sensor/camera/center_camera_fov60/raw",
            "/sensor/camera/center_camera_fov20/raw"
        ]
        excluded_params = []
        for p in excluded_topics:
            excluded_params.append("--excluded")
            excluded_params.append(p)

        logger.info(f"    [EXEC][3] rsclbag record -> {self.bag_path}")
        self.process = subprocess.Popen(
            ["rsclbag", "record", "-o", str(self.bag_path), "--compress", "zstd"] + excluded_params,
            stdout=subprocess.DEVNULL,
            stderr=subprocess.STDOUT,
            preexec_fn=os.setsid
        )

    def stop(self):
        if self.process and self.process.poll() is None:
            self.process.terminate()
            try:
                self.process.wait(timeout=5)
                logger.info("    [Stop][4] rsclbag recorder terminated")
            except subprocess.TimeoutExpired:
                self.process.kill()
                logger.info("    [KILL][4] rsclbag recorder killed due to timeout")

class ScenarioRunner:
    def __init__(self, project_dir: str, script_path: str, nodes_script: str, log_root: Path, max_retries: int = 3):
        self.project_dir = project_dir
        self.script_path = script_path
        self.nodes_script = nodes_script
        self.max_retries = max_retries
        self.log_root = log_root

    def start_client(self, log_file: Path, env: dict):
        """带重试启动 run_client.sh"""
        retries = 0
        while retries < self.max_retries:
            logger.info(f"    [EXEC][2] run_client.sh (attempting {retries + 1}/{self.max_retries}) ...")
            with open(log_file, "w") as lf:
                proc = subprocess.Popen(
                    [self.script_path],
                    stdout=lf,
                    stderr=subprocess.STDOUT,
                    env=env
                )
            # 等待几秒，检查是否异常退出
            time.sleep(1)
            if proc.poll() is None:  
                # logger.info("          run_client.sh is running...")
                return proc
            else:
                logger.info("⚠️ run_client.sh 启动失败，准备重试 ...")
                retries += 1
        raise RuntimeError("❌ run_client.sh 启动失败，超过最大重试次数")

    def run(self, scenario: Scenario):
        case_name = Path(scenario.json_path).stem
        case_dir = self.log_root / case_name
        logs_dir = case_dir / "logs"
        logs_dir.mkdir(parents=True, exist_ok=True)

        # # 0. 启动仿真进程 ./aisim
        # logger.info("    [EXEC][0] aisim server...")
        # aisim_dir = "/opt/aiMotive/aisim-5.8.0/bin"
        # aisim_cmd = [
        #     "./aisim-5.8.0",
        #     "--license_key=H2F6-2B2X-C6NJ-ZLAI", # GZ9P-NS54-GQEH-LNAI",
        #     "--number_of_workers=4",
        #     "--asset_dirs=/simu/aisim-asset-base-5.8.0/asset"
        # ]
        # # 启动进程
        # aisim_proc = subprocess.Popen(
        #     aisim_cmd,
        #     cwd=aisim_dir,
        #     stdout=subprocess.DEVNULL,
        #     stderr=subprocess.DEVNULL
        # )
        # # with open("/tmp/aisim.log", "w") as logf:
        # #     subprocess.Popen(
        # #         aisim_cmd,
        # #         cwd=aisim_dir,
        # #         stdout=logf,
        # #         stderr=logf
        # #     )
        #     # stdout=None, # subprocess.PIPE,
        #     # stderr=None, # subprocess.PIPE,      text=True
        # # time.sleep(1)

        # 1. 运行 run_thor_nodes.sh
        node_manager = NodeManager(self.nodes_script, 70)
        node_manager.start()

        # 2. 运行 httpcmd_auto.py
        http_log_file = logs_dir / "simlog.log" 
        workdir = os.path.join(self.project_dir, "clients/apps/hil_client_thor/veristand_client")
        with open(http_log_file, "w", encoding="utf-8") as logf:
            logf.write(f"[{datetime.now().strftime('%Y-%m-%d %H:%M:%S')}] start httpcmd_auto.py\n")  ### MODIFY
            http_proc = subprocess.Popen(
                ["python3", "-u", "httpcmd_auto.py", "--s", scenario.json_path, "--a", scenario.adas_state],
                cwd=workdir,
                stdout=logf,
                stderr=subprocess.STDOUT
            )

        # 如果是 LFP，kill NaviServer.py
        if "LFP" in case_name:
            logger.info("    [EXEC][LFP] NaviServer_stop.py ...")
            navi_path = os.path.join(self.project_dir, "clients/apps/hil_client_thor/naviAndriod/NaviServer_stop.py")

            navi_log_stop_file = logs_dir / "sim_navi_stop.log"
            with open(navi_log_stop_file, "w", encoding="utf-8") as navi_stop_logf:
                navi_stop_logf.write(f"[{datetime.now().strftime('%Y-%m-%d %H:%M:%S')}] start NaviServer_start.py\n")
                navi_stop_logf.flush()

                navi_stop_proc = subprocess.Popen(
                    ["python3", "-u", navi_path],
                    cwd=os.path.dirname(navi_path),
                    stdout=subprocess.DEVNULL,   # 不记录日志
                    stderr=subprocess.STDOUT
                )
            logger.info("          NaviServer_stop executed...")

        # 如果是 HNOP case，先启动 NaviServer.py
        # navi_start_proc = None
        if "HNO" in case_name or "CNO" in case_name :
            logger.info("    [EXEC][HNOP] NaviServer_start.py ...")
            navi_path = os.path.join(self.project_dir, "clients/apps/hil_client_thor/naviAndriod/NaviServer_start.py")
            
            navi_log_file = logs_dir / "sim_navi.log"
            with open(navi_log_file, "w", encoding="utf-8") as navi_logf:
                navi_logf.write(f"[{datetime.now().strftime('%Y-%m-%d %H:%M:%S')}] start NaviServer_start.py\n")
                navi_logf.flush()

                navi_start_proc = subprocess.Popen(
                    ["python3", "-u", navi_path, scenario.json_path],
                    cwd=os.path.dirname(navi_path),
                    stdout=navi_logf,
                    stderr=subprocess.STDOUT
                )
                
            logger.info("          NaviServer_start executed...")

        # 3. 运行 run_client.sh (带重试)
        env = os.environ.copy()
        env["MAP_NAME"] = scenario.map_name
        env["SCENARIO_XOSC_PATH"] = scenario.xosc_path
        env["SCENARIO_JSON_PATH"] = scenario.json_path

        aisim_log_file = logs_dir / "aisim.log"
        with open(aisim_log_file, "w", encoding="utf-8") as logf:  ### MODIFY
            logf.write(f"[{datetime.now().strftime('%Y-%m-%d %H:%M:%S')}] start run_client.sh\n")  ### MODIFY
        client_proc = self.start_client(aisim_log_file, env)

        # 4. 运行 rsclbag record xxx
        time.sleep(5)
        recorder = RecorderManager(case_dir, case_name)
        recorder.start()

        logger.info(f"  ->[RUN] about {scenario.runtime} seconds ... ...")
        time.sleep(scenario.runtime + 10)

        logger.info("  ->[FINISH] sim time limit reached...")

        # 先优雅停止 httpcmd_auto.py（会触发 disconnect/close_session）
        if http_proc.poll() is None:
            http_proc.terminate()     # 发 SIGTERM
            try:
                # http_proc.terminate()
                http_proc.wait(timeout=KILL_TIMEOUT)   # 等待它走 finally
                logger.info("    [STOP][1] httpcmd_auto.py terminated")
            except subprocess.TimeoutExpired:
                logger.info("    [KILL][1] httpcmd_auto.py killed due to timeout")
                http_proc.kill()

        # 停掉 client 进程
        if client_proc.poll() is None:
            client_proc.terminate()
            try:
                client_proc.wait(timeout=KILL_TIMEOUT)
                logger.info("    [STOP][2] client terminated")
            except subprocess.TimeoutExpired:
                logger.info("    [KILL][2] client killed due to timeout")
                client_proc.kill()

        # # 停掉 aisim 仿真进程
        # if aisim_proc.poll() is None:
        #     aisim_proc.terminate()
        #     try:
        #         aisim_proc.wait(timeout=KILL_TIMEOUT)
        #         logger.info("    [STOP][3] aisim terminated")
        #     except subprocess.TimeoutExpired:
        #         logger.info("    [KILL][3] aisim killed due to timeout")
        #         aisim_proc.kill()

        recorder.stop()
        node_manager.stop()

        # 如果是 HNOP case，停止导航
        if "HNO" in case_name or "CNO" in case_name:
            logger.info("    [ 2-HNOP ] Execute NaviServer_stop.py ...")
            navi_path = os.path.join(self.project_dir, "clients/apps/hil_client_thor/naviAndriod/NaviServer_stop.py")
            navistop_log_file = logs_dir / "sim_navi_stop.log"

            subprocess.run([
                "/home/sensetime/ws/tools/platform-tools/adb",
                "-s", "172.16.30.139:42647",
                "shell", "am", "force-stop",
                "com.pateonavi.naviapp"
            ])

            # with open(navistop_log_file, "w", encoding="utf-8") as navistop_logf:
            #     navistop_logf.write(f"[{datetime.now().strftime('%Y-%m-%d %H:%M:%S')}] start NaviServer_stop.py\n")
            #     navistop_logf.flush()
            #     try:
            #         navi_stop_proc = subprocess.Popen(
            #             ["python3", "-u", navi_path],
            #             cwd=os.path.dirname(navi_path),
            #             stdout=navistop_logf,
            #             stderr=subprocess.STDOUT
            #         )
            #         print(navi_path, os.path.dirname(navi_path))
            #     except Exception as e:
            #         logger.error(f"Error starting process: {e}")

            logger.info("          NaviServer_stop executed...")

        # 进程监控，确保进程全部杀死
        # cleaner = ProcessCleaner(logs_dir)
        # cleaned = cleaner.run()

        # 定义需要执行的 bash 命令
        command_clean = "ps -ef | grep -E 'rscl|run_thor_nodes.sh|httpcmd_auto|ai' | grep -v grep | awk '{print $2}' | xargs -r kill -9"
        # 执行命令并捕获输出
        result = subprocess.run(command_clean, shell=True, text=True, capture_output=True)
        # 输出结果
        if result.stdout:
            logger.info("Processes killed:", result.stdout)
        elif result.stderr:
            logger.info("Errors:", result.stderr)
        else:
            logger.info("Close ALL")

        # # COPY LOGS
        # subprocess.run(
        #     ["bash", os.path.join(self.project_dir, "scripts/save_thor_logs_board.sh"), logs_dir],
        #     check=True
        # )
        cmd = ["bash", os.path.join(self.project_dir, "scripts/save_thor_logs_board.sh"), logs_dir]
        max_retries_logcopy = 3
        for attempt in range(1, max_retries_logcopy + 1):
            try:
                subprocess.run(cmd, check=True)
                break  # 成功就直接退出循环
            except subprocess.CalledProcessError as e:
                if attempt == max_retries_logcopy:
                    # 最后一次失败，直接放弃（不再抛异常）
                    print(f"save_thor_logs_board failed after {max_retries_logcopy} attempts: {e}")
                else:
                    time.sleep(1)  # 等 1 秒再试
                    
        cleaned = False
        return cleaned

class BatchRunner:
    """批量运行多个场景"""
    def __init__(self, scenario_dir: Path, script_path: str, nodes_script: str, project_dir: str, log_root: Path, sleep_time: int = 5):
        self.scenario_dir = scenario_dir
        self.runner = ScenarioRunner(project_dir, script_path, nodes_script, log_root)
        self.scenarios = []
        self.sleep_time = sleep_time
        self.failed_cases = []
        self.results = []

    def find_scenarios(self):
        scenarios = []
        for json_file in self.scenario_dir.rglob("scene_*.json"):
            try:
                with open(json_file, "r", encoding="utf-8") as f:
                    data = json.load(f)

                # 从 map_config.map_file 提取地图名
                map_file = data.get("map_config", {}).get("map_file")
                if not map_file:
                    print(f"{json_file} 里没有 map_config.map_file 字段，跳过")
                    continue

                map_name = Path(map_file).stem  # 取文件名去掉扩展名，例如 changqingToll.xodr -> changqingToll

                # 从 entities 里读取 adas_state
                entities = data.get("entities", [])
                adas_state = ""
                if entities:
                    # 先尝试找到 ego
                    ego_entity = next((e for e in entities if e.get("name") == "ego"), None)
                    if ego_entity:
                        adas_state = ego_entity.get("init_state", "")
                    else:
                        # 如果没有 ego，就取第一个实体的 init_state
                        adas_state = entities[0].get("init_state", "")
                if not adas_state:
                    print(f"{json_file} 里没有有效的 adas_state 默认空字符串")

            except Exception as e:
                print(f"⚠️ 读取 {json_file} 出错: {e}")
                continue

            xosc_candidates = list(json_file.parent.glob("*.xosc"))
            if not xosc_candidates:
                print(f"⚠️ 没找到 {json_file} 的 .xosc 文件，跳过")
                continue

            xosc_file = str(xosc_candidates[0])

            try:
                # tree = ET.parse(xosc_file)
                # root = tree.getroot()
                # elem = root.find(".//SimulationTimeCondition")
                # # elem = root.find(".//osc:SimulationTimeCondition", namespaces={"osc": "http://www.asam.net/xmlschemas/OpenSCENARIO_1_0"})
                # if elem is None:
                #     print("none1")
                #     raise RuntimeError("SimulationTimeCondition not found")
                # sim_time = float(elem.attrib["value"])
                sim_time = data.get("scenario_info", {}).get("default_running_time")
            except Exception as e:
                print(f"⚠️ 获取 运行时间 出错: {e}, 使用默认值 30")
                sim_time = 30
                continue
            scenarios.append(Scenario(map_name, xosc_file, str(json_file), adas_state, sim_time))
        
        self.scenarios = sorted(scenarios, key=lambda s: s.json_path) 

    def load_existing_results(self):
        """ 读取已有CSV 返回已完成的case名集合"""
        csv_file = self.runner.log_root / "HILSim_list.csv"
        completed_cases = set()
        if csv_file.exists():
            import csv
            with open(csv_file, newline="", encoding="utf-8") as f:
                reader = csv.DictReader(f)
                for row in reader:
                    # 状态为 FINISH 的认为完成过
                    if row.get("Status", "") == "FINISH":
                        completed_cases.add(row.get("CaseName", ""))
        return completed_cases

    def save_results_to_csv(self, incremental=False):
        """保存结果到 CSV 文件，可在中断时调用"""
        csv_file = self.runner.log_root / "HILSim_list.csv"
        existing_results = {}

        # 增量模式下读取已有内容
        if incremental and csv_file.exists():
            with open(csv_file, newline="", encoding="utf-8") as f:
                reader = csv.reader(f)
                headers = next(reader, None)
                for row in reader:
                    if len(row) >= 4:
                        existing_results[row[0]] = row

        # 添加/更新本次结果
        for result in self.results:
            case_name = result[0]
            existing_results[case_name] = result

        # 写入 CSV 文件
        with open(csv_file, "w", newline="", encoding="utf-8") as f:
            writer = csv.writer(f)
            writer.writerow(["CaseName", "Status", "SizeMB", "BagType", "CleanupTrig"])
            for row in sorted(existing_results.values(), key=lambda x: x[0]):
                writer.writerow(row)

        print("✅ 已保存当前运行结果至 CSV 文件")

        if self.failed_cases:
            print(f"⚠️ 部分场景失败：{len(self.failed_cases)} 个")
            
    def run_all(self, incremental=False):
        self.find_scenarios()
        total_cases = len(self.scenarios)
        print(f"=> {total_cases} test cases got for this trial...\n--------------------")

        completed_cases = set()
        if incremental:
            completed_cases = self.load_existing_results()
            print(f" 增量执行模式，已有 {len(completed_cases)} 个成功案例跳过")

        for idx, sc in enumerate(self.scenarios, start=1):
            case_name = Path(sc.json_path).stem

            # 如果是增量模式且该case已执行过，则跳过
            if incremental and case_name in completed_cases:
                print(f"Skipping case ({idx}/{total_cases}): |* {case_name} *| (already completed)")
                continue

            print(f" Sleeping {self.sleep_time}s... ..\n")
            time.sleep(self.sleep_time)
            size_mb = 0.0
            bag_type = "none"
            retries = 1   ### ADD: 重试计数器
            success = False

            while retries <= 3 and not success:
                try:
                    logger.info(f">>> Testing case ({idx}/{total_cases}): |* {case_name} *|   (attempting {retries}/3) | runtime {sc.runtime}s")
                    # self.runner.run(sc)
                    cleaned = self.runner.run(sc)

                    # 检查 dmppcl 文件大小
                    case_dir = self.runner.log_root / case_name
                    bag_file = case_dir / "dmppcl.000.rsclbag"
                    bag_active_file = case_dir / "dmppcl.000.rsclbag.active"
                    if bag_active_file.exists():
                        size_mb = round(bag_active_file.stat().st_size / (1024*1024), 2)
                        bag_type = "active"
                    elif bag_file.exists():
                        size_mb = round(bag_file.stat().st_size / (1024*1024), 2)
                        bag_type = "good"
                    
                    ### 判定生成数据包是否满足要求
                    if size_mb < (sc.runtime) * 5:
                        print(f"⚠️ {case_name} 文件过小 ({size_mb} MB )，准备重试 ...")
                        retries += 1
                        continue
                    else:
                        self.results.append([case_name, "FINISH", size_mb, bag_type, "YES" if cleaned else "NO"])
                        success = True

                except Exception as e:
                    print(f"❌ {case_name} 运行失败: {e}")
                    retries += 1
                    if retries > 3:
                        self.failed_cases.append(case_name)
                        self.results.append([case_name, "ERROR", size_mb, bag_type, "NO"])
                        break

            logger.info(f"    [DONE] CASE: {case_name}, with rsclbag size: {size_mb} MB")
            print(f"============================================")

        self.save_results_to_csv(incremental=incremental)

def main():    
    parser = argparse.ArgumentParser(description="HILSim SENSEAUTO-HIL auto test")
    parser.add_argument(
        "-a", "--all", action="store_true",
        help="Run all test cases (default is incremental mode)"
    )
    args = parser.parse_args()

    mode = "全量模式" if args.all else "增量模式"
    print(f"SENSEAUTO-HIL auto test begins... ({mode})")

    batch_runner = BatchRunner(
        SCENARIO_DIR, SCRIPT_PATH, NODES_SCRIPT_PATH,
        HTTPCLIENT_PROJECT_DIR, LOG_ROOT, SLEEP_BETWEEN_CASES
    )
    
    try:
        batch_runner.run_all(incremental=not args.all) # args.all 为 True 则全量，incremental 为 False
    except KeyboardInterrupt:
        print("\n Ctrl+C 中断，准备保存当前测试结果...")
    finally:
        batch_runner.save_results_to_csv(incremental=not args.all)

if __name__ == "__main__":
    main()

