"""Check the format of CHANGELOG.md.
Rules: a version heading is "## [XXX]" or "## [number] - date"; its sections are
"### yTranslator", "### yEditor", "### Both Apps" in that order, each at most once; entries are
single lines "- [NEW|CHANGE|FIX|REMOVE] text" in the order NEW, CHANGE, FIX, REMOVE; every
heading has a blank line before and after it; a list has no blank line inside.
Usage:
  py scripts/source-code-checks/check_changelog_format.py [--self-check]
Exit 0: no problems. Exit 1: problems printed, one per line as "CHANGELOG.md:<line>: <problem>".
"""
import os
import re
import sys

repo_root = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
section_names = ("yTranslator", "yEditor", "Both Apps")
tag_names = ("NEW", "CHANGE", "FIX", "REMOVE")
version_pattern = re.compile(r"^## \[(XXX|\d+(\.\d+)*)\]( - \d{4}-\d{2}-\d{2})?$")
entry_pattern = re.compile(r"^- \[([A-Z]+)\] \S")


def check_heading_spacing(lines):
    problems = []
    for index, line in enumerate(lines):
        if not line.startswith("#"):
            continue

        if index > 0 and lines[index - 1] != "":
            problems.append((index + 1, "heading needs a blank line before it"))
        if index + 1 < len(lines) and lines[index + 1] != "":
            problems.append((index + 1, "heading needs a blank line after it"))
    return problems


def check_headings(lines):
    problems = []
    if not lines or lines[0] != "# Changelog":
        problems.append((1, 'first line must be "# Changelog"'))
    for index, line in enumerate(lines):
        if line.startswith("## ") and not version_pattern.match(line):
            problems.append((index + 1, "version heading must be ## [XXX] or ## [number] - YYYY-MM-DD"))
        if line.startswith("### ") and line[4:] not in section_names:
            problems.append((index + 1, "section must be one of: " + ", ".join(section_names)))
    return problems


def check_section_order(lines):
    problems = []
    seen = []
    for index, line in enumerate(lines):
        if line.startswith("## "):
            seen = []
            continue

        if not line.startswith("### ") or line[4:] not in section_names:
            continue

        name = line[4:]
        if name in seen:
            problems.append((index + 1, f"section {name} appears twice in one version"))
        elif seen and section_names.index(name) < section_names.index(seen[-1]):
            problems.append((index + 1, f"section {name} must come before {seen[-1]}"))
        seen.append(name)
    return problems


def check_entries(lines):
    problems = []
    last_rank = -1
    in_section = False
    for index, line in enumerate(lines):
        if line.startswith("#"):
            in_section = line.startswith("### ")
            last_rank = -1
            continue

        if not in_section or line == "":
            continue

        match = entry_pattern.match(line)
        if not match or match.group(1) not in tag_names:
            problems.append((index + 1, "entry must be a single line starting with - [NEW|CHANGE|FIX|REMOVE]"))
            continue

        rank = tag_names.index(match.group(1))
        if rank < last_rank:
            problems.append((index + 1, f"[{match.group(1)}] entry after a later tag; order is NEW, CHANGE, FIX, REMOVE"))
        last_rank = max(last_rank, rank)
    return problems


def check_list_gaps(lines):
    problems = []
    for index in range(1, len(lines) - 1):
        if lines[index] == "" and lines[index - 1].startswith("- ") and lines[index + 1].startswith("- "):
            problems.append((index + 1, "blank line inside a list"))
    return problems


def check_changelog_lines(lines):
    problems = []
    for check in (check_headings, check_heading_spacing, check_section_order, check_entries, check_list_gaps):
        problems.extend(check(lines))
    return sorted(set(problems))


def self_check():
    good = [
        "# Changelog", "", "## [XXX]", "", "### yTranslator", "",
        "- [NEW] a", "- [CHANGE] b", "- [FIX] c", "- [REMOVE] d", "",
        "### Both Apps", "", "- [FIX] e", "",
        "## [0.12] - 2026-01-02", "", "### yEditor", "", "- [NEW] f",
    ]
    expected = {
        "tag order": "after a later tag",
        "unknown tag": "single line",
        "section order": "must come before",
        "section twice": "appears twice",
        "blank in list": "blank line inside a list",
        "no blank before heading": "blank line before",
        "no blank after heading": "blank line after",
        "bad version": "version heading",
        "continuation line": "single line",
    }
    failures = []
    if check_changelog_lines(good):
        failures.append("good sample reported problems: " + str(check_changelog_lines(good)))
    broken = {
        "tag order": good[:6] + ["- [FIX] a", "- [NEW] b"] + good[10:],
        "section order": good[:4] + ["### Both Apps", "", "- [NEW] a", "", "### yTranslator", "", "- [NEW] b"],
        "section twice": good[:4] + ["### yEditor", "", "- [NEW] a", "", "### yEditor", "", "- [NEW] b"],
        "blank in list": good[:6] + ["- [NEW] a", "", "- [NEW] b"],
        "no blank before heading": good[:6] + ["- [NEW] a", "### yEditor", "", "- [NEW] b"],
        "no blank after heading": good[:4] + ["### yEditor", "- [NEW] a"],
        "bad version": good[:2] + ["## [next]"] + good[3:],
        "continuation line": good[:6] + ["- [NEW] a", "  more text"],
        "unknown tag": good[:6] + ["- [FIXED] a"],
    }
    for name, sample in broken.items():
        text = "\n".join(message for _, message in check_changelog_lines(sample))
        if expected[name] not in text:
            failures.append(f"{name}: expected '{expected[name]}', got: {text or 'nothing'}")
    return failures


def main():
    if "--self-check" in sys.argv[1:]:
        failures = self_check()
        for failure in failures:
            print(f"[error] self-check: {failure}")
        print("check_changelog_format self-check: " + ("failed" if failures else "ok"))
        return 1 if failures else 0

    with open(os.path.join(repo_root, "CHANGELOG.md"), encoding="utf-8", newline="") as handle:
        lines = handle.read().splitlines()
    problems = check_changelog_lines(lines)
    for number, message in problems:
        print(f"CHANGELOG.md:{number}: {message}")
    print(f"check_changelog_format: problems={len(problems)}")
    return 1 if problems else 0


if __name__ == "__main__":
    sys.exit(main())
