"""Command line and scenario loop shared by the common-path yTranslator end-to-end scripts (library).
A script passes its description and {name: scenario function}. Every scenario runs against a fresh launch of the
snapshot, a fresh synthetic workspace (translator_fixture.py) and a fresh temporary yTranslator.ini, prints one
"pass name: detail" or "fail name: reason" line, and the exit code is 0 when all passed. The work folder is kept when a
scenario fails. A scenario takes a translator_session_t and returns a detail string; session.workspace is the folder. A script can\nappend functions taking the session to prepare_hooks to add its own files before the launch.
"""
import argparse
import sys
import time
import traceback
import translator_fixture
from e2e_workbench import workbench_t
from scenario_runner import check_failed_t
from translator_session import translator_session_t
from yeditor_actions import step_error_t


prepare_hooks = []


def prepare(session):
    session.workspace = translator_fixture.write_workspace(session.bench.work_dir)
    session.bench.write_ini("yTranslator.ini", translator_fixture.ini_text(session.workspace))
    for hook in prepare_hooks:
        hook(session)


def run_one(session, name, function):
    started = time.time()
    try:
        prepare(session)
        session.launch()
        detail = function(session)
        print(f"pass {name}: {detail} ({round(time.time() - started, 1)}s)", flush=True)
        return True
    except (check_failed_t, step_error_t) as error:
        print(f"fail {name}: {error}", flush=True)
    except Exception as error:
        print(f"fail {name}: {type(error).__name__}: {error} @ {traceback.format_exc(limit=-1).strip()}", flush=True)
    finally:
        session.stop()
    return False


def select(scenarios, only):
    if not only:
        return list(scenarios)
    names = [name.strip() for name in only.split(",") if name.strip()]
    unknown = [name for name in names if name not in scenarios]
    if unknown:
        raise SystemExit(f"unknown scenarios: {unknown}")
    return names


def main(description, scenarios):
    parser = argparse.ArgumentParser(description=description, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--only")
    parser.add_argument("--list", action="store_true")
    parser.add_argument("--config", default="Release")
    parser.add_argument("--keep", action="store_true")
    arguments = parser.parse_args()
    sys.stdout.reconfigure(errors="replace")
    if arguments.list:
        print("\n".join(scenarios))
        return 0
    with workbench_t(arguments.config, arguments.keep) as bench:
        session = translator_session_t(bench)
        results = [run_one(session, name, scenarios[name]) for name in select(scenarios, arguments.only)]
        bench.keep = bench.keep or not all(results)
        return 0 if all(results) else 1
