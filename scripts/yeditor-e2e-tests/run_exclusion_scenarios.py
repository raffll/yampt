"""yEditor end-to-end test of every merged-patch exclusion mode on real corpus plugins.
Exploration tool: needs the real corpus; not part of the end-to-end suite (scripts/test-runners/run_e2e_tests.py).
Modes (merge_exclusions_t, settings key merge/excludes in yEditor.ini, one rule per line):
  file:<plugin file>      skip a plugin in the merge and in the patch master list
  id:<regex>              skip records whose id matches (case-insensitive regex search)
  type:<REC>              skip a record type
  sub:<REC>:<SUB>         drop a sub-record type from merged records
Every scenario runs the REAL yEditor (a snapshot copy under %TEMP%\\yampt-e2e\\app) against a fixture of REAL
corpus plugins (copied once to %TEMP%\\yampt-e2e\\fixtureBase, hard-linked per run), writes the rules into the
snapshot's yEditor.ini (the same key the Settings dialog and context menus write), clicks Create Merged Patch,
and parses the saved Merged Patch.esp with check_merged_patch_exclusions.py (masters, provenance, FRMR master bytes,
ARMO/CLOT part order, OpenMW esmtool). Each mode runs with the rule ON and a control run with the rule OFF
(the control must show the effect, otherwise the scenario is reported as vacuous).
The fixture includes groundcover (Fantasia Grass Mod) plugins from the POTI profile.
Nothing is written into the corpus or into the repo. Results: %TEMP%\\yampt-e2e\\results.json and results.md.
Usage:
  py scripts/yeditor-e2e-tests/snapshot_build_output.py --dest %TEMP%\\yampt-e2e\\app          (once per build)
  py scripts/yeditor-e2e-tests/run_exclusion_scenarios.py [--only name,name] [--list] [--rebuild-fixture]
Long runs: start it with scripts/background-runner/run_detached.py and poll the done file.
"""
import argparse
import json
import os
import shutil
import sys
import time
import traceback
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))), "saved-plugin-checks"))
import check_merged_patch  # noqa: E402
import check_merged_patch_exclusions  # noqa: E402
from yeditor_actions import step_error_t, yeditor_app_t  # noqa: E402

temp_dir = os.environ.get("TEMP", ".")
work_dir = os.path.join(temp_dir, "yampt-e2e")
fixture_dir = os.path.join(work_dir, "fixtureBase")
runs_dir = os.path.join(work_dir, "runs")
app_dir = os.path.join(work_dir, "app")
app_exe = os.path.join(app_dir, "yEditor.exe")
mo2_root = r"C:\OMEN\Morrowind\MO2 profiles\POTI"
profile_name = "Path of the Incarnate - Standard"
esmtool_path = os.path.join(mo2_root, ".OpenMW", "esmtool.exe")
patch_filename = "Merged Patch.esp"
yeditor_log = os.path.join(temp_dir, "yEditor.log")

fixture_plugins = [
    "Morrowind.esm", "Tribunal.esm", "Bloodmoon.esm",
    "Blademeister.esp", "Unique Uniques - Items.ESP", "FGM_MA.esp", "Better Robes.ESP", "Waterfalls Tweaks.esp",
    "Ttooth Ecology - Fish Addon.esp", "Ttooth Ecology - Fish Addon Anthology.ESP", "Animated_Morrowind - merged.esp",
    "logs on Fire.esp", "Cutting Room Floor - Free Slaves.esp", "Rational Names.esp",
    "Functional Slave Markets - Default.ESP", "Realrange.esp", "FGM_SD.esp",
]
groundcover_files = ["FGM_MA.esp", "FGM_SD.esp"]
plugin_stamp_step_seconds = 300
attempts_per_scenario = 2


class check_failed_t(Exception):
    pass


def build_scenarios():
    groundcover_rules = "\n".join(f"file:{name}" for name in groundcover_files)
    return {
        "control": {"mode": "control", "rules": "", "expect": "none"},
        "fileGroundcover": {"mode": "file", "rules": groundcover_rules, "expect": "file", "control": "control"},
        "fileNonGroundcover": {"mode": "file", "rules": "file:Waterfalls Tweaks.esp\nfile:Blademeister.esp",
                               "expect": "file", "control": "control"},
        "typeArmo": {"mode": "type", "rules": "type:ARMO", "expect": "rules", "control": "control"},
        "typeCell": {"mode": "type", "rules": "type:CELL", "expect": "rules", "control": "control"},
        "idRegexArmo": {"mode": "id", "rules": "id:^dreugh_cuirass_ttrm$\nid:helm", "expect": "rules", "control": "control"},
        "idRegexCell": {"mode": "id", "rules": "id:^molag mar$", "expect": "rules", "control": "control"},
        "subArmoFnam": {"mode": "sub", "rules": "sub:ARMO:FNAM", "expect": "rules", "control": "control"},
        "subNpcNpdt": {"mode": "sub", "rules": "sub:NPC_:NPDT", "expect": "rules", "control": "control"},
        "subCellAmbi": {"mode": "sub", "rules": "sub:CELL:AMBI", "expect": "rules", "control": "control"},
        "subCellNam0": {"mode": "sub", "rules": "sub:CELL:NAM0", "expect": "rules", "control": "control"},
        "subCellNam5": {"mode": "sub", "rules": "sub:CELL:NAM5", "expect": "rules", "control": "control"},
        "idCellGrid": {"mode": "id", "rules": "id:^GRID\\[13,-8\\]$", "expect": "rules", "control": "control"},
        "fileRefsOnly": {"mode": "file", "rules": "file:logs on Fire.esp", "expect": "file", "control": "control"},
        "typeCrea": {"mode": "type", "rules": "type:CREA", "expect": "rules", "control": "control"},
        "idCellFogFix": {"mode": "id", "rules": "id:^sotha sil, dome of serlyn$", "expect": "rules", "control": "control"},
        "allModes": {"mode": "all", "rules": groundcover_rules + "\ntype:LEVC\nid:^dreugh_cuirass_ttrm$\nsub:ARMO:FNAM",
                     "expect": "file+rules", "control": "control"},
        "regenerateOverExisting": {"mode": "file", "rules": groundcover_rules, "expect": "file", "control": "control",
                                   "regenerate": True},
        "copyIntoMergedPatch": {"mode": "file+manualCopy", "rules": "file:FGM_MA.esp", "expect": "copy",
                                "copy": "mergedPatch"},
        "copyIntoLoadedPlugin": {"mode": "file+manualCopy", "rules": "file:FGM_MA.esp", "expect": "copy",
                                 "copy": "loadedPlugin"},
    }


def log(message):
    sys.stdout.reconfigure(errors="replace")
    print(message, flush=True)


def build_fixture(force):
    marker = os.path.join(fixture_dir, ".complete")
    if os.path.exists(marker) and not force:
        return
    if os.path.isdir(fixture_dir):
        shutil.rmtree(fixture_dir)
    os.makedirs(fixture_dir)
    resolved = {name.lower(): path for name, path in check_merged_patch.resolve_plugin_paths(mo2_root, profile_name) if path}
    stamp = time.time() - 86400
    for index, name in enumerate(fixture_plugins):
        source = resolved.get(name.lower())
        if not source:
            raise SystemExit(f"fixture plugin not resolved from the profile: {name}")
        target = os.path.join(fixture_dir, name)
        shutil.copy2(source, target)
        os.utime(target, (stamp + index * plugin_stamp_step_seconds, stamp + index * plugin_stamp_step_seconds))
        log(f"fixture {index + 1:2}/{len(fixture_plugins)} {name} <- {source}")
    open(marker, "w").close()


def prepare_run_folder(name):
    run_dir = os.path.join(runs_dir, name)
    if os.path.isdir(run_dir):
        shutil.rmtree(run_dir)
    os.makedirs(os.path.join(run_dir, "plugins"))
    for plugin in fixture_plugins:
        os.link(os.path.join(fixture_dir, plugin), os.path.join(run_dir, "plugins", plugin))
    return run_dir


def write_settings(rules_text):
    ini_path = os.path.join(app_dir, "yEditor.ini")
    if os.path.exists(ini_path):
        os.remove(ini_path)
    lines = ["[merge]"]
    if rules_text:
        value = rules_text.replace("\\", "\\\\").replace("\n", "\\n") + "\\n"
        lines.append("excludes=" + (f'"{value}"' if "," in value else value))
    with open(ini_path, "w", encoding="utf-8") as handle:
        handle.write("\n".join(lines) + "\n")


def generate_patch(app, plugins_dir, plugin_count, rules_text):
    write_settings(rules_text)
    if os.path.exists(yeditor_log):
        os.remove(yeditor_log)
    patch_path = os.path.join(plugins_dir, patch_filename)
    try:
        app.launch()
        app.open_folder(plugins_dir, plugin_count)
        app.create_merged_patch(patch_path)
        time.sleep(1.5)
        log_text = open(yeditor_log, encoding="utf-8", errors="replace").read() if os.path.exists(yeditor_log) else ""
        app.close()
    finally:
        app.stop_snapshot_instances()
    return patch_path, log_text


def merge_log_lines(log_text):
    wanted = ("auto-merge:", "[info] merge:", "[info] saved", "merged patch record count", "[error]")
    lines = [line.strip() for line in log_text.splitlines() if any(token in line for token in wanted)]
    return lines[:12]


def run_scenario(app, name, definition, checks):
    run_dir = prepare_run_folder(name)
    plugins_dir = os.path.join(run_dir, "plugins")
    rules = check_merged_patch_exclusions.parse_rules(definition["rules"])
    started = time.time()
    patch_path, log_text = generate_patch(app, plugins_dir, len(fixture_plugins), definition["rules"] if not definition.get("regenerate") else "")
    first_generation = None
    if definition.get("regenerate"):
        first_generation = os.path.join(run_dir, "firstGeneration.esp")
        shutil.copy2(patch_path, first_generation)
        patch_path, log_text = generate_patch(app, plugins_dir, len(fixture_plugins) + 1, definition["rules"])
    kept_patch = os.path.join(run_dir, "result.esp")
    shutil.copy2(patch_path, kept_patch)
    shutil.copy2(yeditor_log, os.path.join(run_dir, "yEditor.log")) if os.path.exists(yeditor_log) else None
    report = check_merged_patch_exclusions.check_patch(kept_patch, plugins_dir, rules, esmtool_path)
    report.update({"scenario": name, "rules": definition["rules"], "mode": definition["mode"],
                   "patchBytes": os.path.getsize(kept_patch), "seconds": round(time.time() - started, 1),
                   "logLines": merge_log_lines(log_text), "firstGeneration": first_generation})
    with open(os.path.join(run_dir, "report.json"), "w", encoding="utf-8") as handle:
        json.dump(report, handle, indent=1, ensure_ascii=False)
    checks[name] = report
    return report


def run_manual_copy(app, name, definition):
    """Copy CELL 'Erabenimsun Camp' from the file-excluded FGM_MA.esp into the active plugin by hand.
    copy=mergedPatch: active plugin is the generated Merged Patch.esp (save_active_to_file, exclusion-aware masters).
    copy=loadedPlugin: active plugin is a loaded real plugin copy (save_loaded_plugin_to_file, header + copy sources)."""
    run_dir = prepare_run_folder(name)
    plugins_dir = os.path.join(run_dir, "plugins")
    target_name = "ManualTarget.esp"
    plugin_count = len(fixture_plugins)
    if definition["copy"] == "loadedPlugin":
        target_path = os.path.join(plugins_dir, target_name)
        shutil.copy2(os.path.join(fixture_dir, "Waterfalls Tweaks.esp"), target_path)
        os.utime(target_path, (time.time(), time.time()))
        plugin_count += 1
    else:
        target_path = os.path.join(plugins_dir, patch_filename)
    write_settings(definition["rules"])
    if os.path.exists(yeditor_log):
        os.remove(yeditor_log)
    app.stop_snapshot_instances()
    app.launch()
    app.open_folder(plugins_dir, plugin_count)
    if definition["copy"] == "mergedPatch":
        app.create_merged_patch(target_path)
    else:
        app.nav_menu(rf"\] {target_name}$", "Set as Active Plugin")
    before_stamp = app.file_stamp(target_path)
    app.open_record(r"\] FGM_MA\.esp$", r"^CELL \[\d+\]$", r"^Erabenimsun Camp$")
    app.nav_menu(r"^Erabenimsun Camp$", "Copy Record to Active Plugin")
    deadline = time.time() + 60
    while app.file_stamp(target_path) == before_stamp and time.time() < deadline:
        time.sleep(0.5)
    time.sleep(1.0)
    modified = app.file_stamp(target_path) != before_stamp
    log_text = open(yeditor_log, encoding="utf-8", errors="replace").read() if os.path.exists(yeditor_log) else ""
    app.close()
    kept = os.path.join(run_dir, "result.esp")
    shutil.copy2(target_path, kept)
    rules = check_merged_patch_exclusions.parse_rules(definition["rules"])
    report = check_merged_patch_exclusions.check_patch(kept, plugins_dir, rules, esmtool_path)
    patch = check_merged_patch_exclusions.load_plugin(kept)
    copied = [key for key in patch["records"] if key[0] == "CELL" and key[1].startswith("erabenimsun")]
    report.update({"scenario": name, "rules": definition["rules"], "mode": definition["mode"], "copyTarget": definition["copy"],
                   "targetModified": modified, "patchBytes": os.path.getsize(kept), "copiedCell": bool(copied),
                   "logLines": merge_log_lines(log_text)})
    with open(os.path.join(run_dir, "report.json"), "w", encoding="utf-8") as handle:
        json.dump(report, handle, indent=1, ensure_ascii=False)
    return report


def summarize(definition, report, control_report):
    """Verdict per scenario: honored / leaks / vacuous, from the on-run and the control run."""
    verdicts = []
    modes = definition["expect"]
    if "file" in modes:
        excluded = report["masters"]["excludedPresent"]
        file_targets = [r[1] for r in check_merged_patch_exclusions.parse_rules(definition["rules"]) if r[0] == "file"]
        exercised = [t for t in file_targets if any(m.lower() == t.lower() for m in control_report["masters"]["masters"])]
        verdicts.append(f"exercised in control masters: {exercised} of {file_targets}")
        if excluded:
            verdicts.append(f"LEAK masters: {excluded}")
        if report["provenance"]["leaks"]:
            verdicts.append(f"LEAK provenance: {report['provenance']['leaks']} records")
    if "rules" in modes:
        rules = check_merged_patch_exclusions.parse_rules(definition["rules"])
        control_patch = check_merged_patch_exclusions.load_plugin(control_report["patch"])
        sources = check_merged_patch_exclusions.load_sources(os.path.dirname(control_report["patch"]) + "\\plugins", {patch_filename})
        control_hits = check_merged_patch_exclusions.check_provenance(control_patch, sources, rules)["ruleHits"]
        verdicts.append(f"control patch holds {control_hits} records/sub-records the rules should remove")
        if control_hits == 0:
            verdicts.append("VACUOUS: control has nothing for this rule to remove")
        if report["provenance"]["ruleHits"]:
            verdicts.append(f"LEAK rule hits: {report['provenance']['ruleHitExamples'][:3]}")
    for key in ("frmr", "partOrder", "esmtool"):
        if report[key]["status"] == "FAIL":
            verdicts.append(f"FAIL {key}")
    return verdicts or ["honored"]


def render_markdown(results):
    lines = ["| Scenario | Mode | Rules | Records | Masters | Verdict |", "|---|---|---|---:|---:|---|"]
    for name, entry in results.items():
        report = entry["report"]
        rules = entry["rules"].replace("\n", "; ")
        lines.append(f"| {name} | {entry['mode']} | `{rules}` | {report['records']} | {len(report['masters']['masters'])} | {'; '.join(entry['verdicts'])} |")
    return "\n".join(lines)


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--only")
    parser.add_argument("--list", action="store_true")
    parser.add_argument("--rebuild-fixture", action="store_true")
    arguments = parser.parse_args()
    scenarios = build_scenarios()
    if arguments.list:
        for name, definition in scenarios.items():
            log(f"{name:24} {definition['mode']:8} {definition['rules']!r}")
        return 0
    names = [n.strip() for n in arguments.only.split(",")] if arguments.only else list(scenarios)
    for name in list(names):
        control = scenarios[name].get("control")
        if control and control not in names:
            names.insert(0, control)
    os.makedirs(runs_dir, exist_ok=True)
    build_fixture(arguments.rebuild_fixture)
    app = yeditor_app_t(app_exe, work_dir)
    reports = {}
    results = {}
    for name in names:
        definition = scenarios[name]
        log(f"== {name}: {definition['rules']!r}")
        report, verdicts = None, []
        for attempt in range(1, attempts_per_scenario + 1):
            try:
                if "copy" in definition:
                    report = run_manual_copy(app, name, definition)
                    verdicts = [f"copiedCell={report['copiedCell']} modified={report['targetModified']} fgmInMasters={'FGM_MA.esp' in report['masters']['masters']}"]
                else:
                    report = run_scenario(app, name, definition, reports)
                    control_report = reports.get(definition.get("control"), report)
                    verdicts = summarize(definition, report, control_report)
                break
            except (check_failed_t, step_error_t) as error:
                report, verdicts = None, [f"ERROR attempt {attempt}: {error}"]
            except Exception as error:
                report, verdicts = None, [f"ERROR attempt {attempt}: {type(error).__name__}: {error} {traceback.format_exc(limit=-3)}"]
            finally:
                app.stop_snapshot_instances()
        log(f"   -> {verdicts}")
        if report:
            results[name] = {"mode": definition["mode"], "rules": definition["rules"], "verdicts": verdicts, "report": report}
    with open(os.path.join(work_dir, "results.json"), "w", encoding="utf-8") as handle:
        json.dump(results, handle, indent=1, ensure_ascii=False)
    with open(os.path.join(work_dir, "results.md"), "w", encoding="utf-8") as handle:
        handle.write(render_markdown(results))
    return 0


if __name__ == "__main__":
    sys.exit(main())
