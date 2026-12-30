"""Check the length of functions in the staged C++ diff: at most 50 lines per function.
A function is counted from the line of its opening brace to the line of its closing brace.
New and changed code only (.kiro/steering/code-style.md, File Organization): a touched function over the limit is
reported when it is new or longer than before; an existing long function that does not grow is left alone.
Usage:
  py scripts/source-code-checks/check_function_length.py [--repo-root DIR] [--self-check]
Exit 0: nothing found. Exit 1: problems printed, one per line as "<path>:<line>: <problem>".
"""
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import cpp_source_scan

function_line_limit = 50


def function_length(function):
    return function.end_line - function.open_line + 1


def find_problems(old_text, new_text, added_lines):
    new_scan = cpp_source_scan.analyze(new_text)
    pairs = cpp_source_scan.pair_functions(cpp_source_scan.analyze(old_text), new_scan)
    problems = []
    for function, old in pairs:
        length = function_length(function)
        if length <= function_line_limit or not cpp_source_scan.touches(function, added_lines):
            continue
        if old is not None and length <= function_length(old):
            continue
        before = "new" if old is None else f"before {function_length(old)}"
        problems.append((function.first_line, f"{function.name} has {length} lines (limit {function_line_limit}, {before}); extract what you change"))
    return problems


def body(count):
    return "".join(f"    call_{index}();\n" for index in range(count))


def function_text(name, inner_lines):
    return f"void {name}()\n{{\n{body(inner_lines)}}}\n"


def self_check():
    return cpp_source_scan.check_samples(find_problems, [
        ("new function at the limit", "", function_text("run_task", 48), 0),
        ("new function over the limit", "", function_text("run_task", 49), 1),
        ("long function that grows", function_text("run_task", 60), function_text("run_task", 61), 1),
        ("long function edited in place", function_text("run_task", 60), function_text("run_task", 60).replace("call_3", "call_x"), 0),
        ("long function that shrinks", function_text("run_task", 60), function_text("run_task", 55), 0),
        ("short function grows over the limit", function_text("run_task", 40), function_text("run_task", 52), 1),
        ("untouched long function", function_text("run_task", 60) + "int one;\n", function_text("run_task", 60) + "int two;\n", 0),
    ])


if __name__ == "__main__":
    sys.exit(cpp_source_scan.run_checker("check_function_length", find_problems, self_check, sys.argv[1:]))