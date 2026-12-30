"""Check the nesting depth of functions in the staged C++ diff: at most 3 nested blocks.
Blocks that count: if, else, for, while, do, switch, try, catch and lambda bodies, each with braces.
A plain scope, a braced initializer and a single statement without braces do not count. A line is
too deep when 4 or more of these blocks are open at its start or opened on it, so the line that opens
the 4th block is reported too.
New and changed code only (.kiro/steering/code-style.md, File Organization): too-deep lines are reported only when
the function has more of them than before, and only the lines the change touched; existing deep code is left alone.
Usage:
  py scripts/source-code-checks/check_nesting_depth.py [--repo-root DIR] [--self-check]
Exit 0: nothing found. Exit 1: problems printed, one per line as "<path>:<line>: <problem>".
"""
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import cpp_source_scan

nesting_limit = 3


def find_problems(old_text, new_text, added_lines):
    old_scan = cpp_source_scan.analyze(old_text)
    new_scan = cpp_source_scan.analyze(new_text)
    problems = []
    for function, old in cpp_source_scan.pair_functions(old_scan, new_scan):
        if not cpp_source_scan.touches(function, added_lines):
            continue
        deep = cpp_source_scan.deep_lines(new_scan, function, nesting_limit)
        before = 0 if old is None else len(cpp_source_scan.deep_lines(old_scan, old, nesting_limit))
        if len(deep) <= before:
            continue
        for line in sorted(deep & added_lines):
            problems.append((line, f"{function.name}: block nested deeper than {nesting_limit} levels; flatten with early return or extract a function"))
    return problems


def nested(levels, inner="work();"):
    text = ""
    for level in range(levels):
        text += "    " * (level + 1) + f"if (check_{level}()) {{\n"
    text += "    " * (levels + 1) + inner + "\n"
    for level in reversed(range(levels)):
        text += "    " * (level + 1) + "}\n"
    return text


def wrap(inner):
    return "void run_task()\n{\n" + inner + "}\n"


def self_check():
    return cpp_source_scan.check_samples(find_problems, [
        ("depth 3", "", wrap(nested(3)), 0),
        ("depth 4", "", wrap(nested(4)), 2),
        ("lambda counts as a level", "", wrap(nested(3, "run([&] {\n work();\n });")), 2),
        ("plain scope does not count", "", wrap(nested(3, "{\n work();\n }")), 0),
        ("existing deep code edited in place", wrap(nested(5)), wrap(nested(5, "other();")), 0),
        ("existing code gets deeper", wrap(nested(3)), wrap(nested(4)), 2),
    ])


if __name__ == "__main__":
    sys.exit(cpp_source_scan.run_checker("check_nesting_depth", find_problems, self_check, sys.argv[1:]))