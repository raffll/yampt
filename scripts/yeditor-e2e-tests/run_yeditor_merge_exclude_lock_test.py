"""yEditor end-to-end: Create Merged Patch and its Log, exclude a record, exclude a sub-record, lock a record.
Part of the end-to-end suite (scripts/test-runners/run_e2e_tests.py). Synthetic plugins only (yeditor_fixture.py:
Base.esm, Mod_A.esp, Mod_B.esp; guard and trader conflict), a temporary copy of the build and a temporary yEditor.ini;
the work folder is removed at the end (kept when a scenario fails, or with --keep). The merged patch is read back from
disk and the Log is read from the Log tab and from the log file.
Scenarios: create_merged_patch, exclude_record, exclude_sub_record, lock_record.
Usage: py scripts/yeditor-e2e-tests/run_yeditor_merge_exclude_lock_test.py [--config Release] [--only a,b] [--keep] [--list]
Needs x64/<config>/yEditor.exe and an unlocked interactive desktop. Exit code 0 when every scenario passes.
"""
import os
import sys
script_dir = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, script_dir)
from common_script import main, scenario_folder  # noqa: E402
from scenario_runner import expect  # noqa: E402
from yeditor_fixture import npc_group, npc_ids, npc_row, patch_name, read_npc, write_common_plugins  # noqa: E402
base_file = r"\[000\] Base\.esm$"
patch_file = r"Merged Patch\.esp$"
exclude_record_label = "Exclude Record from Merged Patch"
include_record_label = "Include Record in Merged Patch"
exclude_name_label = 'Exclude Sub-Record "NPC_:FNAM"'
def open_and_merge(app, name):
    folder = scenario_folder(app, name)
    write_common_plugins(folder)
    app.open_folder(folder, 3)
    patch_path = os.path.join(folder, patch_name)
    app.create_merged_patch(patch_path)
    return patch_path
def expect_npc(patch_path, npc_id, expected):
    actual = read_npc(patch_path, npc_id)
    expect(actual is not None, f"{npc_id} missing from the patch")
    shown = (actual["name"], actual["level"], actual["strength"])
    expect(shown == expected, f"{npc_id} in the patch is {shown}, expected {expected}")
def scenario_create_merged_patch(app):
    patch_path = open_and_merge(app, "create_patch")
    expect(sorted(npc_ids(patch_path)) == ["guard", "trader"], f"patch NPCs {npc_ids(patch_path)}")
    expect_npc(patch_path, "guard", ("Guard Captain", 6, 60))
    expect_npc(patch_path, "trader", ("Trader", 7, 55))
    expect(app.status_text() == "4 plugins, 8 records, 0 conflicts", f"status '{app.status_text()}'")
    for line in ("[info] merge: 2 merged, 0 lists, 0 fixes", "[info] merged patch record count: 2"):
        expect(app.log_has(line), f"Log tab lacks '{line}'")
    expect(app.log_has("Merged Patch.esp (3 records)"), "Log tab lacks the saved line with 3 records")
    expect(any("[info] merge 3-way: NPC_ \"guard\"" in line for line in app.log_lines()), "file log lacks guard merge")
    return "patch holds guard (Guard Captain, 6, 60) and trader (7, 55); Log shows 2 merged, 3 records saved"
def scenario_exclude_record(app):
    patch_path = open_and_merge(app, "exclude_record")
    expect(sorted(npc_ids(patch_path)) == ["guard", "trader"],
           f"patch NPCs before the exclusion {npc_ids(patch_path)}")
    app.open_record(base_file, npc_group, npc_row % "trader")
    app.nav_menu(npc_row % "trader", exclude_record_label)
    labels = app.nav_menu_labels(npc_row % "trader")
    expect(include_record_label in labels, f"menu after excluding: {labels}")
    app.create_merged_patch(patch_path)
    expect(npc_ids(patch_path) == ["guard"], f"patch NPCs after the exclusion {npc_ids(patch_path)}")
    expect_npc(patch_path, "guard", ("Guard Captain", 6, 60))
    ini_text = open(os.path.join(os.path.dirname(app.exe_path), "yEditor.ini"), encoding="utf-8").read()
    expect("trader" in ini_text, "yEditor.ini holds no exclusion rule for trader")
    return "trader excluded: menu offers Include, patch rebuilt without it, rule saved in the ini"
def scenario_exclude_sub_record(app):
    folder = scenario_folder(app, "exclude_sub_record")
    write_common_plugins(folder)
    app.open_folder(folder, 3)
    app.open_record(base_file, npc_group, npc_row % "guard")
    app.cell_menu("FNAM - Name", "Mod_B", exclude_name_label)
    labels = app.cell_menu_labels("[Excluded] FNAM - Name", "Mod_B")
    expect(exclude_name_label not in labels, f"cell menu still offers the exclusion: {labels}")
    patch_path = os.path.join(folder, patch_name)
    app.create_merged_patch(patch_path)
    guard = read_npc(patch_path, "guard")
    expect(guard is not None, "guard missing from the patch")
    expect("FNAM" not in guard["subs"], f"guard in the patch still has FNAM: {guard['subs']}")
    expect((guard["level"], guard["strength"]) == (6, 60), f"guard stats in the patch: {guard}")
    return "guard FNAM excluded: patch guard has no name, Level 6 and Strength 60 still merged"
def scenario_lock_record(app):
    patch_path = open_and_merge(app, "lock_record")
    app.open_record(patch_file, npc_group, npc_row % "guard")
    app.nav_menu(npc_row % "guard", "Lock in Merged Patch")
    app.edit_cell("Level", "Merged Patc", "8")
    expect_npc(patch_path, "guard", ("Guard Captain", 8, 60))
    app.create_merged_patch(patch_path)
    expect_npc(patch_path, "guard", ("Guard Captain", 8, 60))
    expect_npc(patch_path, "trader", ("Trader", 7, 55))
    return "locked guard keeps the edited Level 8 after the patch is regenerated; trader still merged"
scenarios = {
    "create_merged_patch": scenario_create_merged_patch,
    "exclude_record": scenario_exclude_record,
    "exclude_sub_record": scenario_exclude_sub_record,
    "lock_record": scenario_lock_record,
}
if __name__ == "__main__":
    sys.exit(main(__doc__, scenarios))
