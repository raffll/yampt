"""yEditor end-to-end scenario suite: one command, one compact report.

Part of the end-to-end suite (scripts/test-runners/run_e2e_tests.py). Runs on any machine at any time: the plugins are
built on the fly by synthetic_plugins.py, the build is copied to a temporary work folder with a temporary yEditor.ini
(the user's yEditor.ini is never read or written), no real game file, MO2 install, network or key is used, and the work
folder is removed at the end (kept when a scenario fails, for the screenshot, or with --keep).

Each scenario builds its own scratch fixture in the work folder, drives the yEditor snapshot through yeditor_actions.py,
and checks the result from files and the Log. No screenshots are taken unless a scenario fails.

Scenarios are tagged "confirmed" (already verified, kept for regression runs) or "new".
By default only "new" scenarios run; bug-fix work should not re-run confirmed ones.

Usage:
  py scripts/yeditor-e2e-tests/run_yeditor_scenarios.py [--config Release] [--keep]   run the "new" scenarios
  py scripts/yeditor-e2e-tests/run_yeditor_scenarios.py --only a,b                    run the named scenarios
  py scripts/yeditor-e2e-tests/run_yeditor_scenarios.py --regression                  run every scenario
  py scripts/yeditor-e2e-tests/run_yeditor_scenarios.py --list                        list scenarios and tags

Needs x64/<config>/yEditor.exe built and an unlocked interactive desktop. Report: <work>\\report.json; one summary line
per scenario is printed. Exit code 0 when every scenario passes.
"""

import argparse
import os
import re
import shutil
import sys

script_dir = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, script_dir)
sys.path.insert(0, os.path.join(os.path.dirname(script_dir), "saved-plugin-checks"))
from compare_plugin_edit import read_raw_records  # noqa: E402
from e2e_workbench import workbench_t  # noqa: E402
from scenario_runner import expect, print_results, run_scenario, select_scenarios, write_report  # noqa: E402
from synthetic_plugins import (gmst, header_realistic, npc_stats, npdt_level_offset,  # noqa: E402
                               npdt_strength_offset, plugin_bytes, read_npc_stats, write_plugins)
from yeditor_actions import act, yeditor_app_t  # noqa: E402

editor_ini_text = "[Editor]\nDisplayCodepage=1252\n"
base_masters = ["Morrowind.esm"]
base_level = 9
base_strength = 59
seconds_per_step = 300
ahnassi_row = r"^(\[Excluded\] )?ahnassi$"
first_age_seconds = 3600


def fresh_dir(app, name):
    path = os.path.join(app.screenshot_dir, name)
    if os.path.isdir(path):
        shutil.rmtree(path)
    os.makedirs(path)
    return path


def ahnassi_plugin(level=base_level, strength=base_strength):
    return plugin_bytes(base_masters, [npc_stats("ahnassi", "Ahnassi", level, strength)])


def stale_count_plugin():
    """Like the Construction Set plugin this scenario was first built on: its header record count is one too high."""
    records = [npc_stats("ahnassi", "Ahnassi", base_level, base_strength)]
    return header_realistic(base_masters, len(records) + 1) + b"".join(records)


def build_merge_fixture(app, name):
    """Three versions of NPC 'ahnassi': base, Level 9->10, Strength 59->60 (load order by file time)."""
    folder = fresh_dir(app, name)
    versions = [("A_Base.esp", ahnassi_plugin()), ("B_Level.esp", ahnassi_plugin(level=10)),
                ("C_Strength.esp", ahnassi_plugin(strength=60))]
    write_plugins(folder, [(file_name, content, first_age_seconds - index * seconds_per_step)
                           for index, (file_name, content) in enumerate(versions)])
    expect(read_npc_stats(os.path.join(folder, "A_Base.esp")) == (base_level, base_strength), "fixture base stats")
    return folder


def scenario_header_preserve(app):
    folder = fresh_dir(app, "header_preserve")
    original_path = os.path.join(app.screenshot_dir, "header_preserve_original.esp")
    edited_path = os.path.join(folder, "AhnassiRomanceNeutralGender.esp")
    for path in (original_path, edited_path):
        write_plugins(os.path.dirname(path), [(os.path.basename(path), stale_count_plugin(), first_age_seconds)])
    expect(read_npc_stats(original_path) == (base_level, base_strength), "fixture Level and Strength")
    expect(npdt_level_offset == 0 and npdt_strength_offset == 2, "NPDT offsets of the fixture builder changed")
    app.open_folder(folder, 1)
    app.nav_menu(r"\[000\] AhnassiRomanceNeutralGender\.esp$", "Set as Active Plugin")
    app.open_record(r"AhnassiRomanceNeutralGender\.esp$", r"^NPC \[\d+\]$", ahnassi_row)
    app.edit_cell("Level", r"AhnassiRomanceNeutralGender", "10")
    original, _, _ = read_raw_records(original_path)
    edited, _, _ = read_raw_records(edited_path)
    expect(len(original) == len(edited), f"record count changed {len(original)} -> {len(edited)}")
    changed = [index for index, (left, right) in enumerate(zip(original, edited)) if left["bytes"] != right["bytes"]]
    expect(changed == [0, 1], f"unexpected changed records {changed}")
    header_diff = [o for o in range(len(original[0]["bytes"])) if original[0]["bytes"][o] != edited[0]["bytes"][o]]
    expect(len(header_diff) <= 1, f"TES3 header changed at {header_diff} (only the record count may change)")
    return "only the Level byte and the header record count changed"


def stub_plugin_bytes(setting_name):
    return plugin_bytes([], [gmst(setting_name, 1.0)])


def scenario_stub_folder(app):
    folder = fresh_dir(app, "stub_folder")
    write_plugins(folder, [("StubMod.omwaddon.esp", stub_plugin_bytes("fStubValue"), first_age_seconds),
                           ("StubMod.omwaddon", stub_plugin_bytes("fRealValue"), first_age_seconds),
                           ("Plain.esp", ahnassi_plugin(), first_age_seconds)])
    app.open_folder(folder, 3)
    titles = app.nav_titles()
    expect(any(title.endswith("StubMod.omwaddon") for title in titles), "real .omwaddon not in tree")
    expect(not any(title.endswith(".omwaddon.esp") for title in titles), "stub visible while hidden by default")
    app.restart()
    app.wait_status(r"^3 plugins, ")
    return "real file loaded and visible, stub hidden, restored after restart"


def scenario_merge_lock_restart(app):
    folder = build_merge_fixture(app, "merge_lock_restart")
    patch_path = os.path.join(folder, "Merged Patch.esp")
    app.open_folder(folder, 3)
    app.create_merged_patch(os.path.join(folder, "Merged Patch.esp"))
    expect(read_npc_stats(patch_path) == (10, 60), f"3-way merge gave {read_npc_stats(patch_path)}, expected (10, 60)")
    app.open_record(r"Merged Patch\.esp$", r"^NPC \[\d+\]$", ahnassi_row)
    app.lock_cell("Level", r"Merged Patc")
    app.edit_cell("Level", r"Merged Patc", "11")
    expect(read_npc_stats(patch_path)[0] == 11, "edited Level not saved to the merged patch")
    app.restart()
    app.wait_status(r"^4 plugins, ")
    app.create_merged_patch(os.path.join(folder, "Merged Patch.esp"))
    expect(read_npc_stats(patch_path) == (11, 60), f"after restart and regenerate got {read_npc_stats(patch_path)}")
    return "merge (10, 60); locked edit 11 kept after restart and regenerate"


def has_merged_patch_record(app):
    titles = app.nav_titles()
    return any(re.search(ahnassi_row, title) for title in titles)


def scenario_filters_locked_excluded(app):
    folder = build_merge_fixture(app, "filters")
    app.open_folder(folder, 3)
    app.create_merged_patch(os.path.join(folder, "Merged Patch.esp"))
    app.set_special_filters({"Locked Only": True, "Excluded Only": False})
    app.expand_all_nav()
    expect(not has_merged_patch_record(app), "Locked Only shows a record before anything is locked")
    app.set_special_filters({"Locked Only": False, "Excluded Only": False})
    app.expand_nav(r"Merged Patch\.esp$")
    app.expand_nav(r"^NPC \[\d+\]$")
    app.nav_menu(ahnassi_row, "Lock in Merged Patch")
    app.set_special_filters({"Locked Only": True, "Excluded Only": False})
    app.expand_all_nav()
    expect(has_merged_patch_record(app), "Locked Only hides the whole-record locked record")
    app.set_special_filters({"Locked Only": False, "Excluded Only": True})
    app.expand_all_nav()
    expect(not has_merged_patch_record(app), "Excluded Only shows a record before any exclusion rule")
    app.set_special_filters({"Locked Only": False, "Excluded Only": False})
    app.expand_nav(r"\[000\] A_Base\.esp$")
    app.expand_nav(r"^NPC \[\d+\]$")
    app.nav_menu(ahnassi_row, "Exclude Record from Merged Patch")
    app.set_special_filters({"Locked Only": False, "Excluded Only": True})
    app.expand_all_nav()
    expect(has_merged_patch_record(app), "Excluded Only hides the excluded record")
    app.set_special_filters({"Locked Only": False, "Excluded Only": False})
    app.expand_all_nav()
    app.nav_menu(ahnassi_row, "Include Record in Merged Patch")
    return "Locked Only and Excluded Only show exactly the locked / excluded record"


def menu_labels(app, title_regex):
    app.click_nav(title_regex, button="right")
    labels = act("popup_items", "-")["items"]
    act("keys", r"^yEditor($| - )", "{ESC}")
    return [label for label in labels if "Record" in label]


def scenario_exclude_record_toggle(app):
    folder = build_merge_fixture(app, "exclude_toggle")
    app.open_folder(folder, 3)
    app.expand_nav(r"\[000\] A_Base\.esp$")
    app.expand_nav(r"^NPC \[\d+\]$")
    if "Include Record in Merged Patch" in menu_labels(app, ahnassi_row):
        app.nav_menu(ahnassi_row, "Include Record in Merged Patch")
    before = menu_labels(app, ahnassi_row)
    app.nav_menu(ahnassi_row, "Exclude Record from Merged Patch")
    after_exclude = menu_labels(app, ahnassi_row)
    app.set_special_filters({"Excluded Only": False})
    app.expand_all_nav()
    after_filter_dialog = menu_labels(app, ahnassi_row)
    app.restart()
    app.wait_status(r"^3 plugins, ")
    app.expand_nav(r"\[000\] A_Base\.esp$")
    app.expand_nav(r"^NPC \[\d+\]$")
    after_restart = menu_labels(app, ahnassi_row)
    detail = (f"before={before} after_exclude={after_exclude} after_filter_dialog={after_filter_dialog} "
              f"after_restart={after_restart}")
    expect("Include Record in Merged Patch" in after_restart, "exclusion lost after restart: " + detail)
    expect("Include Record in Merged Patch" in after_exclude, "menu offers Exclude right after excluding: " + detail)
    expect("Include Record in Merged Patch" in after_filter_dialog,
           "exclusion lost after confirming Advanced Filters: " + detail)
    app.nav_menu(ahnassi_row, "Include Record in Merged Patch")
    return detail


scenarios = {
    "exclude_record_toggle": (scenario_exclude_record_toggle, "new"),
    "header_preserve": (scenario_header_preserve, "confirmed"),
    "stub_folder": (scenario_stub_folder, "confirmed"),
    "merge_lock_restart": (scenario_merge_lock_restart, "confirmed"),
    "filters_locked_excluded": (scenario_filters_locked_excluded, "new"),
}


def run_selected(arguments, bench):
    app = yeditor_app_t(bench.exe_path("yEditor.exe"), bench.work_dir)
    results = []
    for name in select_scenarios(scenarios, arguments):
        bench.stop_instances()
        bench.write_ini("yEditor.ini", editor_ini_text)
        results.append(run_scenario(app, (name, scenarios[name][0])))
    try:
        app.close()
    except Exception:
        pass
    write_report(bench.work_dir, results)
    sys.stdout.reconfigure(errors="replace")
    print_results(results)
    bench.keep = bench.keep or any(result["status"] != "PASS" for result in results)
    return 0 if all(result["status"] == "PASS" for result in results) else 1


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--only")
    parser.add_argument("--regression", action="store_true")
    parser.add_argument("--list", action="store_true")
    parser.add_argument("--config", default="Release")
    parser.add_argument("--keep", action="store_true")
    arguments = parser.parse_args()
    if arguments.list:
        for name, (_, tag) in scenarios.items():
            print(f"{name}  [{tag}]")
        return 0
    with workbench_t(arguments.config, arguments.keep) as bench:
        return run_selected(arguments, bench)


if __name__ == "__main__":
    sys.exit(main())
