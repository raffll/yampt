"""Run the end-to-end suite: the real yEditor and yTranslator windows driven with synthetic data.
Runs every suite script of scripts/yeditor-e2e-tests one after the other (one UI-driven app at a time), each as its own
process with a 20 minute limit, and writes <repo>\\.agents\\e2e\\results.json (gitignored): the start time, the config,
the totals and per script {app, script, status, exit_code, seconds, output_tail}. One line per script is printed.
Every script builds its plugins and dictionaries on the fly in a temporary folder, copies the build there with a
temporary test ini (the user's yEditor.ini and yTranslator.ini are never touched), needs no real game file, MO2
install, network or key, and cleans up. It needs an interactive, unlocked desktop and the Release (or --config) build.
The preflight refuses to start while any yEditor or yTranslator process is running, so a running instance of the user is
never driven by mistake; it never kills one.
Usage:
  py scripts/test-runners/run_e2e_tests.py [--app yeditor|ytranslator] [--config Release] [--keep]
  py scripts/test-runners/run_e2e_tests.py --list
  py scripts/test-runners/run_e2e_tests.py --self-check
Exit code 0 when every script passed (or for --list and a passing --self-check), 1 otherwise.
"""
import argparse
import importlib.util
import json
import os
import subprocess
import sys
import time
repo_root = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
scripts_folder = os.path.join(repo_root, "scripts", "yeditor-e2e-tests")
results_path = os.path.join(repo_root, ".agents", "e2e", "results.json")
script_timeout_seconds = 20 * 60
output_tail_lines = 30
SUITES = [
    ("yeditor", "run_yeditor_scenarios.py", ["--regression"]),
    ("yeditor", "run_qa_work_editor_cases.py", []),
    ("yeditor", "run_yeditor_open_edit_copy_test.py", []),
    ("yeditor", "run_yeditor_merge_exclude_lock_test.py", []),
    ("yeditor", "run_yeditor_filter_and_files_test.py", []),
    ("ytranslator", "run_qa_translator_cases.py", []),
    ("ytranslator", "run_translator_retired_model_test.py", []),
    ("ytranslator", "run_translator_spell_menu_test.py", []),
    ("ytranslator", "run_translator_all_dicts_test.py", []),
    ("ytranslator", "run_translator_edit_save_test.py", []),
    ("ytranslator", "run_translator_filters_find_test.py", []),
    ("ytranslator", "run_translator_auto_translate_test.py", []),
]
LIBRARIES = {
    "common_script.py", "e2e_workbench.py", "qa_plugin_reader.py", "report_ui_steps.py", "scenario_runner.py", "snapshot_build_output.py",
    "summarize_ui_tree.py", "synthetic_plugins.py", "translator_actions.py", "translator_fixture.py", "translator_script.py",
    "translator_session.py",
    "ui_driver.py", "yeditor_actions.py", "yeditor_common_actions.py", "yeditor_fixture.py",
}
EXPLORATION_TOOLS = {"make_merged_patch_per_build.py", "make_mo2_sandbox.py", "run_exclusion_scenarios.py"}
LIVE_SCRIPTS = {"run_translator_live_provider_test.py"}
app_exe_names = {"yeditor": "yEditor.exe", "ytranslator": "yTranslator.exe"}


def self_check_problems():
    listed = {script for _, script, _ in SUITES} | LIBRARIES | EXPLORATION_TOOLS | LIVE_SCRIPTS
    present = {name for name in os.listdir(scripts_folder) if name.endswith(".py")}
    problems = [f"not in the runner tables: {name}" for name in sorted(present - listed)]
    problems += [f"listed but missing: {name}" for name in sorted(listed - present)]
    duplicates = [script for _, script, _ in SUITES if [entry[1] for entry in SUITES].count(script) > 1]
    return problems + [f"listed twice: {name}" for name in sorted(set(duplicates))]


def preflight_problems(config, selected):
    problems = []
    for module_name in ("pywinauto", "PIL"):
        if importlib.util.find_spec(module_name) is None:
            problems.append(f"python module not installed: {module_name}")
    for app in sorted({app for app, _, _ in selected}):
        exe_path = os.path.join(repo_root, "x64", config, app_exe_names[app])
        if not os.path.exists(exe_path):
            problems.append(f"build missing: {exe_path}")
    sys.path.insert(0, scripts_folder)
    import e2e_workbench
    running = e2e_workbench.foreign_instances()
    return problems + [f"close this running instance first: {path}" for path in running]


def run_suite_script(entry, config, keep):
    app, script, extra_arguments = entry
    command = [sys.executable, os.path.join(scripts_folder, script), "--config", config] + extra_arguments
    if keep:
        command.append("--keep")
    started = time.time()
    try:
        done = subprocess.run(command, capture_output=True, text=True, encoding="utf-8", errors="replace",
                              timeout=script_timeout_seconds, cwd=repo_root)
        exit_code, output, status = done.returncode, done.stdout + done.stderr, "pass" if done.returncode == 0 else "fail"
    except subprocess.TimeoutExpired as expired:
        exit_code, output, status = None, str(expired.stdout or ""), "timeout"
    lines = output.splitlines()
    return {"app": app, "script": script, "status": status, "exit_code": exit_code,
            "seconds": round(time.time() - started, 1), "output_tail": lines[-output_tail_lines:]}


def write_results(report):
    os.makedirs(os.path.dirname(results_path), exist_ok=True)
    with open(results_path, "w", encoding="utf-8") as handle:
        json.dump(report, handle, indent=1, ensure_ascii=False)


def run_selected(selected, arguments):
    started_at = time.strftime("%Y-%m-%d %H:%M:%S")
    scripts = []
    for entry in selected:
        result = run_suite_script(entry, arguments.config, arguments.keep)
        scripts.append(result)
        print(f"{result['status']:7} {result['app']:11} {result['script']} ({result['seconds']}s)", flush=True)
    failed = [result for result in scripts if result["status"] != "pass"]
    report = {"started": started_at, "config": arguments.config,
              "totals": {"scripts": len(scripts), "passed": len(scripts) - len(failed), "failed": len(failed)},
              "scripts": scripts}
    write_results(report)
    print(f"results: {results_path}")
    return 1 if failed else 0


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--app", choices=sorted(app_exe_names))
    parser.add_argument("--config", default="Release")
    parser.add_argument("--keep", action="store_true")
    parser.add_argument("--list", action="store_true")
    parser.add_argument("--self-check", action="store_true")
    arguments = parser.parse_args()
    if arguments.list:
        for app, script, extra_arguments in SUITES:
            print(f"{app:11} {script} {' '.join(extra_arguments)}".rstrip())
        return 0
    if arguments.self_check:
        problems = self_check_problems()
        print("\n".join(problems) if problems else "self-check passed")
        return 1 if problems else 0
    selected = [entry for entry in SUITES if not arguments.app or entry[0] == arguments.app]
    problems = preflight_problems(arguments.config, selected)
    if problems:
        print("\n".join(f"[error] {problem}" for problem in problems))
        return 1
    return run_selected(selected, arguments)


if __name__ == "__main__":
    sys.exit(main())
