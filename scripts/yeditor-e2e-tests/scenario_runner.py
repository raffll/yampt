"""Scenario loop shared by the yEditor end-to-end scripts: check helpers, one scenario run, selection, report.
Library, imported by run_yeditor_scenarios.py. A scenario is a function taking a yeditor_app_t and returning a detail
string; it raises check_failed_t (a failed expectation) or step_error_t (a UI step that did not complete).
"""
import json
import os
import time
import traceback
from yeditor_actions import step_error_t


class check_failed_t(Exception):
    pass


def expect(condition, message):
    if not condition:
        raise check_failed_t(message)


def run_scenario(app, named_function):
    name, function = named_function
    started = time.time()
    try:
        app.launch()
        detail = function(app)
        return {"scenario": name, "status": "PASS", "detail": detail, "seconds": round(time.time() - started, 1)}
    except (check_failed_t, step_error_t) as error:
        status, detail = ("FAIL" if isinstance(error, check_failed_t) else "ERROR"), str(error)
    except Exception as error:
        status, detail = "ERROR", f"{type(error).__name__}: {error} @ {traceback.format_exc(limit=-1).strip()}"
    return {"scenario": name, "status": status, "detail": detail, "seconds": round(time.time() - started, 1),
            "screenshot": app.screenshot(name + "_failure"), "log_tail": app.log_tail()}


def select_scenarios(scenarios, arguments):
    """scenarios: {name: (function, tag)}; returns the names to run."""
    if arguments.only:
        names = [name.strip() for name in arguments.only.split(",") if name.strip()]
        unknown = [name for name in names if name not in scenarios]
        if unknown:
            raise SystemExit(f"unknown scenarios: {unknown}")
        return names
    if arguments.regression:
        return list(scenarios)
    return [name for name, (_, tag) in scenarios.items() if tag == "new"]


def write_report(report_dir, results):
    with open(os.path.join(report_dir, "report.json"), "w", encoding="utf-8") as handle:
        json.dump(results, handle, indent=1, ensure_ascii=False)


def print_results(results):
    for result in results:
        print(f"{result['status']:5} {result['scenario']} ({result['seconds']}s): {result['detail']}")
