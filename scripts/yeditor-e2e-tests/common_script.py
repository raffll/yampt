"""Command line and scenario loop shared by the common-path yEditor end-to-end scripts (library).
A script passes its description and {name: scenario function}; this runs every scenario (or --only) against a fresh
launch of the snapshot with a fresh temporary yEditor.ini, prints one PASS/FAIL/ERROR line per scenario and returns the
exit code (0 when all passed). The work folder is kept when a scenario fails, for the screenshot.
"""
import argparse
import os
import shutil
import sys
from argparse import Namespace
from e2e_workbench import workbench_t
from scenario_runner import print_results, run_scenario, select_scenarios, write_report
from yeditor_common_actions import common_app_t
editor_ini_text = "[Editor]\nDisplayCodepage=1252\n"
def scenario_folder(app, name):
    """An empty plugin folder for one scenario inside the work folder."""
    path = os.path.join(app.screenshot_dir, name)
    if os.path.isdir(path):
        shutil.rmtree(path)
    os.makedirs(path)
    return path
def run_selected(scenarios, arguments, bench):
    app = common_app_t(bench.exe_path("yEditor.exe"), bench.work_dir)
    results = []
    selection = Namespace(only=arguments.only, regression=True)
    for name in select_scenarios({key: (function, "new") for key, function in scenarios.items()}, selection):
        bench.stop_instances()
        bench.write_ini("yEditor.ini", editor_ini_text)
        results.append(run_scenario(app, (name, scenarios[name])))
    try:
        app.close()
    except Exception:
        pass
    write_report(bench.work_dir, results)
    sys.stdout.reconfigure(errors="replace")
    print_results(results)
    bench.keep = bench.keep or any(result["status"] != "PASS" for result in results)
    return 0 if all(result["status"] == "PASS" for result in results) else 1
def main(description, scenarios):
    parser = argparse.ArgumentParser(description=description, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--only")
    parser.add_argument("--list", action="store_true")
    parser.add_argument("--config", default="Release")
    parser.add_argument("--keep", action="store_true")
    arguments = parser.parse_args()
    if arguments.list:
        print("\n".join(scenarios))
        return 0
    with workbench_t(arguments.config, arguments.keep) as bench:
        return run_selected(scenarios, arguments, bench)
