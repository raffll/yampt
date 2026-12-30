"""Check the line limit of C++ files in the staged diff: at most 1000 lines per file.
New and changed code only (.kiro/steering/code-style.md, File Organization): a file over the limit is
reported when it is new or when the change makes it longer; an existing long file that does not grow is left alone.
Usage:
  py scripts/source-code-checks/check_file_length.py [--repo-root DIR] [--self-check]
Exit 0: nothing found. Exit 1: problems printed, one per line as "<path>:1: <problem>".
"""
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import cpp_source_scan

file_line_limit = 1000


def find_problems(old_text, new_text, added_lines):
    new_count = len(new_text.splitlines())
    old_count = len(old_text.splitlines())
    if new_count <= file_line_limit or (old_count > 0 and new_count <= old_count):
        return []
    return [(1, f"file has {new_count} lines (limit {file_line_limit}, before {old_count}); extract a class into its own file")]


def self_check():
    lines = lambda count: "int a;\n" * count
    return cpp_source_scan.check_samples(find_problems, [
        ("new file at the limit", "", lines(1000), 0),
        ("new file over the limit", "", lines(1001), 1),
        ("long file that grows", lines(1200), lines(1201), 1),
        ("long file that shrinks", lines(1200), lines(1199), 0),
        ("long file changed in place", lines(1200), lines(1199) + "int b;\n", 0),
        ("short file grows over the limit", lines(990), lines(1010), 1),
    ])


if __name__ == "__main__":
    sys.exit(cpp_source_scan.run_checker("check_file_length", find_problems, self_check, sys.argv[1:]))