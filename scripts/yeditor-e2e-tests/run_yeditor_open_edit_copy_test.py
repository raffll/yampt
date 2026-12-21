"""yEditor end-to-end: open a folder, compare columns, edit a field and save, copy a record to the active plugin.
Part of the end-to-end suite (scripts/test-runners/run_e2e_tests.py). Synthetic plugins only (yeditor_fixture.py:
Base.esm, Mod_A.esp, Mod_B.esp), a temporary copy of the build and a temporary yEditor.ini; the work folder is removed
at the end (kept when a scenario fails, or with --keep). Values are checked in the window (status bar, navigation tree,
record-view cells, preview panes), on disk (the saved plugin) and in the Log.
Scenarios: open_folder, compare_columns, edit_field_and_save, copy_record_to_active.
Usage: py scripts/yeditor-e2e-tests/run_yeditor_open_edit_copy_test.py [--config Release] [--only a,b] [--keep] [--list]
Needs x64/<config>/yEditor.exe and an unlocked interactive desktop. Exit code 0 when every scenario passes.
"""
import os
import sys
script_dir = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, script_dir)
import qa_plugin_reader  # noqa: E402
from common_script import main, scenario_folder  # noqa: E402
from scenario_runner import expect  # noqa: E402
from yeditor_fixture import base_name, mod_a_name, mod_b_name, npc_group, npc_row, read_npc, write_common_plugins  # noqa: E402
opened_status = "3 plugins, 7 records, 2 conflicts"
mod_b_file = r"\[002\] Mod_B\.esp$"
mod_a_file = r"\[001\] Mod_A\.esp$"
base_file = r"\[000\] Base\.esm$"
def open_fixture(app, name):
    folder = scenario_folder(app, name)
    write_common_plugins(folder)
    app.open_folder(folder, 3)
    return folder
def scenario_open_folder(app):
    open_fixture(app, "open_folder")
    expect(app.status_text() == opened_status, f"status '{app.status_text()}', expected '{opened_status}'")
    titles = app.nav_titles()
    for index, plugin in enumerate((base_name, mod_a_name, mod_b_name)):
        expect(any(title.endswith(f"[00{index}] {plugin}") for title in titles), f"nav lacks [00{index}] {plugin}")
    listed = app.listed_ids(["guard", "merchant", "scout", "trader"])
    expect(listed == ["guard", "merchant", "scout", "trader"], f"NPC ids in the tree: {listed}")
    return f"status '{opened_status}', plugins [000]..[002] and NPCs guard, merchant, scout, trader listed"
def expect_cells(app, row_label, expected_by_column):
    for column, expected in expected_by_column.items():
        actual = app.cell_text(row_label, column)
        expect(actual == expected, f"{row_label} / {column}: '{actual}', expected '{expected}'")
def scenario_compare_columns(app):
    open_fixture(app, "compare_columns")
    app.open_record(base_file, npc_group, npc_row % "guard")
    expect_cells(app, "FNAM - Name", {base_name: "Guard", mod_a_name: "Guard", mod_b_name: "Guard Captain"})
    expect_cells(app, "Level", {base_name: "5", mod_a_name: "6", mod_b_name: "5"})
    expect_cells(app, "Strength", {base_name: "50", mod_a_name: "50", mod_b_name: "60"})
    name_pair = app.compare_cell("FNAM - Name", "Mod_B")
    expect(name_pair == ("Guard", "Guard Captain"), f"preview panes for the Mod_B name: {name_pair}")
    level_pair = app.compare_cell("Level", "Mod_A")
    expect(level_pair == ("5", "6"), f"preview panes for the Mod_A level: {level_pair}")
    return "cells match the plugins; preview panes show previous and selected value"
def npc_subs(plugin_path, npc_id):
    for record in qa_plugin_reader.find_records(qa_plugin_reader.read_plugin(plugin_path), "NPC_"):
        if qa_plugin_reader.record_name(record) == npc_id:
            return record["subs"]
    return None
def scenario_edit_field_and_save(app):
    folder = open_fixture(app, "edit_field")
    plugin_path = os.path.join(folder, mod_b_name)
    before = qa_plugin_reader.read_plugin(plugin_path)
    merchant_before = npc_subs(plugin_path, "merchant")
    app.nav_menu(mod_b_file, "Set as Active Plugin")
    app.open_record(mod_b_file, npc_group, npc_row % "guard")
    app.edit_cell("FNAM - Name", "Mod_B", "Guard Sergeant")
    guard = read_npc(plugin_path, "guard")
    expect(guard["name"] == "Guard Sergeant", f"saved guard name '{guard['name']}'")
    expect((guard["level"], guard["strength"]) == (5, 60), f"guard stats changed: {guard}")
    after = qa_plugin_reader.read_plugin(plugin_path)
    expect(len(before) == len(after), f"record count changed {len(before)} -> {len(after)}")
    expect(npc_subs(plugin_path, "merchant") == merchant_before, "merchant record changed")
    expect([kind for kind, _ in before[0]["subs"]] == [kind for kind, _ in after[0]["subs"]], "header subs changed")
    shown = app.cell_text("FNAM - Name", "Mod_B")
    expect(shown == "Guard Sergeant", f"cell shows '{shown}' after the edit")
    return "Mod_B guard name saved as 'Guard Sergeant'; stats, merchant and header kept"
def scenario_copy_record_to_active(app):
    folder = open_fixture(app, "copy_record")
    plugin_path = os.path.join(folder, mod_a_name)
    expect(read_npc(plugin_path, "merchant") is None, "fixture: Mod_A already has merchant")
    app.nav_menu(mod_a_file, "Set as Active Plugin")
    app.open_record(base_file, npc_group, npc_row % "merchant")
    app.nav_menu(npc_row % "merchant", "Copy Record to Active Plugin")
    merchant = read_npc(plugin_path, "merchant")
    expect(merchant is not None, "merchant not written to Mod_A.esp")
    expect((merchant["name"], merchant["level"], merchant["strength"]) == ("Merchant", 3, 40), f"copied: {merchant}")
    lines = app.log_lines()
    expect(any("[info] set active plugin: Mod_A.esp" in line for line in lines), "Log lacks 'set active plugin'")
    expect(app.log_has("[info] copied record to active plugin (NPC_:merchant)"), "Log tab lacks the copy line")
    return "merchant copied from Base.esm into Mod_A.esp on disk; Log has set-active and copy lines"
scenarios = {
    "open_folder": scenario_open_folder,
    "compare_columns": scenario_compare_columns,
    "edit_field_and_save": scenario_edit_field_and_save,
    "copy_record_to_active": scenario_copy_record_to_active,
}
if __name__ == "__main__":
    sys.exit(main(__doc__, scenarios))
