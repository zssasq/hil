from lark import Lark, Transformer, v_args

# Grammar for parsing DSL step expressions
step_grammar = r"""
    start: step

    step: assignment when_clause? duration_clause?

    assignment: expr ("&&" expr)*
    expr: NAME "=" value
        | NAME "." NAME "=" value

    when_clause: "when" condition
    condition: or_expr
    or_expr: and_expr ("||" and_expr)*
    and_expr: comparison ("&&" comparison)*
    comparison: operand comparator operand
    operand: NAME | ESCAPED_STRING | SIGNED_NUMBER | NAME "." NAME
    comparator: ">=" | "<=" | ">" | "<" | "==" | "!="

    duration_clause: "dur" duration
    duration: ESCAPED_STRING | SIGNED_NUMBER "ms"? | "inf"

    NAME: /[a-zA-Z_][a-zA-Z0-9_.]*/
 
    value: SIGNED_NUMBER           -> number
      | ESCAPED_STRING          -> string
      | NAME                    -> var
    %import common.ESCAPED_STRING
    %import common.SIGNED_NUMBER
    %import common.WS
    %ignore WS
"""


# Transformer to turn parse tree into Python-executable dict
@v_args(inline=True)
class StepTransformer(Transformer):
    def start(self, step):
        return step

    def step(self, assign, when=None, dur=None):
        return {
            "assignments": assign,
            "when": when,
            "duration": dur,
        }

    def assignment(self, *exprs):
        return list(exprs)

    def expr(self, *parts):
        print(parts)
        return parts
        if len(parts) == 3:
            return (parts[0], parts[1], parts[2])
        else:
            return (parts[0], parts[1], parts[2], parts[3], parts[4])

    def when_clause(self, cond):
        return cond

    def duration_clause(self, dur):
        return dur

    def duration(self, val):
        return str(val)

    # def comparator(self):
    #     return str(tok)

    def operand(self, tok):
        return str(tok)

    def comparison(self, left, op, right):
        return (left, op, right)

    def and_expr(self, *args):
        return list(args)

    def or_expr(self, *args):
        return list(args)


# Parser function
def parse_step(code):
    # parser = Lark(step_grammar, parser='lalr')
    parser = Lark.open("validate/testcase/dsl.lark")
    return parser.parse(code)


# Code generator: step dict => python executable function
def step_to_python(step_dict):
    lines = []
    # When condition
    if step_dict["when"]:
        conds = flatten_condition(step_dict["when"])
        cond_code = f"if {conds}:"
        lines.append(cond_code)
        indent = "    "
    else:
        indent = ""

    # Assignments
    for expr in step_dict["assignments"]:
        if len(expr) == 3:
            lhs, op, rhs = expr
        elif len(expr) == 5:
            lhs = f"{expr[0]}.{expr[1]}"
            op, rhs = expr[3], expr[4]
        else:
            continue

        if op in ["=", "=="]:
            assign_line = f"{lhs} = {repr(rhs)}"
        else:
            assign_line = f"# Unsupported op: {' '.join(expr)}"

        lines.append(indent + assign_line)

    # Duration (optional)
    if step_dict["duration"]:
        dur = step_dict["duration"]
        lines.append(indent + f"# Duration: {dur}")

    return "\n".join(lines)


def flatten_condition(cond):
    if isinstance(cond, list):
        if all(isinstance(c, tuple) for c in cond):
            return " and ".join(f"{l} {op} {r}" for (l, op, r) in cond)
        else:
            return " or ".join(f"({' and '.join(f'{l} {op} {r}' for (l, op, r) in and_group)})" for and_group in cond)
    elif isinstance(cond, tuple):
        l, op, r = cond
        return f"{l} {op} {r}"
    else:
        return str(cond)


def func_x(arg):
    print(arg)


# Example usage
if __name__ == "__main__":

    exprs = [
        "ego.vel >= 20 / 3.6",
        'x = 10 ; ex.t = "how when then" when t > 10 && y < 20 dur 1.5 ms',
        "x = 10 when y < 20 dur 1.5",
        "x = 10 when y < 20 dur inf",
        "x = 10 when y < 20 dur 1.5m",
        "x = 10 when y < 20 dur 1.5s",
        "x = 10 when y < 20 dur 1.5  s",
        'x = 10 && ex.t = "how when then" when t > 10 && y < 20 dur 1.5ms',
        "/example/topic2:a.b == 2 && dt > 1",
        "/example/topic2:a.b == 2 && x == 10 && dt > 1",
        "/example/topic2:a.b == 2 && dt > 1 && t > 100",
        "/example/topic2:a.b == 2 || dt > 1 && t > 100",
        "tac.aeb == 6 when cvr.steering == 300 && dt>0.1",
        "tac.aeb == change(6,2) when cvr.steering == 300 && dt>0.1",
        "tac.aeb ~ change(6,2) when cvr.steering == 300 && dt>0.1",
        "tac.aeb ~ change(,2) when cvr.steering == 300 && dt>0.1",
        "tac.aeb ~ change(6,) when cvr.steering == 300 && dt>0.1",
        "tac.aeb ~ change(4+2, 1 && 2) when cvr.steering == 300 && dt>0.1",
        "tac.aeb change(6,) when cvr.steering == 300 && dt>0.1",
        "/example/topic2:a.b == 2 && dt > 1 + 1",
        "/example/topic2:a.b == 2 && dt > 1 && 1",
        "/example/topic2:a.b == 2 && dt > (1 && 1)",
        "a == 2 && c == 2 && dt > 1 + 1",
        "a == 2 || c == 2 && dt > 1 + 1",
        "a != null && b != none",
    ]

    for dsl in exprs:
        print("*" * 50)
        print(dsl)
        parsed = parse_step(dsl)
        print("[PARSED]\n", parsed.pretty())
        # code = step_to_python(parsed)
        # print("[PYTHON CODE]\n", code)

    func_x(3)
