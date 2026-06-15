import os
import traceback
import subprocess
import signal
import sys

import argparse


def start_bag_record_process(bag_name: str) -> subprocess.Popen:
    """启动Docker容器的 rsclbag record"""
    try:
        container_name = "j6e_x86"
        bag_dir = os.path.dirname(bag_name)
        command = f"mkdir -p {bag_dir} && rsclbag record {bag_name}"
        process = subprocess.Popen(
            ["docker", "exec", container_name, "bash", "-c", command],
            stdout=subprocess.PIPE,
            stderr=subprocess.STDOUT,
        )
        print(f"Started bag record process with PID: {process.pid}")
        return process
    except Exception as e:
        print(f"Failed to start bag record process in container: {str(e)}")
        return None


def start_scenario_runner_process(xosc: str, **kw_args):
    env = os.environ.copy()
    env["PYTHONUNBUFFERED"] = "1"

    scenario_root = os.environ.get("SCENARIO_RUNNER_ROOT", "")
    scenario_runner_app = os.path.join(scenario_root, "scenario_runner.py")
    scenario_runner_command = [
        "poetry",
        "run",
        "python",
        scenario_runner_app,
        "--openscenario",
        xosc,
    ]
    try:
        proc_scenario = subprocess.Popen(
            scenario_runner_command,
            stdout=subprocess.PIPE,
            stderr=subprocess.STDOUT,
            text=True,
            bufsize=1,
            env=env,
            preexec_fn=os.setsid,
            **kw_args,
        )
        return proc_scenario
    except Exception as e:
        print(f"Failed to start scenario runner: {str(e)}")
        return None


def stop_process(process):
    """手动停止Docker中的进程"""
    if process:
        try:
            os.kill(process.pid, signal.SIGTERM)
            print(f"Process with PID {process.pid} stopped.")
        except Exception as e:
            print(f"Failed to stop process with PID {process.pid}: {str(e)}")


def single_case(xosc: str, record: bool) -> None:
    xosc = os.path.realpath(xosc)
    proc_scenario = start_scenario_runner_process(xosc)
    if proc_scenario is None:
        return

    # wait for scenario loading
    for line in proc_scenario.stdout:
        line = line.strip()
        if line.startswith("ScenarioManager: Running scenario"):
            break

    # bag_path = get_bag_path(xosc)
    # proc_record = start_bag_record_process(bag_path)
    # if proc_record is None:
    #     return

    print("start sim control")
    sim_control_app = os.path.join(os.path.dirname(os.path.realpath(__file__)), "AEBTest_PNC.py")
    sim_control_command = ["python", sim_control_app, "--xosc", xosc]

    proc_sim_control = subprocess.run(sim_control_command)

    proc_scenario.stdout.close()
    proc_scenario.wait()


def main():
    argparser = argparse.ArgumentParser(description="AEB test cli application")
    argparser.add_argument(
        "scenarios",
        metavar="SCENARIO[S]",
        help="scenario file or scenarios dir",
    )

    argparser.add_argument(
        "-r",
        "--record",
        action="store_true",
        dest="record",
        help="record rscl bag",
    )

    args = argparser.parse_args()

    single_case(args.scenarios, args.record)


if __name__ == "__main__":
    try:
        main()
    except KeyboardInterrupt as e:
        print("Bye")
    except Exception:
        traceback.print_exc()
