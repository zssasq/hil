import pytest
from typing import Callable
from dsl_parser import parse_testcase_from_dict, TestCase


# 假设你已经使用 parse_testcase() 得到结构化数据
def generate_pytest_code(testcase: TestCase) -> str:
    lines = []
    lines.append(f"# Generated from scenario: {testcase.scenario}\n")
    lines.append("import time\n")
    lines.append("\n")
    lines.append("def test_scenario():")
    lines.append(f"    # 数据路径: {testcase.dataurl}")
    lines.append("    # 前置条件")
    for cond in testcase.prepare:
        lines.append(f"    assert {convert_expr(cond)}")

    lines.append("    t0 = time.time()")

    lines.append("    # 动作执行")
    for step in testcase.steps:
        when = f" if {convert_expr(step.when)}" if step.when else ""
        dur = step.dur or ""
        cmd = convert_command(step.command)
        lines.append(f"    # Step: {cmd}{when} dur={dur}")
        lines.append(f"    # (模拟发送/控制命令的逻辑需实现)")

    lines.append("\n    # 断言预期结果")
    for exp in testcase.expects:
        condition = convert_expr(exp.expr)
        when = f" if {convert_expr(exp.when)}" if exp.when else ""
        lines.append(f"    assert {condition}{when}")

    return "\n".join(lines)


def convert_expr(expr: str) -> str:
    if not expr:
        return "True"
    return expr.replace("&&", "and").replace("||", "or")


def convert_command(cmd: str) -> str:
    if cmd.startswith("/"):
        return cmd.replace(":", ".").replace("/", "_").strip("_")
    return cmd


if __name__ == "__main__":
    import sys
    from pathlib import Path

    yaml_path = Path(sys.argv[1])
    output_path = yaml_path.with_suffix(".generated_test.py")

    with yaml_path.open("r") as f:
        content = f.read()

    testcase = parse_testcase_from_dict(content)
    result_code = generate_pytest_code(testcase)
    output_path.write_text(result_code)
    print(f"✅ Generated test case to: {output_path}")
