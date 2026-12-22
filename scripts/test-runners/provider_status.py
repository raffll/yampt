"""Status file of the live translation test suite (library for run_translation_provider_tests.py).
docs/dev/reference/translation-provider-status.md holds one table row per target (every provider and every local
model) and a "Known behavior" section per provider. After a live run the runner replaces only the row of the target it
ran (a new target gets a row in its place); every other row and all prose stay byte-identical in content. A write is
refused when the file cannot be read, when the result is empty or shorter than the input minus the replaced row, or
when any other row or line would change. A skipped run is not a live run: it updates only the Key column.
No key, no error body holding a key and no local path is ever written.
"""
import datetime
import os
import re
import translation_targets
status_file = os.path.join(translation_targets.repo_root, "docs", "dev", "reference", "translation-provider-status.md")
columns = ["Target", "Key variable", "Key", "Models", "Last live run", "Result", "Behavior summary"]
never_run = "never"
not_run = "NOT RUN"
skipped_name = "SKIPPED"
summary_limit = 300
kind_order = {"provider": 0, "model": 1}
path_pattern = re.compile(r"[A-Za-z]:\\[^\s\"']*")
token_pattern = re.compile(r"sk-[\w*.-]+|[A-Za-z0-9_*-]{24,}")
error_pattern = re.compile(r'\{ "(.*?)" \}', re.DOTALL)
failed_section_pattern = re.compile(r"^\s*(.+?): FAILED \((.*)\)$")
def target_name(target):
    return f"{target.kind} {target.identifier}"
def split_cells(line):
    return [cell.strip() for cell in line.strip().strip("|").split("|")]
def is_table_line(line):
    return line.startswith("|")
def find_table(lines):
    """(first, last_exclusive) of the status table: the lines that start with | from the header on."""
    first = next((index for index, line in enumerate(lines) if split_cells(line) == columns and is_table_line(line)), None)
    if first is None:
        return None
    last = first
    while last < len(lines) and is_table_line(lines[last]):
        last += 1
    return first, last
def parse_document(text):
    """(lines before the table, rows as cell lists, lines after the table); None when there is no table."""
    lines = text.splitlines()
    bounds = find_table(lines)
    if bounds is None:
        return None
    first, last = bounds
    rows = [split_cells(line) for line in lines[first + 2:last]]
    return lines[:first], rows, lines[last:]
def aligned_table(rows):
    widths = [max(len(cells[index]) for cells in [columns] + rows) for index in range(len(columns))]
    def line(cells):
        return "| " + " | ".join(cell.ljust(width) for cell, width in zip(cells, widths)) + " |"
    separator = "|" + "|".join("-" * (width + 2) for width in widths) + "|"
    return [line(columns), separator] + [line(cells) for cells in rows]
def row_sort_key(cells):
    kind, identifier = cells[0].split(" ", 1)
    return kind_order[kind], identifier
def replace_or_insert(rows, new_row):
    """The rows with the row of the same target replaced, or the new row inserted in sorted place."""
    for index, cells in enumerate(rows):
        if cells[0] == new_row[0]:
            return rows[:index] + [new_row] + rows[index + 1:]
    position = next((index for index, cells in enumerate(rows) if row_sort_key(cells) > row_sort_key(new_row)), len(rows))
    return rows[:position] + [new_row] + rows[position:]
def find_row(rows, name):
    return next((cells for cells in rows if cells[0] == name), None)
def sanitize(text, secrets):
    """One table cell: keys masked, local paths and key-like tokens removed, no pipe."""
    text = translation_targets.mask(text, secrets)
    text = path_pattern.sub("<path>", text)
    text = token_pattern.sub(translation_targets.mask_text, text)
    return " ".join(text.replace("|", "/").split())
def key_state(target, env_values):
    if not target.key_variable:
        return "not needed"
    return "present" if translation_targets.key_present(target.key_variable, env_values) else "missing"
def base_row(target, env_values):
    return [target_name(target), target.key_variable or "none", key_state(target, env_values),
            ", ".join(target.models) or "none", never_run, not_run, "no live run yet"]
def error_messages(output_text):
    messages = []
    for found in error_pattern.findall(output_text):
        message = " ".join(found.split())
        if message not in messages:
            messages.append(message)
    return messages
def failed_sections(sections):
    found = []
    for line in sections:
        match = failed_section_pattern.match(line)
        if match:
            found.append(f"{match.group(1)} ({match.group(2)})")
    return found
def behavior_summary(status_name, sections, output_text):
    if status_name == "PASSED":
        return "all checks passed"
    messages = error_messages(output_text)
    parts = ["failed: " + ", ".join(failed_sections(sections))] if failed_sections(sections) else []
    parts.extend(messages)
    return "; ".join(parts) or "failed, no error text in the output"
def live_row(target, outcome, env_values):
    """The row of a live run: outcome is (status_name, sections, output_text, secrets, date text)."""
    status_name, sections, output_text, secrets, run_date = outcome
    row = base_row(target, env_values)
    summary = sanitize(behavior_summary(status_name, sections, output_text), secrets)
    row[4:] = [run_date, status_name, summary[:summary_limit]]
    return row
def skipped_row(target, old_cells, env_values):
    """A skipped run sends nothing: only the Key column (and the model list) follow the current state."""
    if old_cells is None:
        return base_row(target, env_values)
    current = base_row(target, env_values)
    return current[:4] + old_cells[4:]
def squeezed(text):
    return "".join(text.split())
def write_problem(old_text, new_text, row_name):
    """None when the new text may replace the old one, else the reason it must not."""
    old_parts, new_parts = parse_document(old_text), parse_document(new_text)
    if not new_text.strip() or new_parts is None:
        return "the result is empty or has no table"
    old_other = [cells for cells in old_parts[1] if cells[0] != row_name]
    new_other = [cells for cells in new_parts[1] if cells[0] != row_name]
    if old_parts[0] != new_parts[0] or old_parts[2] != new_parts[2] or old_other != new_other:
        return "a row or a line other than the target row would change"
    old_row = "".join("".join(cells) for cells in old_parts[1] if cells[0] == row_name)
    if len(squeezed(new_text)) < len(squeezed(old_text)) - len(squeezed(old_row)):
        return "the result is shorter than the input minus the replaced row"
    return None
def read_status_file(path):
    with open(path, encoding="utf-8", newline="") as handle:
        return handle.read()
def new_status_text(old_text, row):
    """The document with the row replaced or inserted; the table is re-aligned, the rest is untouched."""
    parts = parse_document(old_text)
    before, rows, after = parts
    lines = before + aligned_table(replace_or_insert(rows, row)) + after
    end_of_line = "\r\n" if "\r\n" in old_text else "\n"
    return end_of_line.join(lines) + (end_of_line if old_text.endswith("\n") else "")
def update_status(target, outcome, env_values, path=status_file):
    """Update the row of the target; returns a message line. The file is left alone on any problem."""
    status_name = outcome[0]
    try:
        old_text = read_status_file(path)
    except OSError as problem:
        return f"[error] status file not updated: cannot read it ({problem.strerror})"
    if parse_document(old_text) is None:
        return "[error] status file not updated: the file has no status table"
    old_cells = find_row(parse_document(old_text)[1], target_name(target))
    if status_name == skipped_name:
        row = skipped_row(target, old_cells, env_values)
    else:
        row = live_row(target, outcome, env_values)
    new_text = new_status_text(old_text, row)
    reason = write_problem(old_text, new_text, target_name(target))
    if reason:
        return f"[error] status file not updated: {reason}"
    with open(path, "w", encoding="utf-8", newline="") as handle:
        handle.write(new_text)
    return f"status file: row {target_name(target)} updated ({status_name})"
def today_text():
    return datetime.date.today().isoformat()
def missing_rows(targets, text):
    """Names of the enumerated targets that have no row, and of the providers that have no Known behavior heading."""
    parts = parse_document(text)
    if parts is None:
        return ["the status table"]
    names = {cells[0] for cells in parts[1]}
    missing = [target_name(target) for target in targets if target_name(target) not in names]
    headings = {line[4:].strip() for line in text.splitlines() if line.startswith("### ")}
    missing.extend(f"Known behavior of {target.identifier}" for target in targets
                   if target.kind == "provider" and target.identifier not in headings)
    return missing
def synthetic_document():
    first = base_row(translation_targets.target_t("provider", "alpha", "YAMPT_KEY_ALPHA", ["m1"]), {})
    second = base_row(translation_targets.target_t("provider", "omega"), {})
    lines = ["# Title", ""] + aligned_table([first, second]) + ["", "### alpha", "text"]
    return "\n".join(lines) + "\n"
def update_problems():
    problems = []
    text = synthetic_document()
    target = translation_targets.target_t("provider", "beta", "YAMPT_KEY_BETA")
    outcome = ("FAILED", ["  s: FAILED (passed=1, failed=2)"], 'x { "request failed: C:\\tmp\\a sk-abcdef123456 | zz" }', ["zz"], "2030-01-02")
    new_text = new_status_text(text, live_row(target, outcome, {"YAMPT_KEY_BETA": "zz"}))
    names = [cells[0] for cells in parse_document(new_text)[1]]
    row = find_row(parse_document(new_text)[1], "provider beta")
    if names != ["provider alpha", "provider beta", "provider omega"]:
        problems.append(f"new row sorted as {names}")
    if row is None or any(word in row[6] for word in ("zz", "sk-", "C:\\", "|")) or row[4:6] != ["2030-01-02", "FAILED"]:
        problems.append(f"live row is {row}")
    if write_problem(text, new_text, "provider beta") is not None or write_problem(text, "", "provider beta") is None:
        problems.append("write check wrong for a good and an empty result")
    if write_problem(text, new_text.replace("m1", "m2"), "provider beta") is None:
        problems.append("a changed other row was accepted")
    skipped = skipped_row(target, row, {})
    if skipped[4:] != row[4:] or skipped[2] != "missing":
        problems.append(f"skipped row is {skipped}")
    return problems
def self_check_problems():
    problems = update_problems()
    try:
        text = read_status_file(status_file)
    except OSError:
        return problems + ["the status file cannot be read"]
    problems.extend(f"status file has no entry: {name}" for name in missing_rows(translation_targets.all_targets("Debug"), text))
    return problems
