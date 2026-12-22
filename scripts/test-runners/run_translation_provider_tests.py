"""Run the live translation test suite for exactly one target (one web provider or one local model).
The targets come from providers/*.json and from the model folders of the build (translation_targets.py), so a new
provider config or a new model folder is a new target with no change here. The C++ cases are
"[live_provider]" (one section per provider id) and "[live_model]" (one section per model folder) in yampt.tests.exe;
they send real requests, so a run happens only when the user asks. A missing key or a model that is not installed is
reported as SKIPPED (exit code 3), never as passed. A run whose only failed checks all match open issues recorded for
the target in the status file is PASSED_WITH_ISSUES (exit code 0, the issue ids go into the Behavior summary); any other
failed check makes it FAILED.
Keys are read from the .env of the main checkout (NAME=value lines; the variable YAMPT_ENV_FILE names another file,
for a run with no keys). Only the selected provider's variable
(YAMPT_KEY_<ID uppercased>) goes into the child environment; every other YAMPT_KEY_* variable is removed. Every value
of .env is masked as *** in everything printed or written. Results go to %TEMP%\\yampt_translation_provider_tests; after a
live run the row of the target in docs/dev/reference/translation-provider-status.md is updated (provider_status.py).
Usage:
  py scripts/test-runners/run_translation_provider_tests.py --list [--config Debug]
  py scripts/test-runners/run_translation_provider_tests.py --provider <id> [--config Debug] [--dry-run]
  py scripts/test-runners/run_translation_provider_tests.py --model <folder> [--config Debug] [--dry-run]
  py scripts/test-runners/run_translation_provider_tests.py --self-check
--dry-run prints the command and the key variable name and starts nothing (no request is possible).
Exit codes: 0 passed or passed with issues, 1 failed, 2 usage error or missing build, 3 skipped.
"""
import argparse
import json
import os
import subprocess
import sys
import tempfile
import time
import xml.etree.ElementTree as element_tree

script_dir = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, script_dir)
import translation_targets  # noqa: E402
import provider_status  # noqa: E402

timeout_seconds = 30 * 60
exit_passed, exit_failed, exit_usage, exit_skipped = 0, 1, 2, 3
tag_by_kind = {"provider": "[live_provider]", "model": "[live_model]"}
catch_exit_skipped = 4
status_names = {exit_passed: "PASSED", exit_failed: "FAILED", exit_skipped: "SKIPPED"}
results_folder = os.path.join(tempfile.gettempdir(), "yampt_translation_provider_tests")


def command_list(config):
    env_path = translation_targets.env_file_path()
    env_values = translation_targets.load_env(env_path)
    print(f".env: {env_path} ({'exists' if os.path.isfile(env_path) else 'missing'})")
    targets = translation_targets.all_targets(config)
    for target in targets:
        print(translation_targets.target_line(target, env_values))
    if not translation_targets.target_ids(targets, "model"):
        print(f"model: none installed in x64\\{config}\\models")
    return exit_passed


def catch_command(config, target):
    exe_path = os.path.join(translation_targets.repo_root, "x64", config, "yampt.tests.exe")
    return [exe_path, tag_by_kind[target.kind], "-c", target.identifier]


def classify(exit_code, output):
    """Catch2 exits 4 when every test case was skipped (the summary shows '1 skipped'), 0 when it passed with
    at least one assertion, anything else is a failure."""
    lowered = output.lower()
    if exit_code == catch_exit_skipped and "skipped" in lowered:
        return exit_skipped
    if exit_code == 0 and "assertions: - none -" not in lowered and "all tests passed" in lowered:
        return exit_passed
    return exit_failed

def section_summary_lines(xml_text):
    """One line per section, nested ones indented (the dynamic section names are the provider ids and the models):
    the counts of passed and failed assertions."""
    try:
        root = element_tree.fromstring(xml_text)
    except element_tree.ParseError:
        return ["[error] no section summary: the test report is not readable"]
    lines = []
    for test_case in root.iter("TestCase"):
        lines.append(f"case: {test_case.get('name')}")
        lines.extend(section_lines(test_case, 1))
    return lines


def section_lines(parent, depth):
    lines = []
    for section in parent.findall("Section"):
        counts = section.find("OverallResults")
        passed = counts.get("successes", "0") if counts is not None else "0"
        failed = counts.get("failures", "0") if counts is not None else "0"
        verdict = "ok" if failed == "0" else "FAILED"
        lines.append(f"{'  ' * depth}{section.get('name')}: {verdict} (passed={passed}, failed={failed})")
        lines.extend(section_lines(section, depth + 1))
    return lines


def read_report(path):
    if not os.path.isfile(path):
        return None
    with open(path, encoding="utf-8", errors="replace") as handle:
        return handle.read()


def write_result(target, report):
    os.makedirs(results_folder, exist_ok=True)
    path = os.path.join(results_folder, f"{target.identifier}.json")
    with open(path, "w", encoding="utf-8") as handle:
        json.dump(report, handle, indent=1, ensure_ascii=False)
    return path


def run_child(command, environment):
    try:
        done = subprocess.run(command, capture_output=True, text=True, encoding="utf-8", errors="replace",
                              timeout=timeout_seconds, env=environment, cwd=translation_targets.repo_root)
        return done.returncode, done.stdout + done.stderr
    except subprocess.TimeoutExpired as expired:
        return None, str(expired.stdout or "") + "\n[error] timeout"


def run_target(target, config, dry_run):
    command = catch_command(config, target)
    print(f"target: {target.kind} {target.identifier}")
    print(f"command: {' '.join(command)}")
    print(f"key variable: {target.key_variable or 'not needed'}")
    if dry_run:
        return exit_passed
    if not os.path.isfile(command[0]):
        print(f"[error] build missing: {command[0]}")
        return exit_usage
    env_values = translation_targets.load_env(translation_targets.env_file_path())
    environment = translation_targets.child_environment(os.environ, env_values, target.key_variable)
    report_path = os.path.join(tempfile.gettempdir(), f"yampt_live_{target.identifier}_report.xml")
    started = time.time()
    report_arguments = ["-r", "console", "-r", f"xml::out={report_path}"]
    if os.path.exists(report_path):
        os.remove(report_path)
    exit_code, output = run_child(command + report_arguments, environment)
    secrets = translation_targets.secret_values(env_values)
    masked = translation_targets.mask(output, secrets)
    status = classify(exit_code, masked) if exit_code is not None else exit_failed
    xml_text = read_report(report_path)
    sections = ["[error] no section summary: the test report was not written"] if xml_text is None else section_summary_lines(xml_text)
    sections = translation_targets.mask("\n".join(sections), secrets).splitlines()
    result_name, issue_ids = status_names[status], []
    if status == exit_failed and exit_code is not None:
        masked_xml = None if xml_text is None else translation_targets.mask(xml_text, secrets)
        result_name, issue_ids = provider_status.issue_verdict(target, masked_xml, read_status_text())
    if result_name == provider_status.passed_with_issues:
        status = exit_passed
    outcome = (exit_code, status, masked, time.time() - started)
    result = finish_run(target, config, outcome, (result_name, sections))
    status_outcome = (result_name, sections, masked, secrets, provider_status.today_text(), issue_ids)
    print(provider_status.update_status(target, status_outcome, env_values))
    return result


def read_status_text():
    try:
        return provider_status.read_status_file(provider_status.status_file)
    except OSError:
        return ""


def finish_run(target, config, outcome, verdict):
    exit_code, status, masked, seconds = outcome
    result_name, sections = verdict
    lines = masked.splitlines()
    report = {"target": target.identifier, "kind": target.kind, "config": config, "exit_code": exit_code,
              "status": result_name, "seconds": round(seconds, 1), "sections": sections, "output": lines}
    path = write_result(target, report)
    print("\n".join(sections))
    print(f"{result_name}: {target.kind} {target.identifier} ({round(seconds, 1)}s), result file {path}")
    return status


def usage_error(message, targets, kind):
    print(f"[error] {message}; valid {kind} ids: {', '.join(translation_targets.target_ids(targets, kind)) or 'none'}")
    return exit_usage


def self_check_problems():
    problems = []
    chat = ('{"name": "Chat", "settings": [{"type": "password", "key": "api_key"},'
            ' {"type": "choice", "key": "model", "choices": ["a", "b"], "default": "a"}]}')
    free = '{"name": "Free", "settings": []}'
    target = translation_targets.provider_from_json("chat_gpt", chat)
    if (target.key_variable, target.models) != ("YAMPT_KEY_CHAT_GPT", ["a", "b"]):
        problems.append(f"chat provider parsed as {target.key_variable} {target.models}")
    target = translation_targets.provider_from_json("google_free", free)
    if (target.key_variable, target.models) != (None, []):
        problems.append(f"key-less provider parsed as {target.key_variable} {target.models}")
    if translation_targets.provider_from_json("nameless", '{"settings": []}') is not None:
        problems.append("a config with no name must not be a target")
    env_values = translation_targets.parse_env_text("# note\n\nYAMPT_KEY_A=secret-one\nYAMPT_KEY_B = \"secret two\"\nEMPTY=\n")
    if env_values != {"YAMPT_KEY_A": "secret-one", "YAMPT_KEY_B": "secret two", "EMPTY": ""}:
        problems.append(f"env parsed as {sorted(env_values)}")
    base = {"PATH": "x", "YAMPT_KEY_A": "other", "yampt_key_c": "lower"}
    environment = translation_targets.child_environment(base, env_values, "YAMPT_KEY_B")
    if sorted(environment) != ["PATH", "YAMPT_KEY_B"]:
        problems.append(f"child environment holds {sorted(environment)}")
    masked = translation_targets.mask("a secret-one b secret%20two c", translation_targets.secret_values(env_values))
    if "secret" in masked or masked.count("***") != 2:
        problems.append(f"masking left '{masked}'")
    if classify(4, "test cases: 1 | 1 skipped") != exit_skipped or classify(1, "x") != exit_failed or classify(0, "All tests passed (3 assertions in 1 test case)") != exit_passed or classify(0, "assertions: - none -") != exit_failed:
        problems.append("classify does not map skipped and failed")
    sample = ('<Catch2TestRun><TestCase name="case"><Section name="google"><Section name="model a"><OverallResults successes="3" failures="0"/></Section><Section name="model b"><OverallResults successes="1" failures="2"/></Section><OverallResults successes="4" failures="2"/></Section></TestCase></Catch2TestRun>')
    expected = ["case: case", "  google: FAILED (passed=4, failed=2)", "    model a: ok (passed=3, failed=0)",
                "    model b: FAILED (passed=1, failed=2)"]
    if section_summary_lines(sample) != expected:
        problems.append(f"section summary is {section_summary_lines(sample)}")
    problems.extend(provider_status.self_check_problems())
    return problems


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--config", default="Debug")
    parser.add_argument("--dry-run", action="store_true")
    group = parser.add_mutually_exclusive_group(required=True)
    group.add_argument("--list", action="store_true")
    group.add_argument("--provider")
    group.add_argument("--model")
    group.add_argument("--self-check", action="store_true")
    arguments = parser.parse_args()
    sys.stdout.reconfigure(errors="replace")
    if arguments.self_check:
        problems = self_check_problems()
        print("\n".join(problems) if problems else "self-check passed")
        return exit_failed if problems else exit_passed
    if arguments.list:
        return command_list(arguments.config)
    kind, identifier = ("provider", arguments.provider) if arguments.provider else ("model", arguments.model)
    targets = translation_targets.all_targets(arguments.config)
    target = translation_targets.find_target(targets, kind, identifier)
    if target is None and kind == "model" and not translation_targets.target_ids(targets, "model"):
        print(f"SKIPPED: model {identifier}: no local model installed in x64\\{arguments.config}\\models")
        return exit_skipped
    if target is None:
        return usage_error(f"unknown {kind} '{identifier}'", targets, kind)
    return run_target(target, arguments.config, arguments.dry_run)


if __name__ == "__main__":
    sys.exit(main())
