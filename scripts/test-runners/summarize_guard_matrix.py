"""Group the guard matrix failures of one yampt.tests run by guard rule.

Usage:
  py scripts/test-runners/summarize_guard_matrix.py <test_output.log> <failures.md>

Run the tests with YAMPT_MATRIX_ALL=1 so that no failure line is cut off:
  yampt.tests.exe "[matrix_guard]" > test_output.log
"""
import os
import re
import sys
from collections import defaultdict

failure_pattern = re.compile(
    r"^\[matrix\] (?P<unit>.*?) level=(?P<level>\S+) detail=(?P<detail>.*?) row=(?P<row>\S+) "
    r"pattern=(?P<pattern>\S+) invariant=(?P<rule>\S+) expected=(?P<expected>.*?) got=(?P<actual>.*)$"
)
summary_pattern = re.compile(r"^(?P<record>\S+) level=(?P<level>\S+) \[matrix\] total=(?P<total>\d+) failed=(?P<failed>\d+)")
value_levels = {"guard_field", "guard_bit"}
example_level = "guard_example"


def kind_of(level):
    if level == example_level:
        return "fixed example"
    if level in value_levels:
        return "fields and flag bits"
    return "presence (Decision 3: whole records and list entries)"


def read_lines(path):
    with open(path, encoding="utf-8", errors="replace") as handle:
        return [line.rstrip("\n") for line in handle]


def parse(lines):
    failures = []
    totals = defaultdict(int)
    for line in lines:
        match = failure_pattern.match(line)
        if match:
            failures.append(match.groupdict())
            continue
        summary = summary_pattern.match(line)
        if summary:
            totals[(summary["record"], summary["level"])] += int(summary["total"])
    return failures, totals


def unit_record_type(unit):
    return unit.split(" ")[0]


guard_position_pattern = re.compile(r"guard=(?P<position>\d+)")
shape_limit = 12


def shape_of(member):
    match = guard_position_pattern.search(member["detail"])
    position = match["position"] if match else "-"
    return f"guard={position} {member['pattern']} expected={member['expected']} got={member['actual']}"


def render_shapes(members):
    counts = defaultdict(int)
    for member in members:
        counts[shape_of(member)] += 1
    ordered = sorted(counts.items(), key=lambda pair: (-pair[1], pair[0]))
    lines = ["- most common shapes (count, guard position, pattern, expected, got):"]
    lines.extend(f"  - {count} x {shape}" for shape, count in ordered[:shape_limit])
    if len(ordered) > shape_limit:
        lines.append(f"  - {len(ordered) - shape_limit} more shapes")
    return lines


def render_group(key, members):
    rule, kind = key
    records = sorted({unit_record_type(member["unit"]) for member in members})
    levels = sorted({member["level"] for member in members})
    rows = sorted({member["row"] for member in members})
    sample = members[0]
    lines = [f"## {rule} - {kind}", ""]
    lines.append(f"- record types: {', '.join(records)}")
    lines.append(f"- levels: {', '.join(levels)}")
    lines.append(f"- truth rows: {', '.join(rows)}")
    lines.append(f"- failing cases: {len(members)}")
    lines.append(
        f"- example: {sample['unit']} level={sample['level']} {sample['detail']} pattern={sample['pattern']} "
        f"expected={sample['expected']} got={sample['actual']}"
    )
    lines.extend(render_shapes(members))
    lines.append("")
    return lines


def main():
    if len(sys.argv) != 3:
        print(__doc__)
        return 2
    log_path, report_path = sys.argv[1], sys.argv[2]
    failures, totals = parse(read_lines(log_path))
    if not failures:
        print("no failure lines found; nothing written")
        return 1
    groups = defaultdict(list)
    for failure in failures:
        groups[(failure["rule"], kind_of(failure["level"]))].append(failure)
    total_cases = sum(totals.values())
    lines = ["# Guard matrix failures", ""]
    lines.append(f"Run cases: {total_cases}, failing cases: {len(failures)}, groups: {len(groups)}")
    lines.append("")
    for key in sorted(groups):
        lines.extend(render_group(key, groups[key]))
    os.makedirs(os.path.dirname(report_path), exist_ok=True)
    with open(report_path, "w", encoding="utf-8") as handle:
        handle.write("\n".join(lines))
    print(f"groups={len(groups)} failures={len(failures)} cases={total_cases}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
