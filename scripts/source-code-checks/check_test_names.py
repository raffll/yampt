"""Check unit test names against the naming rule in .kiro/steering/testing.md.

A name is "owner::member, description": the owner is a class (_t suffix) or namespace,
fully qualified with "::"; member is the method or function under test; the description
is a short phrase after ", ". Every test also carries a layer tag: [u], [i], [pbt], or [.real] for\nhidden tests that use real game files and run only on request. Names must also be unique.
Names in awaiting_approval are tests whose rewrite or retirement needs the user's approval (TODO.md
"Test quality" items); they are skipped until then, and listed here as stale once they pass.
The owner and the member must exist in production code: the last owner segment and the member are
identifiers that both occur in at least one common production source file.

Usage:
  py scripts/source-code-checks/check_test_names.py [--out report.txt] [--files-only] [--self-check]

Exit code 0 when every test follows the rule, 1 otherwise.
"""

import argparse
import os
import re
import sys

repo_root = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
test_folders = ("yampt.tests", "yampt.gui.tests")
production_folders = ("yampt.core", "yampt.cli", "yampt.editor", "yampt.qt", "yampt.translator")
source_suffixes = (".hpp", ".cpp", ".h", ".c")
identifier_pattern = re.compile(r"[A-Za-z_~]\w*")
awaiting_approval = (
    "settings_store_t::translation_keys, round-trip",
    "settings_store_t::editor_layout, round-trip",
    "settings_store_t::window_geometry, round-trip",
    "settings_store_t::spell_check, round-trip",
    "gui_test_harness::startup, offscreen harness builds",
)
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


def collect_production_identifiers():
    files_by_identifier = {}
    for folder in production_folders:
        for directory, _, names in os.walk(os.path.join(repo_root, folder)):
            for name in names:
                if not name.endswith(source_suffixes):
                    continue
                path = os.path.join(directory, name)
                with open(path, "r", encoding="utf-8", errors="replace") as handle:
                    text = handle.read()
                for identifier in set(identifier_pattern.findall(text)):
                    files_by_identifier.setdefault(identifier.lstrip("~"), set()).add(path)
    return files_by_identifier


def find_missing_production_names(name, files_by_identifier):
    head = name.split(", ", 1)[0]
    parts = head.split("::")
    if len(parts) < 2:
        return []
    owner = parts[-2]
    member = parts[-1].lstrip("~")
    if member.startswith("operator"):
        member = "operator"
    owner_files = files_by_identifier.get(owner)
    member_files = files_by_identifier.get(member)
    if not owner_files:
        return [f"owner '{owner}' not found in production code"]
    if not member_files:
        return [f"member '{member}' not found in production code"]
    if owner_files.isdisjoint(member_files):
        return [f"member '{member}' not found in any production file that mentions owner '{owner}'"]
    return []


def stale_names_ok(files_by_identifier):
    return {name for name in awaiting_approval if not find_missing_production_names(name, files_by_identifier)}


def self_check():
    files_by_identifier = {"owner_t": {"a.hpp"}, "run": {"a.hpp"}, "other": {"b.hpp"}}
    assert find_missing_production_names("owner_t::run, works", files_by_identifier) == []
    assert "owner" in find_missing_production_names("nobody::run, x", files_by_identifier)[0]
    assert "member" in find_missing_production_names("owner_t::gone, x", files_by_identifier)[0]
    assert "any production file" in find_missing_production_names("owner_t::other, x", files_by_identifier)[0]
    assert find_problems("owner_t::run, x", "[u]") == []
    assert find_problems("run, x", "[u]") != []
    assert find_problems("owner_t::run, x", "") != []
    print("self-check passed")
    return 0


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
    parser.add_argument("--self-check", action="store_true")
    arguments = parser.parse_args()
    if arguments.self_check:
        return self_check()
    files_by_identifier = collect_production_identifiers()

    total = 0
    bad = 0
    seen = {}
    awaiting_seen = set()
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
                if "::" in test_name and not problems:
                    problems = find_missing_production_names(test_name, files_by_identifier)
                if test_name in awaiting_approval:
                    awaiting_seen.add(test_name)
                    problems = [] if problems and not problems[0].startswith("duplicate") else problems
                seen.setdefault(test_name, f"{name}:{line_number}")
                if not problems:
                    continue
                bad += 1
                per_file[name] = per_file.get(name, 0) + 1
                lines.append(f"{name}:{line_number}: \"{test_name}\" {tags}  <- {'; '.join(problems)}")

    for stale_name in awaiting_approval:
        if stale_name in awaiting_seen and stale_name in stale_names_ok(files_by_identifier):
            bad += 1
            lines.append(f"awaiting_approval lists \"{stale_name}\" but it now passes; remove it from the list")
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
