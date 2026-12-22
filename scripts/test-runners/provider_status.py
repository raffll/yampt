"""Status file of the live translation test suite (library for run_translation_provider_tests.py).
docs/dev/reference/translation-provider-status.md holds one table row per target (every provider and every local
model), a table of issues and a "Known behavior" section per provider and per issue. After a live run the runner replaces only the row of the target it
ran (a new target gets a row in its place); every other row and all prose stay byte-identical in content. A write is
refused when the file cannot be read, when the result is empty or shorter than the input minus the replaced row, or
when any other row or line would change. A skipped run is not a live run: it updates only the Key column.
The issues table is read, never written: a run whose failed checks all match open issues of the target is
PASSED_WITH_ISSUES, any failed check that matches no issue makes it FAILED (a check matches only by its section and
its exact problem text). Only the user adds or closes an issue.
No key, no error body holding a key and no local path is ever written.
"""
import datetime
import os
import re
import xml.etree.ElementTree as element_tree
import translation_targets
status_file = os.path.join(translation_targets.repo_root, "docs", "dev", "reference", "translation-provider-status.md")
columns = ["Target", "Key variable", "Key", "Models", "Last live run", "Result", "Behavior summary"]
issue_columns = ["Issue", "Target", "Check", "Description", "First seen", "Status"]
never_run = "never"
not_run = "NOT RUN"
skipped_name = "SKIPPED"
failed_name = "FAILED"
passed_with_issues = "PASSED_WITH_ISSUES"
issue_open = "open"
check_separator = "; "
unreadable_tags = {"Exception", "FatalErrorCondition", "Failure"}
summary_limit = 300
kind_order = {"provider": 0, "model": 1}
path_pattern = re.compile(r"[A-Za-z]:\\[^\s\"']*")
token_pattern = re.compile(r"sk-[\w*.-]+|[A-Za-z0-9_*-]{24,}")
error_pattern = re.compile(r'\{ "(.*?)" \}', re.DOTALL)
failed_section_pattern = re.compile(r"^\s*(.+?): FAILED \((.*)\)$")
problem_list_pattern = re.compile(r'\{ "(.*)" \}', re.DOTALL)
def target_name(target):
    return f"{target.kind} {target.identifier}"
def split_cells(line):
    return [cell.strip() for cell in line.strip().strip("|").split("|")]
def is_table_line(line):
    return line.startswith("|")
def find_table(lines, header=columns):
    """(first, last_exclusive) of the table with this header: the lines that start with | from the header on."""
    first = next((index for index, line in enumerate(lines) if split_cells(line) == header and is_table_line(line)), None)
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
def behavior_summary(status_name, sections, output_text, issue_ids):
    if status_name == "PASSED":
        return "all checks passed"
    messages = error_messages(output_text)
    parts = ["issues: " + ", ".join(issue_ids)] if issue_ids else []
    if failed_sections(sections):
        parts.append("failed: " + ", ".join(failed_sections(sections)))
    parts.extend(messages)
    return "; ".join(parts) or "failed, no error text in the output"
def live_row(target, outcome, env_values):
    """The row of a live run: outcome is (status_name, sections, output_text, secrets, date text, matched issue ids)."""
    status_name, sections, output_text, secrets, run_date, issue_ids = outcome
    row = base_row(target, env_values)
    summary = sanitize(behavior_summary(status_name, sections, output_text, issue_ids), secrets)
    row[4:] = [run_date, status_name, summary[:summary_limit]]
    return row
def skipped_row(target, old_cells, env_values):
    """A skipped run sends nothing: only the Key column (and the model list) follow the current state."""
    if old_cells is None:
        return base_row(target, env_values)
    current = base_row(target, env_values)
    return current[:4] + old_cells[4:]
def parse_issues(text):
    """The rows of the issues table as dictionaries with the issue_columns as keys; None when there is no issues table."""
    lines = text.splitlines()
    bounds = find_table(lines, issue_columns)
    if bounds is None:
        return None
    first, last = bounds
    return [dict(zip(issue_columns, split_cells(line))) for line in lines[first + 2:last]]
def failed_checks(xml_text):
    """The failed checks of a Catch2 XML report as (innermost section name, problem text) pairs: one pair per problem
    of a failed check that lists problems, else one pair with the expression. None when the report is not readable, holds
    an exception or a fatal error, or the failed checks do not add up to the failure count of the test cases."""
    try:
        root = element_tree.fromstring(xml_text)
    except element_tree.ParseError:
        return None
    if any(element.tag in unreadable_tags for element in root.iter()):
        return None
    checks, expressions, counted = [], 0, 0
    for test_case in root.iter("TestCase"):
        results = test_case.find("OverallResults")
        if results is None:
            return None
        counted += int(results.get("failures", "0"))
        expressions += collect_checks(test_case, test_case.get("name"), checks)
    return checks if expressions == counted else None
def collect_checks(parent, section_name, checks):
    """Appends the failed checks under parent to checks; returns how many failed expressions it saw."""
    seen = 0
    for child in parent:
        if child.tag == "Section":
            seen += collect_checks(child, child.get("name"), checks)
        if child.tag == "Expression" and child.get("success") == "false":
            checks.extend(expression_checks(child, section_name))
            seen += 1
    return seen
def expression_checks(expression, section_name):
    for info in expression.findall("Info"):
        match = problem_list_pattern.fullmatch((info.text or "").strip())
        if match:
            return [(section_name, problem) for problem in match.group(1).split('", "')]
    return [(section_name, " ".join(expression.findtext("Original", "").split()))]
def check_text(check):
    return f"{check[0]}: {check[1]}"
def issue_verdict(target, xml_text, status_text):
    """(result name, matched issue ids) of a run that failed: PASSED_WITH_ISSUES when every failed check matches an open
    issue of the target, else FAILED. A report that cannot be read, a status file with no issues table and a run with no
    failed check are FAILED."""
    issues = parse_issues(status_text)
    checks = failed_checks(xml_text) if xml_text is not None else None
    if not checks or issues is None:
        return failed_name, []
    open_issues = [issue for issue in issues if issue["Target"] == target_name(target) and issue["Status"] == issue_open]
    matched = []
    for check in checks:
        ids = [issue["Issue"] for issue in open_issues if check_text(check) in issue["Check"].split(check_separator)]
        if not ids:
            return failed_name, []
        matched.extend(identifier for identifier in ids if identifier not in matched)
    return passed_with_issues, matched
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
    issues = parse_issues(text)
    if issues is None:
        return missing + ["the issues table"]
    names = {target_name(target) for target in targets}
    for issue in issues:
        if issue["Target"] not in names:
            missing.append(f"target of issue {issue['Issue']}")
        if issue["Status"] != issue_open:
            missing.append(f"open status of issue {issue['Issue']}")
        if f"issue {issue['Issue']}" not in headings:
            missing.append(f"Known behavior of issue {issue['Issue']}")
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
    outcome = ("FAILED", ["  s: FAILED (passed=1, failed=2)"], 'x { "request failed: C:\\tmp\\a sk-abcdef123456 | zz" }', ["zz"], "2030-01-02", [])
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
def sample_report(failures):
    """A Catch2 XML report with one section "morrowind strings" and one failed check per entry of failures, each entry
    a list of problem texts."""
    checks = "".join('<Expression success="false" type="CHECK"><Original>problems.empty()</Original><Info>source := "x"</Info>'
                     '<Info>{ "' + '", "'.join(problems) + '" }</Info></Expression>' for problems in failures)
    counts = f'<OverallResults successes="15" failures="{len(failures)}"/>'
    return ('<Catch2TestRun><TestCase name="case"><Section name="deepl"><Section name="morrowind strings">'
            + checks + counts + '</Section>' + counts + '</Section>' + counts + '</TestCase></Catch2TestRun>')
def verdict_problems(text):
    problems = []
    target = translation_targets.target_t("provider", "deepl", "YAMPT_KEY_DEEPL")
    lost_one, lost_two = "placeholder lost: @comberry brandy#", "placeholder lost: @Tribunal Temple#"
    cases = [("two recorded problems of one check", [[lost_one, lost_two]], (passed_with_issues, ["deepl_marker_loss"])),
             ("two recorded checks", [[lost_one], [lost_two]], (passed_with_issues, ["deepl_marker_loss"])),
             ("an unrecorded string", [[lost_one, "placeholder lost: @Vivec#"]], (failed_name, [])),
             ("a recorded and an unrecorded check", [[lost_one], ["request failed: x"]], (failed_name, [])),
             ("no failed check", [], (failed_name, []))]
    for name, failures, expected in cases:
        report = sample_report(failures)
        verdict = issue_verdict(target, report, text)
        if verdict != expected:
            problems.append(f"verdict for {name} is {verdict}")
    other = translation_targets.target_t("provider", "google", "YAMPT_KEY_GOOGLE")
    if issue_verdict(other, sample_report([[lost_one]]), text) != (failed_name, []):
        problems.append("an issue of another target matched")
    if issue_verdict(target, sample_report([[lost_one]]).replace('failures="1"', 'failures="2"'), text) != (failed_name, []):
        problems.append("a failure count that does not add up was accepted")
    if issue_verdict(target, sample_report([[lost_one]]).replace("<Section", "<Exception/><Section", 1), text) != (failed_name, []):
        problems.append("an exception in the report was accepted")
    if issue_verdict(target, "not xml", text) != (failed_name, []) or issue_verdict(target, None, text) != (failed_name, []):
        problems.append("an unreadable report was not FAILED")
    if issue_verdict(target, sample_report([[lost_one]]), "# no table\n") != (failed_name, []):
        problems.append("a status file without issues was accepted")
    return problems
def self_check_problems():
    problems = update_problems()
    try:
        text = read_status_file(status_file)
    except OSError:
        return problems + ["the status file cannot be read"]
    problems.extend(f"status file has no entry: {name}" for name in missing_rows(translation_targets.all_targets("Debug"), text))
    return problems + verdict_problems(text)
