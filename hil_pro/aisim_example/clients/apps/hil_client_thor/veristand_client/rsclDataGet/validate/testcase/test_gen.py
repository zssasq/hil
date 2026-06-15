# test_generator.py

import os
import sys
import yaml
import re
from typing import List, Dict, Any

from jinja2 import Template
from dataclasses import dataclass, field


@dataclass
class TestScenario:
    dataurl: str = ""
    scenario: str = ""


@dataclass
class Alias:
    mapping: Dict[str, str] = field(default_factory=dict)


@dataclass
class Prepare:
    conditions: List[str] = field(default_factory=list)


@dataclass
class Command:
    target: str
    action: str
    value: Any = None
    dur: str = None


@dataclass
class Step:
    command: Command
    condition: str = ""


@dataclass
class Expectation:
    expression: str
    when: str = ""


@dataclass
class TestCase:
    name: str
    scenario: TestScenario
    alias: Alias
    prepare: Prepare
    steps: List[Step]
    expects: List[Expectation]


# ----------------------------
# Expression Utilities
# ----------------------------


def validate_expression(expr: str) -> bool:
    allowed_vars = ["t", "t0", "dt", "df", "ego"]
    allowed_ops = ["==", ">", "<", ">=", "<=", "!=", "&&", "||"]
    for op in allowed_ops:
        expr = expr.replace(op, " ")
    tokens = expr.split()
    return all(token.isnumeric() or token in allowed_vars or re.match(r"[a-zA-Z_][\w\.]*", token) for token in tokens)


# ----------------------------
# Command Registration
# ----------------------------


class CommandRegistry:
    def __init__(self):
        self.commands = {}

    def register(self, name, handler):
        self.commands[name] = handler

    def execute(self, name, *args, **kwargs):
        if name not in self.commands:
            raise ValueError(f"Unknown command: {name}")
        return self.commands[name](*args, **kwargs)


command_registry = CommandRegistry()

# Example command registration
command_registry.register("set", lambda target, value: f"set {target} to {value}")
command_registry.register("unset", lambda target: f"unset {target}")
command_registry.register("stop", lambda target: f"stop {target}")
command_registry.register("repeat", lambda target, value: f"repeat {target} to {value}")

# ----------------------------
# Template for Test Generation
# ----------------------------

TEST_TEMPLATE = Template(
    """
import pytest

def test_{{ name }}():
    print("Scenario:", {{ scenario.scenario|repr }})
    {% if prepare.conditions %}
    # Prepare
    {% for cond in prepare.conditions %}assert {{ cond|repr }}
    {% endfor %}
    {% endif %}

    {% for step in steps %}
    # Step: {{ step.command.action }} {{ step.command.target }}
    {% if step.condition %}if {{ step.condition|repr }}:
        print({{ command_registry.execute(step.command.action, step.command.target, step.command.value)|repr }})
    {% else %}
    print({{ command_registry.execute(step.command.action, step.command.target, step.command.value)|repr }})
    {% endif %}
    {% endfor %}

    {% for expect in expects %}
    # Expect
    {% if expect.when %}if {{ expect.when|repr }}:
        assert {{ expect.expression|repr }}
    {% else %}assert {{ expect.expression|repr }}
    {% endif %}
    {% endfor %}
"""
)

# ----------------------------
# Main Parsing and Generation
# ----------------------------


def parse_case(yaml_data: Dict[str, Any]) -> TestCase:
    name = yaml_data.get("name", "unnamed_case")
    scenario = TestScenario(**yaml_data.get("scenario", {}))
    alias = Alias(yaml_data.get("alias", {}))
    prepare = Prepare(yaml_data.get("prepare", []))

    steps = []
    for step in yaml_data.get("steps", []):
        if isinstance(step, str):
            m = re.match(r"(.+?)\s*=\s*(.+?)(?:\s+when\s+(.+?))?(?:\s+dur\s+(.+?))?$", step)
            if not m:
                raise ValueError(f"Invalid step format: {step}")
            target, value, cond, dur = m.groups()
            action = "set"
            steps.append(Step(Command(target=target.strip(), action=action, value=value.strip(), dur=dur), cond or ""))

    expects = []
    for expect in yaml_data.get("expects", []):
        if isinstance(expect, str):
            m = re.match(r"(.+?)(?:\s+when\s+(.+))?$", expect)
            expr, cond = m.groups()
            if not validate_expression(expr):
                raise ValueError(f"Invalid expression: {expr}")
            expects.append(Expectation(expression=expr.strip(), when=cond or ""))

    return TestCase(name, scenario, alias, prepare, steps, expects)


def generate_test_code(case: TestCase) -> str:
    return TEST_TEMPLATE.render(
        name=case.name,
        scenario=case.scenario,
        prepare=case.prepare,
        steps=case.steps,
        expects=case.expects,
        command_registry=command_registry,
    )


def main(yaml_path: str):
    with open(yaml_path, "r") as f:
        data = yaml.safe_load(f)
    case = parse_case(data)
    test_code = generate_test_code(case)
    out_path = yaml_path.replace(".yaml", ".generated_test.py")
    with open(out_path, "w") as f:
        f.write(test_code)
    print(f"Generated: {out_path}")


if __name__ == "__main__":
    if len(sys.argv) < 2:
        print("Usage: python test_generator.py case.yaml")
        sys.exit(1)
    main(sys.argv[1])
