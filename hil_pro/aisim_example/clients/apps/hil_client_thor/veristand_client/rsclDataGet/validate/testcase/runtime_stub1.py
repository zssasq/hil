import time
import ast
import re
import threading
from collections import defaultdict
from typing import Callable, Tuple

# 模拟全局状态
t0 = time.time()
t = lambda: time.time() - t0
ego = {
    "vel": 0,
}
topics = {}

# 历史记录
topic_history = {}

# 延迟满足条件状态缓存（for dur）
condition_cache = {}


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
        elif item in topics:
            return get_value(item)
        elif ":" in item:
            return get_value(item)
        else:
            raise KeyError(f"Unknown variable: {item}")


def wait_until(expr: str, timeout: float = 5.0, interval: float = 0.01):
    start = time.time()
    while time.time() - start < timeout:
        if eval_expr(expr):
            return True
        time.sleep(interval)
    return False


def condition_dt(pred: Callable[[], bool], dt: float) -> Callable[[], bool]:
    """
    dt
    对原始的 条件语句(pred) 添加 dt 语义的判断
    pred 为 true 且 持续时间大于等于 dt, return True
    pred 为 false, return False

    example:
        pred_res1 = condition_dt(pred1, 0.1)
        pred_res2 = condition_dt(pred2, 0.2)

        if pred_res1() and pred_res2():
            pass
    """
    satisfied_since = None
    dt_val = 0

    def new_pred() -> bool:
        nonlocal satisfied_since
        nonlocal dt_val
        res = pred()
        if not res:
            satisfied_since = None
            dt_val = 0
        else:
            now = time.time()
            if satisfied_since is None:
                satisfied_since = now
            dt_val = now - satisfied_since
        return res and dt_val >= dt

    return new_pred


def run_step(action_expr: str):
    if "when" in action_expr:
        match = re.match(r"(.*?)\s*=\s*(.*?)\s+when\s+(.*?)\s+dur\s+(\d+\w+)", action_expr)
        if match:
            key, val, cond, dur = match.groups()
            val = eval(val, {}, EvalContext())
            dur_sec = parse_duration(dur)
            if wait_dur(cond, dur_sec):
                set_value(key.strip(), val)
        else:
            match = re.match(r"(.*?)\s*=\s*(.*?)\s+when\s+(.*)", action_expr)
            if match:
                key, val, cond = match.groups()
                val = eval(val, {}, EvalContext())
                if wait_until(cond):
                    set_value(key.strip(), val)
    else:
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

    # 分配 ID
    for idx, step in enumerate(steps):
        if isinstance(step, str):
            waiting[()].append((idx, step))
        elif isinstance(step, dict) and "parallel" in step:
            for expr in step["parallel"]:
                waiting[()].append((idx, expr))
        elif isinstance(step, dict):
            depends = tuple(step.get("after", []))
            waiting[depends].append((idx, step["do"]))

    def run_task(idx, expr):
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


def parse_duration(dur_str: str) -> float:
    if dur_str.endswith("ms"):
        return float(dur_str[:-2]) / 1000
    elif dur_str.endswith("s"):
        return float(dur_str[:-1])
    elif dur_str.endswith("m"):
        return float(dur_str[:-1]) * 60
    else:
        return float(dur_str)


if __name__ == "__main__":
    steps = [
        "ego.vel = 5",
        {"parallel": ["ego.vel = 10 when t > 1 dur 500ms", "ego.vel = 15 when t > 2"]},
        {"do": "ego.vel = 20", "after": [1]},
    ]
    run_dag(steps)
    print("Final ego.vel:", ego["vel"])
