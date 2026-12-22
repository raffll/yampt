"""Generate the known-failure entries of the guard matrix levels from a matrix run log.

Usage:
    py scripts/matrix-known-failures/generate_guard_known_failures.py <matrix_log.txt>

The log is the output of `yampt.tests.exe "[matrix_guard]"` run with YAMPT_MATRIX_ALL=1, so no
failure line is cut off. The script writes merge_matrix_guard_known_failures.hpp, .cpp and
merge_matrix_guard_known_failures_part_<n>.cpp into yampt.tests/source/merge_matrix, one entry per
failing case. A rule4_record_not_in_guard failure is an existing bug seen through the real merge:
on a whole-record deletion level it belongs to the general deletion bug, on a leveled list level to
the leveled-list removal bug. Every other failure belongs to the guard patch bug.
"""
import os
import re
import sys

FAILURE_PATTERN = re.compile(
    r"^\[matrix\] (?P<record>\S+) (?P<sub>\S+) size=(?P<size>\S+) level=(?P<level>guard_\S+) detail=(?P<detail>.*?) "
    r"row=(?P<row>\S+) pattern=(?P<pattern>\S+) invariant=(?P<invariant>\S+) expected=.* got=.*$"
)
RECORD_NOT_IN_GUARD = "rule4_record_not_in_guard"
LEVEL_CONSTANTS = {
    "guard_field": "guard_field",
    "guard_bit": "guard_bit",
    "guard_deleted_record": "guard_deleted_record",
    "guard_leveled_item": "guard_leveled_item",
    "guard_keyed_entry": "guard_keyed_entry",
    "guard_example": "guard_example",
}
RECORD_NOT_IN_GUARD_REFERENCES = {
    "guard_deleted_record": "merge_matrix_deleted_known_failures::general_deletion_reference",
    "guard_leveled_item": "merge_matrix_known_failures::leveled_removal_reference",
}
GUARD_REFERENCE = "merge_matrix_guard_known_failures::guard_patch_reference"
ENTRIES_PER_PART = 480
OUTPUT_FOLDER = os.path.join("yampt.tests", "source", "merge_matrix")
FILE_PREFIX = "merge_matrix_guard_known_failures"


def parse_failures(log_path):
    failures = []
    seen = set()
    with open(log_path, encoding="utf8", errors="replace") as log_file:
        for line in log_file:
            found = FAILURE_PATTERN.match(line.rstrip())
            if not found:
                continue
            key = tuple(found.groupdict().values())
            if key in seen:
                continue
            seen.add(key)
            failures.append(found.groupdict())
    return failures


def reference_of(failure):
    if failure["invariant"] != RECORD_NOT_IN_GUARD:
        return GUARD_REFERENCE
    reference = RECORD_NOT_IN_GUARD_REFERENCES.get(failure["level"])
    if reference is None:
        sys.exit(f"no reference for {RECORD_NOT_IN_GUARD} on level {failure['level']}, nothing written")
    return reference


def entry_line(failure):
    if failure["level"] not in LEVEL_CONSTANTS:
        sys.exit(f"unknown level {failure['level']}, nothing written")
    if '"' in failure["detail"] or "\\" in failure["detail"]:
        sys.exit(f"detail needs escaping: {failure['detail']}, nothing written")
    payload_size = 0 if failure["size"] == "text" else int(failure["size"])
    return (
        f'\t\t{{ "{failure["record"]}", "{failure["sub"]}", {payload_size}, "{failure["row"]}", "{failure["pattern"]}", '
        f'"{failure["invariant"]}", {reference_of(failure)}, merge_matrix_levels::{LEVEL_CONSTANTS[failure["level"]]}, '
        f'"{failure["detail"]}" }},\n'
    )


def write_text(path, text):
    if not text:
        sys.exit(f"empty output for {path}, nothing written")
    with open(path, "w", encoding="utf8", newline="\n") as output_file:
        output_file.write(text)


def write_part(root, number, lines):
    text = f'#include "merge_matrix/{FILE_PREFIX}.hpp"\n'
    text += '#include "merge_matrix/merge_matrix_deleted_known_failures.hpp"\n'
    text += f"namespace {FILE_PREFIX} {{\n"
    text += f"void append_part_{number}(std::vector<merge_matrix_known_failures::known_failure_t> & entries)\n{{\n"
    text += "\tentries.insert(entries.end(), {\n" + "".join(lines) + "\t});\n}\n"
    text += f"}} // namespace {FILE_PREFIX}\n"
    write_text(os.path.join(root, OUTPUT_FOLDER, f"{FILE_PREFIX}_part_{number}.cpp"), text)


def write_header(root, part_count):
    text = "#pragma once\n#include \"merge_matrix/merge_matrix_known_failures.hpp\"\n#include <string_view>\n#include <vector>\n"
    text += f"namespace {FILE_PREFIX} {{\n"
    text += (
        'constexpr std::string_view guard_patch_reference = '
        '"the guard patch drops the versions before the guard and compares whole records";\n'
    )
    for number in range(1, part_count + 1):
        text += f"void append_part_{number}(std::vector<merge_matrix_known_failures::known_failure_t> & entries);\n"
    text += "void append_all(std::vector<merge_matrix_known_failures::known_failure_t> & entries);\n"
    text += f"}} // namespace {FILE_PREFIX}\n"
    write_text(os.path.join(root, OUTPUT_FOLDER, f"{FILE_PREFIX}.hpp"), text)
    source = f'#include "merge_matrix/{FILE_PREFIX}.hpp"\nnamespace {FILE_PREFIX} {{\n'
    source += "void append_all(std::vector<merge_matrix_known_failures::known_failure_t> & entries)\n{\n"
    for number in range(1, part_count + 1):
        source += f"\tappend_part_{number}(entries);\n"
    source += f"}}\n}} // namespace {FILE_PREFIX}\n"
    write_text(os.path.join(root, OUTPUT_FOLDER, f"{FILE_PREFIX}.cpp"), source)


def main():
    if len(sys.argv) != 2:
        sys.exit("usage: generate_guard_known_failures.py <matrix_log.txt>")
    root = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
    failures = parse_failures(sys.argv[1])
    if not failures:
        sys.exit("no guard matrix failures found in the log, nothing written")
    lines = [entry_line(failure) for failure in failures]
    parts = [lines[start:start + ENTRIES_PER_PART] for start in range(0, len(lines), ENTRIES_PER_PART)]
    for number, part in enumerate(parts, 1):
        write_part(root, number, part)
    write_header(root, len(parts))
    guard_count = sum(1 for failure in failures if reference_of(failure) == GUARD_REFERENCE)
    print(f"entries={len(lines)} guard={guard_count} existing_bugs={len(lines) - guard_count} parts={len(parts)}")


if __name__ == "__main__":
    main()
