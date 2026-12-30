"""Check the argument count of functions in the staged C++ diff: at most 2 arguments per function definition.
Skipped: functions marked override (their signature comes from a base class, for example a Qt event) and
macros such as TEST_CASE. A declaration without a body is not read; its definition is.
New and changed code only (.kiro/steering/code-style.md, File Organization): a touched definition over the limit is
reported when it is new or has more arguments than an earlier function of the same name; existing ones are left alone.
Usage:
  py scripts/source-code-checks/check_argument_count.py [--repo-root DIR] [--self-check]
Exit 0: nothing found. Exit 1: problems printed, one per line as "<path>:<line>: <problem>".
"""
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import cpp_source_scan

argument_limit = 2


def find_problems(old_text, new_text, added_lines):
    old_scan = cpp_source_scan.analyze(old_text)
    new_scan = cpp_source_scan.analyze(new_text)
    problems = []
    for function in new_scan.functions:
        count = len(function.params)
        if count <= argument_limit or cpp_source_scan.is_override(function) or cpp_source_scan.is_macro_name(function):
            continue
        if not cpp_source_scan.touches(function, added_lines):
            continue
        earlier = [len(old.params) for old in old_scan.functions if old.name == function.name]
        if any(before >= count for before in earlier):
            continue
        problems.append((function.first_line, f"{function.name} has {count} arguments (limit {argument_limit}); pass a struct"))
    return problems


def self_check():
    function = lambda name, params: f"void {name}({params})\n{{\n    call_it();\n}}\n"
    return cpp_source_scan.check_samples(find_problems, [
        ("no arguments", "", function("run_task", ""), 0),
        ("void arguments", "", function("run_task", "void"), 0),
        ("two arguments", "", function("run_task", "int first_value, int second_value"), 0),
        ("three arguments", "", function("run_task", "int first_value, int second_value, int third_value"), 1),
        ("template arguments are one argument", "", function("run_task", "std::map<int, int> pair_map, int other_value"), 0),
        ("default value call is one argument", "", function("run_task", "int count = compute(1, 2, 3)"), 0),
        ("existing function with three arguments", function("run_task", "int a1, int b1, int c1"),
         function("run_task", "int a1, int b1, int c1") + "int tail_value;\n", 0),
        ("existing function gains an argument", function("run_task", "int a1, int b1"), function("run_task", "int a1, int b1, int c1"), 1),
        ("existing function loses an argument", function("run_task", "int a1, int b1, int c1, int d1"),
         function("run_task", "int a1, int b1, int c1"), 0),
        ("override is skipped", "", "void view_t::paintEvent(int a1, int b1, int c1) override\n{\n    call_it();\n}\n", 0),
    ])


if __name__ == "__main__":
    sys.exit(cpp_source_scan.run_checker("check_argument_count", find_problems, self_check, sys.argv[1:]))