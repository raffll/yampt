"""yEditor end-to-end: Conflicts Only, Advanced Filters, Create New Plugin, Clean All.
Part of the end-to-end suite (scripts/test-runners/run_e2e_tests.py). Synthetic plugins only (yeditor_fixture.py for the
filters and the new plugins; a Dirty.esp with an evil GMST and a junk exterior cell for Clean All), a temporary copy of
the build and a temporary yEditor.ini; the work folder is removed at the end (kept when a scenario fails, or with
--keep). Filters are checked by the record ids the navigation tree lists; files are checked on disk; messages in the Log.
Scenarios: conflicts_only, advanced_filters, create_new_plugin, clean_all.
Usage: py scripts/yeditor-e2e-tests/run_yeditor_filter_and_files_test.py [--config Release] [--only a,b] [--keep] [--list]
Needs x64/<config>/yEditor.exe and an unlocked interactive desktop. Exit code 0 when every scenario passes.
"""
import os
import sys
script_dir = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, script_dir)
import qa_plugin_reader  # noqa: E402
from common_script import main, scenario_folder  # noqa: E402
from scenario_runner import expect  # noqa: E402
from synthetic_plugins import builders, gmst, npc_stats, plugin_bytes, write_plugins  # noqa: E402
from yeditor_fixture import write_common_plugins  # noqa: E402
all_ids = ["guard", "merchant", "scout", "trader"]
conflict_all_checks = ("Only One", "No Conflict", "Override", "Conflict")
dirty_name = "Dirty.esp"
plain_name = "Plain.esp"
junk_grid = (3, 4)
def open_fixture(app, name):
    folder = scenario_folder(app, name)
    write_common_plugins(folder)
    app.open_folder(folder, 3)
    return folder
def listed_ids(app):
    return app.listed_ids(all_ids)
def scenario_conflicts_only(app):
    open_fixture(app, "conflicts_only")
    everything = listed_ids(app)
    expect(everything == all_ids, f"without a filter the tree lists {everything}")
    app.set_toolbar_check("Conflicts Only", True)
    conflicting = listed_ids(app)
    expect(conflicting == ["guard", "trader"], f"Conflicts Only lists {conflicting}")
    app.set_toolbar_check("Conflicts Only", False)
    restored = listed_ids(app)
    expect(restored == all_ids, f"after switching Conflicts Only off the tree lists {restored}")
    return "Conflicts Only keeps guard and trader, hides merchant (identical) and scout (one plugin); off restores all"
def only_conflict_all(label):
    return {name: name == label for name in conflict_all_checks} | {"Deleted Only": False}
def scenario_advanced_filters(app):
    open_fixture(app, "advanced_filters")
    expected = {"Only One": ["scout"], "No Conflict": ["merchant"], "Conflict": ["guard", "trader"]}
    for label, ids in expected.items():
        app.set_special_filters(only_conflict_all(label))
        listed = listed_ids(app)
        expect(listed == ids, f"Advanced Filters with only '{label}' lists {listed}, expected {ids}")
    app.set_special_filters({"Deleted Only": True})
    deleted = listed_ids(app)
    expect(deleted == [], f"Deleted Only lists {deleted}")
    app.set_special_filters({**{name: True for name in conflict_all_checks}, "Deleted Only": False})
    restored = listed_ids(app)
    expect(restored == all_ids, f"all filters back on lists {restored}")
    return "Only One -> scout, No Conflict -> merchant, Conflict -> guard and trader, Deleted Only -> nothing"
def scenario_create_new_plugin(app):
    folder = open_fixture(app, "create_new_plugin")
    app.create_new_plugin("Created.esp")
    expect(os.path.getsize(os.path.join(folder, "Created.esp")) > 0, "Created.esp not written")
    expect(app.status_text().startswith("4 plugins, "), f"status '{app.status_text()}'")
    expect(app.log_has("[info] created new plugin: Created.esp"), "Log lacks the created line for Created.esp")
    app.create_new_plugin("Other")
    expect(os.path.exists(os.path.join(folder, "Other.esp")), "name without extension did not get .esp")
    expect(not os.path.exists(os.path.join(folder, "Other")), "a file without extension was written")
    expect(app.log_has("[info] created new plugin: Other.esp"), "Log lacks the created line for Other.esp")
    return "Created.esp written and logged; 'Other' became Other.esp"
def dirty_plugin_bytes():
    records = [gmst("sMaxSale", 1.0), builders.exterior_cell("", *junk_grid), npc_stats("keeper", "Keeper", 2, 30)]
    return plugin_bytes([], records)
def scenario_clean_all(app):
    folder = scenario_folder(app, "clean_all")
    plain_bytes = plugin_bytes([], [npc_stats("keeper", "Keeper", 2, 30)])
    write_plugins(folder, [(dirty_name, dirty_plugin_bytes(), 600), (plain_name, plain_bytes, 300)])
    app.open_folder(folder, 2)
    app.clean_all()
    cleaned = qa_plugin_reader.read_plugin(os.path.join(folder, dirty_name))
    kinds = [record["type"] for record in cleaned]
    expect(kinds == ["TES3", "NPC_"], f"Dirty.esp holds {kinds} after cleaning")
    with open(os.path.join(folder, plain_name), "rb") as handle:
        expect(handle.read() == plain_bytes, "Plain.esp changed although it has nothing to clean")
    for line in ("[info] Dirty.esp: removed 2 records", "evil GMST: sMaxSale", "junk cell: (3, 4)", "[info] saved"):
        expect(app.log_has(line), f"Log lacks '{line}'")
    expect(not app.log_has("Plain.esp: removed"), "Log reports a cleaning of Plain.esp")
    return "Dirty.esp lost sMaxSale and the junk cell and kept the NPC; Plain.esp untouched; Log lists both removals"
scenarios = {
    "conflicts_only": scenario_conflicts_only,
    "advanced_filters": scenario_advanced_filters,
    "create_new_plugin": scenario_create_new_plugin,
    "clean_all": scenario_clean_all,
}
if __name__ == "__main__":
    sys.exit(main(__doc__, scenarios))
