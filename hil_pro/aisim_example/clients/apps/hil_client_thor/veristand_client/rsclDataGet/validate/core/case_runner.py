import time
import yaml
import re
from typing import Any, Dict, List, Callable, Tuple

# ---------------------- Helpers ---------------------- #


def eval_condition(cond: str, context: Dict[str, Any]) -> bool:
    """Evaluate a condition string using current context."""
    try:
        return eval(cond, {}, context)
    except Exception as e:
        print(f"[Condition Error] {cond} -> {e}")
        return False


def parse_command(cmd: str) -> Tuple[str, str]:
    """Split 'topic:field = value' type strings."""
    if ":unset" in cmd:
        return cmd.replace(":unset", ""), "unset"
    elif ":r" in cmd or ":f" in cmd or ":s" in cmd:
        k, v = cmd.split("=")
        return k.strip(), v.strip()
    elif "=" in cmd:
        k, v = cmd.split("=")
        return k.strip(), v.strip()
    else:
        raise ValueError(f"Unsupported command: {cmd}")


def change_detected(history: List[Any], from_val, to_val) -> bool:
    if not history or len(history) < 2:
        return False
    return history[-2] == from_val and history[-1] == to_val


# ---------------------- Main Runner ---------------------- #


class TestcaseRunner:
    def __init__(self, yaml_path: str):
        with open(yaml_path, "r") as f:
            self.case = yaml.safe_load(f)

        self.context = {
            "t": 0,
            "t0": 0,
            "ego": {"vel": 0},  # 可扩展模拟车辆信息
        }
        self.history = {}  # topic field -> list of values

    def prepare(self):
        print("[Prepare] Initializing test case...")
        self.context["t0"] = time.time()
        self.context["t"] = 0

    def simulate_time(self, duration_s: float):
        """模拟从 prepare 到 duration_s 秒的执行过程"""
        start = time.time()
        while self.context["t"] < duration_s:
            now = time.time()
            self.context["t"] = now - self.context["t0"]
            self.update_context()
            self.process_steps()
            time.sleep(0.05)  # 20Hz 执行频率

    def update_context(self):
        # TODO: 更新实际的 topic / ego 数据。这里只是示例。
        self.context["ego"]["vel"] += 0.5  # 模拟 ego 速度变化
        for k in self.history:
            self.history[k].append(self.context.get(k, None))

    def process_steps(self):
        if "steps" not in self.case:
            return
        for step in self.case["steps"]:
            if isinstance(step, str):
                if "when" in step:
                    cmd, cond = step.split("when")
                    cmd = cmd.strip()
                    cond = cond.strip()
                    if eval_condition(cond, self.context):
                        self.apply_command(cmd)
                else:
                    self.apply_command(step)

    def apply_command(self, cmd: str):
        topic_field, value = parse_command(cmd)
        print(f"[Command] {topic_field} => {value}")
        self.context[topic_field] = value
        if topic_field not in self.history:
            self.history[topic_field] = [value]

    def check_expects(self):
        print("[Check] Validating expectations...")
        results = []
        for exp in self.case.get("expects", []):
            if isinstance(exp, str):
                if "change" in exp:
                    match = re.match(r"(.*)\s+change\((.*)\)", exp)
                    if match:
                        field = match.group(1).strip()
                        args = match.group(2).split(",")
                        from_val = args[0].strip() or None
                        to_val = args[1].strip() or None
                        res = change_detected(self.history.get(field, []), from_val, to_val)
                        results.append((exp, res))
                elif "==" in exp or ">" in exp or "<" in exp:
                    res = eval_condition(exp, self.context)
                    results.append((exp, res))
                else:
                    results.append((exp, False))
        for r in results:
            print(f"[EXPECT] {r[0]} --> {'✔️' if r[1] else '❌'}")

    def run(self):
        self.prepare()
        self.simulate_time(15)  # 模拟15秒
        self.check_expects()
