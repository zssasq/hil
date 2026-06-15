import time
import ast
import re
import threading
from collections import defaultdict

# 模拟全局状态
t0 = time.time()
t = lambda: time.time() - t0
ego = {
    "vel": 0,
}
topics = {}
topic_history = {}


def set_value(key, val):
    if key.startswith("ego."):
        field = key.split(".", 1)[1]
        ego[field] = val
    else:
        topics[key] = val
        topic_history.setdefault(key, []).append((time.time(), val))


def get_value(key):
    if key.startswith("ego."):
        field = key.split(".", 1)[1]
        return ego.get(field, None)
    return topics.get(key, None)


def get_tx(key):
    hist = topic_history.get(key, [])
    if not hist:
        return float("inf")
    last_time, _ = hist[-1]
    return time.time() - last_time


def substitute_tx(expr: str):
    return re.sub(r"tx\s*>\s*([\w:/\.\[\]\']+)", lambda m: f'get_tx("{m.group(1).strip()}") >', expr)


def eval_expr(expr: str) -> bool:
    expr = substitute_tx(expr)
    try:
        expr_ast = ast.parse(expr, mode="eval")
        code = compile(expr_ast, filename="<ast>", mode="eval")
        return eval(code, {}, EvalContext())
    except Exception as e:
        print(f"[Eval Error] {expr}: {e}")
        return False


class EvalContext(dict):
    def __getitem__(self, item):
        if item == "t":
            return t()
        elif item.startswith("ego."):
            return get_value(item)
        elif ":" in item or item in topics:
            return get_value(item)
        else:
            raise KeyError(f"Unknown variable: {item}")


def parse_duration(dur_str: str) -> float:
    if dur_str.endswith("ms"):
        return float(dur_str[:-2]) / 1000
    elif dur_str.endswith("s"):
        return float(dur_str[:-1])
    elif dur_str.endswith("m"):
        return float(dur_str[:-1]) * 60
    else:
        return float(dur_str)


def parse_duration(dur_str: str) -> float:
    dur_str = dur_str.strip()

    if dur_str.lower() == "inf":
        return float("inf")

    match = re.match(r"^(\d+(?:\.\d+)?)\s+(ms|s|m)?$", dur_str)
    if not match:
        raise ValueError(f"Invalid duration format: '{dur_str}'")

    value, unit = match.groups()
    value = float(value)

    if unit == "ms":
        return value / 1000
    elif unit == "s":
        return value
    elif unit == "m":
        return value * 60
    else:
        return value


def wait_until(expr: str, timeout: float = 5.0, interval: float = 0.01):
    start = time.time()
    while time.time() - start < timeout:
        if eval_expr(expr):
            return True
        time.sleep(interval)
    return False


def wait_dur(expr: str, dur: float, timeout: float = 5.0, interval: float = 0.01):
    satisfied_since = None
    start_time = time.time()
    while time.time() - start_time < timeout:
        now = time.time()
        if eval_expr(expr):
            if satisfied_since is None:
                satisfied_since = now
            elif now - satisfied_since >= dur:
                return True
        else:
            satisfied_since = None
        time.sleep(interval)
    return False


def run_step(action_expr: str):
    if "when" in action_expr:
        match = re.match(r"(.*?)\s*=\s*(.*?)\s+when\s+(.*?)\s+dur\s+(\d+\w+)", action_expr)
        if match:
            key, val, cond, dur = match.groups()
            val = eval(val, {}, EvalContext())
            dur_sec = parse_duration(dur)
            if wait_dur(cond, dur_sec):
                set_value(key.strip(), val)
            return

        match = re.match(r"(.*?)\s*=\s*(.*?)\s+when\s+(.*)", action_expr)
        if match:
            key, val, cond = match.groups()
            val = eval(val, {}, EvalContext())
            if wait_until(cond):
                set_value(key.strip(), val)
            return

    key, val = action_expr.split("=", 1)
    key = key.strip()
    val = eval(val.strip(), {}, EvalContext())
    set_value(key, val)


def run_steps_in_parallel(step_exprs):
    threads = []
    for expr in step_exprs:
        t = threading.Thread(target=run_step, args=(expr,))
        t.start()
        threads.append(t)
    for t in threads:
        t.join()


def run_dag(steps):
    completed = set()
    waiting = defaultdict(list)
    step_threads = {}

    for idx, step in enumerate(steps):
        if isinstance(step, str):
            waiting[()].append((idx, step))
        elif isinstance(step, dict) and "parallel" in step:
            for expr in step["parallel"]:
                waiting[()].append((idx, {"parallel": [expr]}))
        elif isinstance(step, dict):
            depends = tuple(step.get("after", []))
            waiting[depends].append((idx, step["do"] if "do" in step else step))

    def run_task(idx, expr):
        if isinstance(expr, dict) and "parallel" in expr:
            run_steps_in_parallel(expr["parallel"])
        else:
            run_step(expr)
        completed.add(idx)
        run_ready()

    def run_ready():
        ready = []
        for deps, tasks in list(waiting.items()):
            if all(d in completed for d in deps):
                ready.extend(tasks)
                del waiting[deps]
        for idx, expr in ready:
            thread = threading.Thread(target=run_task, args=(idx, expr))
            step_threads[idx] = thread
            thread.start()

    run_ready()
    for thread in step_threads.values():
        thread.join()


if __name__ == "__main__":
    steps = [
        "ego.vel = 5",
        {"parallel": ["ego.vel = 10 when t > 1 dur 500ms", "ego.vel = 15 when t > 2"]},
        {"do": "ego.vel = 20", "after": [1]},
    ]
    run_dag(steps)
    print("Final ego.vel:", ego["vel"])
