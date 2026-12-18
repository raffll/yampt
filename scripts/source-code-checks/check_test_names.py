"""Check unit test names against the naming rule in .kiro/steering/testing.md.

A name is "owner::member, description": the owner is a class (_t suffix) or namespace,
fully qualified with "::"; member is the method or function under test; the description
is a short phrase after ", ". Every test also carries a layer tag: [u], [i], [pbt], or [.real] for\nhidden tests that use real game files and run only on request. Names must also be unique.

Usage:
  py scripts/source-code-checks/check_test_names.py [--out report.txt] [--files-only]

Exit code 0 when every test follows the rule, 1 otherwise.
"""

import argparse
import os
import re
import sys

repo_root = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
test_folders = ("yampt.tests", "yampt.gui.tests")
test_case_pattern = re.compile(r'\b(TEST_CASE|TEST_CASE_METHOD|SCENARIO)\s*\(\s*"((?:[^"\\]|\\.)*)"\s*(?:,\s*"((?:[^"\\]|\\.)*)")?')
name_pattern = re.compile(r"^[A-Za-z_]\w*(?:::[A-Za-z_]\w*)*::(?:operator\S+|~?[A-Za-z_]\w*), \S.*$")
layer_tags = ("[u]", "[i]", "[pbt]", "[.real]")


def find_problems(name, tags):
    problems = []
    if "::" not in name:
        problems.append("no '::' (needs owner::member)")
    elif not name_pattern.match(name):
        if ", " not in name:
            problems.append("no ', description' after the member")
        else:
            problems.append("owner::member part is malformed")
    if not any(tag in (tags or "") for tag in layer_tags):
        problems.append("missing layer tag [u], [i], [pbt] or [.real]")
    return problems


def scan_file(path):
    with open(path, "r", encoding="utf-8", errors="replace") as handle:
        text = handle.read()
    results = []
    for match in test_case_pattern.finditer(text):
        line_number = text.count("\n", 0, match.start()) + 1
        name = match.group(2)
        tags = match.group(3) or ""
        results.append((line_number, name, tags, find_problems(name, tags)))
    return results


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--out")
    parser.add_argument("--files-only", action="store_true")
    arguments = parser.parse_args()

    total = 0
    bad = 0
    seen = {}
    per_file = {}
    lines = []
    for folder in test_folders:
        source_dir = os.path.join(repo_root, folder, "source")
        if not os.path.isdir(source_dir):
            continue
        for name in sorted(os.listdir(source_dir)):
            if not name.endswith(".cpp"):
                continue
            path = os.path.join(source_dir, name)
            for line_number, test_name, tags, problems in scan_file(path):
                total += 1
                if test_name in seen:
                    problems = problems + [f"duplicate of {seen[test_name]}"]
                seen.setdefault(test_name, f"{name}:{line_number}")
                if not problems:
                    continue
                bad += 1
                per_file[name] = per_file.get(name, 0) + 1
                lines.append(f"{name}:{line_number}: \"{test_name}\" {tags}  <- {'; '.join(problems)}")

    summary = [f"{total} tests, {bad} do not follow the naming rule, in {len(per_file)} files"]
    summary += [f"  {count:4d}  {name}" for name, count in sorted(per_file.items(), key=lambda item: -item[1])]
    output = summary + ([] if arguments.files_only else [""] + lines)
    text = "\n".join(output) + "\n"
    if arguments.out:
        with open(arguments.out, "w", encoding="utf-8") as handle:
            handle.write(text)
    sys.stdout.reconfigure(errors="replace")
    sys.stdout.write("\n".join(summary) + "\n" if arguments.out else text)
    return 0 if bad == 0 else 1


if __name__ == "__main__":
    sys.exit(main())
