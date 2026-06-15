from dataclasses import dataclass, field
from typing import List, Dict, Optional, Union, Any
import logging
import re
import math
from pathlib import Path

from lark import Lark, Transformer, Visitor, Tree, Token, v_args
from jinja2 import Environment, FileSystemLoader

from .load_testcase import load_testcase
from validate.common.oss_client import parse_data_url


@dataclass
class Alias:
    name: str
    value: str


@dataclass
class Scenario:
    dataurl: str = field(default=None)
    local: str = field(default=None)


@dataclass
class Step:
    action: str
    when: Optional[str] = field(default=None)
    dur: Optional[str] = field(default=None)


@dataclass
class Expectation:
    expr: str
    when: str


@dataclass
class TestCaseIR:
    name: Optional[str]
    author: Optional[List[str]]
    scenario: Scenario
    platform: Optional[List[str]]
    topic_alias: List[Alias]
    field_alias: List[Alias]
    prepare: List[str]
    steps: List[Step]
    expects: List[Expectation]


def parse_action(action_str: str) -> Any:
    action_grammar = r"""
        ?start: action

        action: expr (";" expr)*

        ?expr: NAME "=" value                           -> var_assign
            | NAME ":" TOPIC_CMD ("=" value)?           -> alias_control
            | NAME ":" FIELD_PATH "=" value             -> alias_assign
            | NAME "." NAME "=" value                   -> alias_d_assign
            | TOPIC_NAME ":" TOPIC_CMD ("=" value)?     -> topic_control
            | TOPIC_NAME ":" FIELD_PATH "=" value       -> topic_assign

        ?value: arith_expr

        ?arith_expr: arith_expr "+" term     -> add
                | arith_expr "-" term        -> sub
                | term

        ?term: term "*" factor               -> mul
            | term "/" factor                -> div
            | factor

        ?factor: SIGNED_NUMBER            
            | ESCAPED_STRING              
            | BOOL_TRUE                   
            | BOOL_FALSE                  
            | NAME                        
            | "(" arith_expr ")"          -> grouped



        NAME: /[a-zA-Z_][a-zA-Z0-9_]*/
        TOPIC_NAME: /\/[a-zA-Z0-9_]+(\/[a-zA-Z0-9_]+)+/
        TOPIC_CMD: "r" | "f" | "s" | "unset"
        FIELD_PATH: /[a-zA-Z]+(\.[a-zA-Z0-9_]+)+/
        

        BOOL_TRUE: "true"
        BOOL_FALSE: "false"

        %import common.ESCAPED_STRING
        %import common.SIGNED_NUMBER
        %import common.WS
        %ignore WS
    """

    parser = Lark(action_grammar, parser="lalr")
    return parser.parse(action_str)


def parse_condition(cond_str: str) -> Any:
    cond_grammer = r"""
        ?start: expr

        ?expr: or_expr

        ?or_expr: and_expr
                | or_expr "||" and_expr   -> or_op

        ?and_expr: not_expr
                | and_expr "&&" not_expr   -> and_op
                | and_expr "&&" delta_expr -> delta_op
        
        ?delta_expr: "dt" ">" SIGNED_NUMBER -> delta_t_op
                | "df" ">" SIGNED_NUMBER -> delta_f_op
            

        ?not_expr: "!" not_expr           -> not_op
                | comparison

       
        ?comparison: arith_expr COMPARATOR arith_expr  -> compare
           | arith_expr "~"  distribution        -> distribute
           | arith_expr      distribution        -> distribute
           | arith_expr

        ?distribution: "change" "(" [dist_args] ")"        -> dist_change
            | "i_line" "(" [dist_args] ")"                -> dist_i_line
            | "l_line" "(" [dist_args] ")"                -> dist_l_line
            | "m_line" "(" [dist_args] ")"                -> dist_m_line
            | "u_line" "(" [dist_args] ")"                -> dist_u_line
            | "v_line" "(" [dist_args] ")"                -> dist_v_line
            | "sin_line" "(" [dist_args] ")"              -> dist_sin_line
            | "sin_line" "(" [dist_args] ")"              -> dist_sin_line

        ?arith_expr: arith_expr "+" term     -> add
                | arith_expr "-" term        -> sub
                | term

        ?term: term "*" factor               -> mul
            | term "/" factor                -> div
            | factor

        ?factor: SIGNED_NUMBER            
            | ESCAPED_STRING              -> string
            | BOOL_TRUE                   
            | BOOL_FALSE                  
            | NAME                        -> var
            | "(" expr ")"                -> grouped
            | NAME ":" FIELD_PATH         -> alias_value
            | TOPIC_NAME ":" FIELD_PATH   -> topic_value 
            | NAME "." NAME               -> custom_value

        // distribution 参数
        ?dist_args: dist_arg ("," dist_arg)*
        ?dist_arg: [or_expr]
            
        NAME: /[a-zA-Z_][a-zA-Z0-9_]*/
        TOPIC_NAME: /\/[a-zA-Z0-9_]+(\/[a-zA-Z0-9_]+)+/
        FIELD_PATH: /[a-zA-Z]+(\.[a-zA-Z0-9_]+)+/
        COMPARATOR: "==" | "!=" | ">" | "<" | ">=" | "<="


        BOOL_TRUE: "true"
        BOOL_FALSE: "false"

        %import common.ESCAPED_STRING
        %import common.SIGNED_NUMBER
        %import common.WS
        %ignore WS

    """

    parser = Lark(cond_grammer, parser="lalr")
    return parser.parse(cond_str)


def parse_duration(dur_str: str) -> float:
    dur_str = dur_str.strip().lower()

    if dur_str.lower() == "inf":
        return float("inf")

    match = re.match(r"^([0-9]*\.?[0-9]*)\s*(ms|s|m)?$", dur_str)
    if not match:
        raise ValueError(f"Invalid duration format: '{dur_str}'")

    value, unit = match.groups()
    value = float(value)

    if unit == "ms":
        return value / 1000
    elif unit == "s" or not unit:
        return value
    elif unit == "m":
        return value * 60
    else:
        raise ValueError(f"Invalid duration uint: '{dur_str}'")


def _parse_step_expr(expr: str) -> Step:
    tokens = tokenize_expression(expr)
    n = len(tokens)
    action_tokens = []
    when_tokens = []
    dur_tokens = []

    i = 0
    mode = "action"

    while i < n:
        token = tokens[i]
        if token == "when":
            mode = "when"
            i += 1
            continue
        elif token == "dur":
            mode = "dur"
            i += 1
            continue

        if mode == "action":
            action_tokens.append(token)
        elif mode == "when":
            when_tokens.append(token)
        elif mode == "dur":
            dur_tokens.append(token)

        i += 1

    if len(dur_tokens) > 1:
        raise ValueError(f"dur is error: {expr}")

    return Step(
        action=" ".join(action_tokens) if action_tokens else None,
        when=" ".join(when_tokens) if when_tokens else None,
        dur="".join(dur_tokens) if dur_tokens else None,
    )


def parse_step(step: Union[str, Dict[str, Any]]) -> Step:
    if isinstance(step, str):
        return _parse_step_expr(step)
    elif isinstance(step, dict):
        step_1 = dict(step)
        when = step_1.pop("when", None)
        dur = step_1.pop("dur", None)
        action = step_1.pop("action", None)

        if action is None:
            raise ValueError(f"action is empty. {step}")

        if not isinstance(action, str):
            raise ValueError(f"Dont supported action. {step}")

        return Step(action=action, when=when, dur=dur)
    else:
        raise ValueError(f"Dont supported step: {step}")


def parse_platform(platform_s: Union[str, List[str]]) -> List[str]:
    if isinstance(platform_s, str):
        return [platform_s.strip().lower()]
    elif isinstance(platform_s, list):
        return [pt.strip().lower() for pt in platform_s]
    else:
        logging.warning(f"Invalid platform info: {platform_s}")
        return []


def tokenize_expression(s: str) -> List[str]:
    tokens = []
    buffer = []
    in_quote = None
    i = 0

    while i < len(s):
        char = s[i]

        # 进入或退出引号
        if char in ('"', "'"):
            if in_quote is None:
                in_quote = char
                buffer.append(char)
            elif in_quote == char:
                buffer.append(char)
                tokens.append("".join(buffer))
                buffer.clear()
                in_quote = None
            else:
                buffer.append(char)
            i += 1
            continue

        # 如果在引号中，直接加字符
        if in_quote:
            buffer.append(char)
            i += 1
            continue

        # 如果遇到空白，结束当前 token
        if char.isspace():
            if buffer:
                tokens.append("".join(buffer))
                buffer.clear()
            i += 1
            continue

        # 默认情况，正常添加字符
        buffer.append(char)
        i += 1

    # 收尾：还有残余 buffer
    if buffer:
        tokens.append("".join(buffer))

    return tokens


def parse_expect(expect: Union[str, Dict[str, Any]]) -> Expectation:
    if isinstance(expect, str):
        tokens = tokenize_expression(expect)
        n = len(tokens)
        expr_tokens = []
        when_tokens = []

        i = 0
        mode = "expr"

        while i < n:
            token = tokens[i]
            if token == "when":
                mode = "when"
                i += 1
                continue

            if mode == "expr":
                expr_tokens.append(token)
            elif mode == "when":
                when_tokens.append(token)

            i += 1

        if not expr_tokens:
            raise ValueError(f"Invalid expect: {expr}")

        return Expectation(
            expr=" ".join(expr_tokens) if expr_tokens else None,
            when=" ".join(when_tokens) if when_tokens else None,
        )
    elif isinstance(expect, dict):
        when = expect.get("when", None)
        expr = expect.get("expr", None)

        if expr is None:
            raise ValueError(f"Expect expression is empty. {expect}")
        elif not isinstance(expr, str):
            raise ValueError(f"Dont supported expr. {expect}")
        if when is not None and not isinstance(when, str):
            raise ValueError(f"Dont supported when. {expect}")

        return Expectation(expr=expr, when=when)
    else:
        raise ValueError(f"Dont supported expect: {expect}")


def parse_testcase_from_dict(case_data: Dict[str, Any], data_root: str = "") -> TestCaseIR:
    """ """
    name = case_data.get("name", None)
    auth = case_data.get("auth", [])

    scenario_d = case_data.get("scenario", None)
    if scenario_d is None:
        raise ValueError("Miss scenario info in testcase")
    try:
        scenario = Scenario(**scenario_d)
        if scenario.dataurl is None and scenario.local is None:
            raise ValueError("Scenario info is empty")

        if scenario.local is None:
            _, data_path = parse_data_url(scenario.dataurl)
            data_local = str(Path(data_root) / Path(data_path).stem)
            scenario.local = data_local
            logging.info(f"Scenario local path is empty, set to {data_local}")

    except Exception as e:
        raise ValueError(f"Invalid scenario info in testcase: '{scenario_d}'")

    platform = parse_platform(case_data.get("platform", []))

    alias_items: dict = case_data.get("topic_alias", {}) or {}
    alias_items.update(case_data.get("alias", {}) or {})
    topic_alias = [Alias(name=k.strip(), value=v.strip()) for k, v in alias_items.items()]

    field_alias = case_data.get("field_alias", {}) or {}
    field_alias = [Alias(name=k.strip(), value=v.strip()) for k, v in case_data.get("field_alias", {}).items()]

    prepare = case_data.get("prepare", [])
    # if not case_data.get("steps"):
    #     raise ValueError('Invalid testcase: steps is empty')
    steps = [parse_step(s) for s in case_data.get("steps", [])]

    # if not case_data.get("expects"):
    #     raise ValueError('Invalid testcase: expects is empty')
    expects = [parse_expect(s) for s in case_data.get("expects")]

    return TestCaseIR(
        name=name,
        author=auth,
        scenario=scenario,
        platform=platform,
        topic_alias=topic_alias,
        field_alias=field_alias,
        prepare=prepare,
        steps=steps,
        expects=expects,
    )


def parse_testcase_from_file(filename: str, include_dirs: List[str] = [], data_root: str = None) -> TestCaseIR:
    case_data = load_testcase(filename, include_dirs)
    if len(case_data) == 0:
        return None
    return parse_testcase_from_dict(case_data, data_root)


def generate_py_file(
    testcase_yaml: str, output_dir: str, include_dirs: List[str] = [], data_root: str = "/data/senseauto_data/rscl_data"
) -> str:

    testcase = parse_testcase_from_file(testcase_yaml, include_dirs, data_root)

    render_ctx = build_render_context(testcase)

    case_filename = testcase.name or Path(testcase_yaml).stem
    save_file = str(Path(output_dir, f"{case_filename}.py"))
    render_template(render_ctx, save_file)

    return save_file


def build_render_context(testcase: TestCaseIR) -> Dict[str, Any]:
    ast_visitor = ExtracMappingVisitor(testcase.topic_alias, testcase.field_alias)
    compiler = TestcaseCompile(testcase.topic_alias, testcase.field_alias)

    prepare_checks = []
    step_reset_statements = []

    for prepare in testcase.prepare:
        pre_ast = parse_condition(prepare)
        ast_visitor.visit(pre_ast)
        p = compiler.transform(pre_ast)
        prepare_checks.append(p)

    prepare_expr = " AND ".join(prepare_checks) or "True"

    ctx_steps = []
    for idx, step in enumerate(testcase.steps, 1):
        action_ast = parse_action(step.action)
        cond_ast = parse_condition(step.when) if step.when else None

        compiler.reset_statements = []
        p = compiler.transform(action_ast)

        ctx_step = {"action": p}

        ast_visitor.visit(action_ast)
        if cond_ast:
            ast_visitor.visit(cond_ast)
            p = compiler.transform(cond_ast)

            ctx_step["when"] = p

        if step.dur:
            dur = parse_duration(step.dur)
            if not math.isinf(dur):
                ctx_step["dur"] = dur

                # reset func
                reset_body = compiler.reset_statements
                if len(reset_body):
                    step_reset_func = (f"def step_reset_{idx}():", reset_body)
                else:
                    step_reset_func = (f"def step_reset_{idx}():", ["pass"])

                step_reset_statements.append(step_reset_func)

        ctx_steps.append(ctx_step)

    # TODO
    # for expect in testcase.expects:
    #     expr_ast = parse_condition(expect.expr)
    #     cond_ast = parse_condition(expect.when) if expect.when else None

    #     ast_visitor.visit(expr_ast)
    #     if cond_ast:
    #         ast_visitor.visit(cond_ast)

    mapping_topics = ast_visitor.get_mapping_list()
    sub_topics = ast_visitor.get_subscribe_list()

    return {
        "case_name": testcase.name,
        "case_author": testcase.author,
        "scenario": testcase.scenario,
        "conf_mapping": mapping_topics,
        "conf_subscribe": sub_topics,
        "prepare": prepare_expr,
        "steps": ctx_steps,
        "step_before": compiler.parent_scope,
        "step_resets": step_reset_statements,
    }


class ExtracMappingVisitor(Visitor):
    def __init__(self, topic_alias: List[Alias], field_alias: List[Alias]):
        super().__init__()
        self.topic_alias_mapping = {alias.name: alias.value for alias in topic_alias}
        self.field_alias_mapping = {alias.name: alias.value for alias in field_alias}
        self.mapping_list = set()
        self.sub_list = set()

    def alias_control(self, tree):
        alias_name = tree.children[0].value
        if alias_name in self.topic_alias_mapping:
            self.mapping_list.add(self.topic_alias_mapping.get(alias_name))
        else:
            raise ValueError(f"Not found alias: {alias_name}")

    def alias_assign(self, tree):
        alias_name = tree.children[0].value
        if alias_name in self.topic_alias_mapping:
            self.mapping_list.add(self.topic_alias_mapping.get(alias_name))
        else:
            raise ValueError(f"Not found alias: {alias_name}")

    def alias_d_assign(self, tree):
        alias_topic = tree.children[0].value
        if alias_topic in self.topic_alias_mapping:
            self.mapping_list.add(self.topic_alias_mapping.get(alias_topic))
        else:
            raise ValueError(f"Not found alias: {alias_topic}")

    def topic_control(self, tree):
        self.mapping_list.add(tree.children[0].value)

    def topic_assign(self, tree):
        self.mapping_list.add(tree.children[0].value)

    def alias_value(self, tree):
        alias_field = tree.children[0].value
        if alias_field in self.topic_alias_mapping:
            self.sub_list.add(self.topic_alias_mapping.get(alias_field))
        else:
            raise ValueError(f"Not found alias: {alias_field}")

    def custom_value(self, tree):
        alias_topic = tree.children[0].value
        if alias_topic in self.topic_alias_mapping:
            self.sub_list.add(self.topic_alias_mapping.get(alias_topic))
        else:
            raise ValueError(f"Not found topic alias: {alias_topic}")

    def topic_value(self, tree):
        topic_name = tree.children[0].value
        self.sub_list.add(topic_name)

    def get_mapping_list(self) -> List[str]:
        return list(self.mapping_list)

    def get_subscribe_list(self) -> List[str]:
        return list(self.sub_list)


@v_args(inline=True)
class TestcaseCompile(Transformer):
    def __init__(self, topic_alias: List[Alias], field_alias: List[Alias]):
        super().__init__()
        self.topic_alias = {alias.name: alias.value for alias in topic_alias}
        self.field_alias = {alias.name: alias.value for alias in field_alias}
        self.parent_scope = []
        self.reset_statements = []

    def gen_delat_expr(self, expr: str, delta_t: str, dur: float) -> int:
        idx = len(self.parent_scope)
        pred_name = f"pred_{idx}"
        gen_pred_name = "g_" + pred_name

        self.parent_scope.append((f"{pred_name} = lambda : {expr}", f"{gen_pred_name} = {delta_t}({pred_name}, {dur})"))

        return gen_pred_name

    # start assign expr
    def action(self, *items):
        return list(items)

    def var_assign(self, token, expr):
        return f"{token} = {expr}"

    def alias_control(self, name, cmd, val=None):
        topic_name = self.topic_alias.get(name)
        return self.topic_control(topic_name, cmd, val)

    def alias_assign(self, name, field, val):
        topic_name = self.topic_alias.get(name)
        return self.topic_assign(topic_name, field, val)

    def alias_d_assign(self, topic_alias, field_alias, val):
        topic_name = self.topic_alias.get(topic_alias)
        field_name = self.field_alias.get(field_alias)
        return self.topic_assign(topic_name, field_name, val)

    def topic_control(self, name, cmd_token, val=None):
        cmd_mapping = {"r": "repeat_command", "f": "freq_command", "s": "stop_command", "unset": "update_command"}
        cmd_func = cmd_mapping.get(cmd_token)
        if cmd_token == "f":
            # 如何知道topic的原始 frep？ TODO
            # 从某个系统
            pass
        elif cmd_token == "r":
            reset = f"inject_client.{cmd_func}('{name}', {not val})"
            self.reset_statements.append(reset)
        elif cmd_token == "s":
            reset = f"inject_client.{cmd_func}('{name}', {not val})"
            self.reset_statements.append(reset)

        return f"inject_client.{cmd_func}('{name}', {val})"

    def topic_assign(self, name, field, val):
        reset_statement = f"inject_client.update_command('{name}')"
        self.reset_statements.append(reset_statement)
        return f"inject_client.update_command('{name}', '{field}', {val})"

    # start condition expr
    def or_op(self, left, right):
        return f"({left} or {right})"

    def and_op(self, left, right):
        return f"({left} and {right})"

    def delta_op(self, left, right):
        """
        在当前代码块的外层，生成 pred 和 闭包调用，
        当前语句中直接使用 闭包调用
        """
        f_name, dur = right
        pred_name = self.gen_delat_expr(left, f_name, dur)
        return pred_name + "()"

    def delta_t_op(self, value):
        return "condition_dt", value

    def delta_f_op(self, value):
        return "condition_df", value

    def not_op(self, value):
        return f"(not {value})"

    def compare(self, left, op, right):
        """
        如果 op 为 == 时，float 比较问题
           当有一个参数为 const
             为float，对 当前表达式使用 approx 比较
           没有 const ，使用 approx 比较

        """
        return f"({left} {op} {right})"

    def add(self, left, right):
        return f"({left} + {right})"

    def sub(self, left, right):
        return f"({left} - {right})"

    def mul(self, left, right):
        return f"({left} * {right})"

    def div(self, left, right):
        return f"({left} / {right})"

    def grouped(self, expr):
        return f"({expr})"

    def alias_value(self, name, path):
        topic_name = self.topic_alias.get(name)
        return self.topic_value(topic_name, path)

    def topic_value(self, topic, path):
        """
        TODO： topic_value 会在某些时候为空 None ，导致程序出错
        解决办法：
        1.如果是在一个 topic_value 是出现在一个 bool 表达式 中，
        在表达式的最前边加上一条语句： topic_value is not None

        2. 对 get_topic_value() 的返回值使用类封装，该类实现所有的
        运算符重载

        选择方案2更适用一些吧

        """
        return f"inject_client.get_topic_value('{topic}', '{path}')"

    def custom_value(self, a, b):
        topic_name = self.topic_alias.get(a, None)
        field_path = self.field_alias.get(b, None)

        if topic_name and field_path:
            return self.topic_value(topic_name, field_path)
        else:
            return f"{a}.{b}"

    def var(self, name):
        if name == "t":
            return "self.t"
        return str(name)

    def string(self, s):
        return s

    def BOOL_TRUE(self, token):
        return "True"

    def BOOL_FALSE(self, token):
        return "False"

    def SIGNED_NUMBER(self, n):
        return str(n)

    def COMPARATOR(self, token):
        return str(token)

    def NAME(self, token):
        return str(token)

    def TOPIC_NAME(self, token):
        return str(token)

    def FIELD_PATH(self, token):
        return str(token)


def render_template(context: Dict[str, Any], save_file: str):
    template_dir = str(Path(__file__).parent)
    env = Environment(loader=FileSystemLoader(template_dir), trim_blocks=True, lstrip_blocks=True)

    template = env.get_template("testcase.py.j2")

    output = template.render(context)

    gen_dir = Path(save_file).parent
    gen_dir.mkdir(parents=True, exist_ok=True)

    with open(save_file, "w") as f:
        f.write(output)
