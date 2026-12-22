"""Generate the known-failure entries of the deleted_record matrix level from a matrix run log.

Usage:
    py scripts/matrix-known-failures/generate_deleted_known_failures.py <matrix_log.txt>

The log is the output of `yampt.tests.exe "[matrix_deleted]"`. The script writes
merge_matrix_deleted_known_failures.hpp and merge_matrix_deleted_known_failures_part_<n>.cpp
into yampt.tests/source/merge_matrix. A failure of a leveled record (LEVC, LEVI) whose rule is
winner_deletes belongs to the leveled-list merge bug, every other failure to the general merge bug.
"""
import os
import re
import sys

FAILURE_PATTERN = re.compile(
    r"\[matrix\] (\S+) (\S+) size=(\S+) level=deleted_record detail=(rule=(\S+) states=\S+) "
    r"row=(\S+) pattern=(\S+) invariant=(\S+) expected=\S+ got=\S+$"
)
LEVELED_TYPES = ("LEVC", "LEVI")
LEVELED_RULE = "winner_deletes"
ENTRIES_PER_PART = 480
OUTPUT_FOLDER = "yampt.tests/source/merge_matrix"
FILE_PREFIX = "merge_matrix_deleted_known_failures"


def parse_failures(log_path):
    failures = []
    with open(log_path, encoding="utf8", errors="replace") as log_file:
        for line in log_file:
            found = FAILURE_PATTERN.match(line.rstrip())
            if found:
                failures.append(found.groups())
    return failures


def entry_line(failure):
    record_type, sub_type, size, detail, rule, row, pattern, invariant = failure
    payload_size = 0 if size == "text" else int(size)
    reference = "leveled_deletion_reference" if record_type in LEVELED_TYPES and rule == LEVELED_RULE else "general_deletion_reference"
    return (
        f'\t\t{{ "{record_type}", "{sub_type}", {payload_size}, "{row}", "{pattern}", "{invariant}", '
        f'merge_matrix_deleted_known_failures::{reference}, merge_matrix_levels::deleted_record, "{detail}" }},\n'
    )


def write_part(root, number, lines):
    path = os.path.join(root, OUTPUT_FOLDER, f"{FILE_PREFIX}_part_{number}.cpp")
    text = f'#include "merge_matrix/{FILE_PREFIX}.hpp"\n'
    text += f"namespace {FILE_PREFIX} {{\n"
    text += f"void append_part_{number}(std::vector<merge_matrix_known_failures::known_failure_t> & entries)\n{{\n"
    text += "\tentries.insert(entries.end(), {\n" + "".join(lines) + "\t});\n}\n"
    text += f"}} // namespace {FILE_PREFIX}\n"
    with open(path, "w", encoding="utf8", newline="\n") as part_file:
        part_file.write(text)


def write_header(root, part_count):
    path = os.path.join(root, OUTPUT_FOLDER, f"{FILE_PREFIX}.hpp")
    text = "#pragma once\n#include \"merge_matrix/merge_matrix_known_failures.hpp\"\n#include <string_view>\n#include <vector>\n"
    text += f"namespace {FILE_PREFIX} {{\n"
    text += 'constexpr std::string_view general_deletion_reference = "whole-record deletion is not one presence unit in the general merge";\n'
    text += 'constexpr std::string_view leveled_deletion_reference = "the leveled-list merge ignores whole-record deletion";\n'
    for number in range(1, part_count + 1):
        text += f"void append_part_{number}(std::vector<merge_matrix_known_failures::known_failure_t> & entries);\n"
    text += "void append_all(std::vector<merge_matrix_known_failures::known_failure_t> & entries);\n"
    text += f"}} // namespace {FILE_PREFIX}\n"
    with open(path, "w", encoding="utf8", newline="\n") as header_file:
        header_file.write(text)
    source = f'#include "merge_matrix/{FILE_PREFIX}.hpp"\nnamespace {FILE_PREFIX} {{\n'
    source += "void append_all(std::vector<merge_matrix_known_failures::known_failure_t> & entries)\n{\n"
    for number in range(1, part_count + 1):
        source += f"\tappend_part_{number}(entries);\n"
    source += f"}}\n}} // namespace {FILE_PREFIX}\n"
    with open(path.replace(".hpp", ".cpp"), "w", encoding="utf8", newline="\n") as source_file:
        source_file.write(source)


def main():
    if len(sys.argv) != 2:
        sys.exit("usage: generate_deleted_known_failures.py <matrix_log.txt>")
    root = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
    failures = parse_failures(sys.argv[1])
    if not failures:
        sys.exit("no deleted_record failures found in the log, nothing written")
    lines = [entry_line(failure) for failure in failures]
    parts = [lines[start:start + ENTRIES_PER_PART] for start in range(0, len(lines), ENTRIES_PER_PART)]
    for number, part in enumerate(parts, 1):
        write_part(root, number, part)
    write_header(root, len(parts))
    print(f"entries={len(lines)} parts={len(parts)}")


if __name__ == "__main__":
    main()
