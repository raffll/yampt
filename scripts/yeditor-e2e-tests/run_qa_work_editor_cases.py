"""Run the automatable work-editor QA cases against the real yEditor window (part of the end-to-end suite).
Each case builds its own small synthetic plugin set (same builders as run_dump_state_tests.py) in its own folder
under the work root, writes the merge rules into the snapshot's yEditor.ini, drives the real window with ui_driver
(Open Folder, Create Merged Patch, context menus) and reads the saved Merged Patch.esp. Record-view cells and
conflict flags come from `yEditor.exe --dump-state` over the same plugin folder (same models as the window).
Runs on any machine at any time: the script copies the build to a temporary work folder (<work>\\app) with a temporary
yEditor.ini, builds every plugin on the fly, and removes the work folder at the end unless --keep or --work is given.
The user's yEditor.ini is never read or written; no real game file, MO2 install, network or key is used. Case files are
in <work>\\cases\\<case>\\plugins. Nothing outside the work folder and %TEMP%\\yEditor.log is written. The OpenMW
esmtool check of two cases runs only when the environment variable YAMPT_ESMTOOL names an esmtool.exe, otherwise it
reports "skipped" (no case asserts on it).
Usage:
  py scripts/yeditor-e2e-tests/run_qa_work_editor_cases.py [--only B1,B2] [--list] [--config Release] [--keep] [--work DIR]
Results: <work>\\results.json, one line per QA case on stdout. Exit code 0 when every case passes. Long runs: use
scripts/background-runner.
"""
import argparse
import json
import os
import subprocess
import sys
import time
import traceback

script_dir = os.path.dirname(os.path.abspath(__file__))
repo_root = os.path.dirname(os.path.dirname(script_dir))
sys.path.insert(0, script_dir)
sys.path.insert(0, os.path.join(repo_root, "scripts", "test-runners"))
import qa_plugin_reader as esp  # noqa: E402
import run_dump_state_tests as dump  # noqa: E402
from e2e_workbench import workbench_t  # noqa: E402
from yeditor_actions import step_error_t, yeditor_app_t  # noqa: E402

yeditor_log = os.path.join(os.environ.get("TEMP", "."), "yEditor.log")
esmtool_path = os.environ.get("YAMPT_ESMTOOL", "")
patch_name = dump.MERGED
persistent_flag = 0x400
fog_fix_density = 0.01


class qa_failure_t(Exception):
    pass


def expect(condition, message):
    if not condition:
        raise qa_failure_t(message)


def expect_equal(actual, wanted, what):
    if actual != wanted:
        raise qa_failure_t(f"{what}: expected {wanted!r}, got {actual!r}")


class qa_bench_t:
    def __init__(self, bench):
        self.work_dir = bench.work_dir
        self.app_dir = bench.app_dir
        self.exe_path = bench.exe_path("yEditor.exe")
        self.cases_dir = os.path.join(bench.work_dir, "cases")
        os.makedirs(self.cases_dir, exist_ok=True)
        self.app = yeditor_app_t(self.exe_path, bench.work_dir)

    def scenario(self, name):
        folder = os.path.join(self.cases_dir, name)
        if os.path.isdir(folder):
            for directory, _, filenames in os.walk(folder, topdown=False):
                for filename in filenames:
                    os.remove(os.path.join(directory, filename))
                os.rmdir(directory)
        return dump.Scenario(self.cases_dir, self.exe_path, name)

    def write_settings(self, rules_text):
        ini_path = os.path.join(self.app_dir, "yEditor.ini")
        if os.path.exists(ini_path):
            os.remove(ini_path)
        lines = ["[Editor]", "DisplayCodepage=1252", "", "[merge]"]
        if rules_text:
            value = rules_text.replace("\\", "\\\\").replace("\n", "\\n") + "\\n"
            lines.append("excludes=" + (f'"{value}"' if "," in value else value))
        with open(ini_path, "w", encoding="utf-8") as handle:
            handle.write("\n".join(lines) + "\n")

    def read_rules(self):
        ini_path = os.path.join(self.app_dir, "yEditor.ini")
        with open(ini_path, encoding="utf-8") as handle:
            return [line.strip() for line in handle if line.startswith("excludes=")]

    def start(self, scenario, rules_text):
        self.write_settings(rules_text)
        if os.path.exists(yeditor_log):
            os.remove(yeditor_log)
        self.app.launch()
        self.app.open_folder(str(scenario.plugins), len(list(scenario.plugins.glob("*.es[mp]"))))

    def finish(self, scenario):
        time.sleep(1.5)
        log_text = open(yeditor_log, encoding="utf-8", errors="replace").read() if os.path.exists(yeditor_log) else ""
        (scenario.folder / "yEditor.log").write_text(log_text, encoding="utf-8")
        self.app.close()
        self.app.stop_snapshot_instances()
        return log_text

    def generate(self, scenario, rules_text, before_patch=None):
        """Open the folder in the window, optionally run UI steps, click Create Merged Patch, return the patch."""
        patch_path = str(scenario.plugins / patch_name)
        self.start(scenario, rules_text)
        try:
            if before_patch:
                before_patch(self.app)
            self.app.create_merged_patch(patch_path)
        finally:
            log_text = self.finish(scenario)
        return esp.read_plugin(patch_path), log_text

    def dump_state(self, scenario, records, merge=True):
        scenario.ini = os.path.join(self.app_dir, "yEditor.ini")
        arguments = ["--merge"] if merge else []
        for record_type, record_id in records:
            arguments += ["--record", f"{record_type}:{record_id}"]
        arguments += ["--folder", str(scenario.plugins)]
        return scenario.run(arguments)


def plugin_set_fixes(bench, name):
    scenario = bench.scenario(name)
    scenario.add_plugin("yit_f.esm", dump.header() + dump.fog_cell("Fog Cell") + dump.summon_creature("clannfear_summon")
                        + dump.exterior_cell("Old Name", 3, 4))
    scenario.add_plugin("yit_f2.esp", dump.header(["yit_f.esm"]) + dump.exterior_cell("New Name", 3, 4))
    scenario.add_plugin("yit_f3.esp", dump.header(["yit_f.esm"]) + dump.exterior_cell("", 3, 4))
    return scenario


def fixes_state(records, log_text):
    fog_cell = esp.find_cell(records, name="Fog Cell")
    exterior = esp.find_cell(records, grid=(3, 4))
    summon = [record for record in esp.find_records(records, "CREA") if esp.record_name(record) == "clannfear_summon"]
    return {
        "fog": esp.fog_density(fog_cell) if fog_cell else None,
        "exterior_name": esp.record_name(exterior) if exterior else None,
        "summon_persistent": bool(summon and summon[0]["flags"] & persistent_flag),
        "log_fog": "fog fix:" in log_text,
        "log_summon": "summon fix:" in log_text,
        "log_cell_name": "cell name fix:" in log_text,
    }


def case_b1(bench):
    state = fixes_state(*bench.generate(plugin_set_fixes(bench, "B1"), ""))
    expect_equal(state["fog"], fog_fix_density, "B1 fog density")
    expect_equal(state["exterior_name"], "New Name", "B1 exterior cell name")
    expect(state["summon_persistent"], "B1 summon creature not persistent")
    expect(state["log_fog"] and state["log_summon"] and state["log_cell_name"], f"B1 log lines missing: {state}")
    return state


def case_b2(bench):
    records, log_text = bench.generate(plugin_set_fixes(bench, "B2"), "type:CELL")
    state = fixes_state(records, log_text)
    expect_equal(len(esp.find_records(records, "CELL")), 0, "B2 CELL records in patch")
    expect(state["summon_persistent"], "B2 summon fix missing")
    expect(not state["log_fog"] and not state["log_cell_name"], f"B2 log shows cell fixes: {state}")
    return state


def case_b3(bench):
    state = fixes_state(*bench.generate(plugin_set_fixes(bench, "B3"), "type:CREA"))
    expect(not state["summon_persistent"], "B3 summon fix present")
    expect_equal(state["fog"], fog_fix_density, "B3 fog density")
    expect_equal(state["exterior_name"], "New Name", "B3 exterior cell name")
    return state


def case_b4(bench):
    scenario = plugin_set_fixes(bench, "B4")

    def exclude_through_menu(app):
        app.open_record(r"\] yit_f\.esm$", r"^Cell \[\d+\]$", r"^Fog Cell$")
        app.nav_menu(r"^Fog Cell$", "Exclude Record from Merged Patch")

    records, log_text = bench.generate(scenario, "", exclude_through_menu)
    state = fixes_state(records, log_text)
    expect(state["fog"] is None, f"B4 fog cell still in patch: {state}")
    expect_equal(state["exterior_name"], "New Name", "B4 exterior cell name")
    expect(state["summon_persistent"], "B4 summon fix missing")
    return {"state": state, "ini_rules": bench.read_rules()}


def case_b5(bench):
    state = fixes_state(*bench.generate(plugin_set_fixes(bench, "B5"), "id:^GRID\\[3,4\\]$"))
    expect(state["exterior_name"] is None, f"B5 exterior cell in patch: {state}")
    expect_equal(state["fog"], fog_fix_density, "B5 fog density")
    return state


def case_b6(bench):
    state = fixes_state(*bench.generate(plugin_set_fixes(bench, "B6"), "id:^new name$"))
    expect_equal(state["exterior_name"], "New Name", "B6 rule on the cell name matched the exterior cell")
    return state


owner_ref = (2 << 24) | 1


def plugin_set_owner(bench, name):
    scenario = bench.scenario(name)
    first_master, second_master = "yit_m1.esm", "yit_m2.esm"
    scenario.add_plugin(first_master, dump.header())
    scenario.add_plugin(second_master, dump.header() + dump.interior_cell("Ref Cell", dump.ref(1, "chest", "owner_m2")))
    scenario.add_plugin("yit_b.esp", dump.header([first_master, second_master])
                        + dump.interior_cell("Ref Cell", dump.ref(owner_ref, "chest", "owner_m2")))
    scenario.add_plugin("yit_x.esp", dump.header([first_master, second_master])
                        + dump.interior_cell("Ref Cell", dump.ref(owner_ref, "chest", "owner_x")))
    scenario.add_plugin("yit_c.esp", dump.header([first_master, second_master, "yit_b.esp"])
                        + dump.interior_cell("Ref Cell", dump.ref(owner_ref, "chest", "owner_m2")))
    return scenario


def owner_state(records):
    patch_masters = esp.masters_of(records)
    cell = esp.find_cell(records, name="Ref Cell")
    references = esp.cell_references(cell) if cell else []
    placed_by = []
    for reference in references:
        master_byte = reference["frmr"] >> 24
        placed_by.append(patch_masters[master_byte - 1] if 0 < master_byte <= len(patch_masters) else f"byte {master_byte}")
    return {"masters": patch_masters, "references": references, "placed_by": placed_by}


def case_c1_c3(bench):
    scenario = plugin_set_owner(bench, "C1")
    records, _ = bench.generate(scenario, "")
    state = owner_state(records)
    expect_equal(len(state["references"]), 1, "C1 references in merged cell")
    expect_equal(state["references"][0]["owner"], "owner_x", "C1 merged owner")
    expect_equal(state["placed_by"], ["yit_m2.esm"], "C3 file named by the master number")
    return state


def case_c2_c6(bench):
    scenario = plugin_set_owner(bench, "C2")
    run = bench.dump_state(scenario, [("CELL", "Ref Cell")])
    record = run.record("CELL", "Ref Cell")
    chest = dump.only_row(record, "#1 chest")
    frmr = dump.child_row(chest, "FRMR - Object Reference")
    labels = {header: value for header, value in zip(record["columns"], frmr["values"]) if value}
    expect(labels, "C2 no reference labels")
    for header, label in labels.items():
        expect(label.startswith("yit_m2.esm, master "), f"C2 label of {header}: {label!r}")
        expect(label.split(", ref ")[1].isdigit(), f"C2 label has no ref number: {label!r}")
    master_numbers = {label.split(", ")[1] for label in labels.values()}
    expect(len(master_numbers) > 1, f"C6 setup has the same master number in every column: {labels}")
    expect_equal(frmr["row_conflict"], "no_conflict", "C6 row_conflict of the reference row")
    conflicting = {"conflict_wins", "conflict_loses"}
    expect(not conflicting & set(frmr.get("cell_conflict", [])), f"C6 cell_conflict flags of the reference row: {frmr.get('cell_conflict')}")
    return {"labels": labels, "row_conflict": frmr["row_conflict"], "cell_conflict": frmr.get("cell_conflict")}


def case_c5(bench):
    records, _ = bench.generate(plugin_set_owner(bench, "C5"), "file:yit_m2.esm")
    state = owner_state(records)
    expect("yit_m2.esm" not in state["masters"], f"C5 excluded file is a master: {state['masters']}")
    expect_equal(state["references"], [], "C5 references in merged cell")
    return state


def plugin_set_npc(bench, name):
    scenario = bench.scenario(name)
    masters = ["yit_m.esm"]
    scenario.add_plugin("yit_m.esm", dump.header() + dump.npc("guard", "Guard", 0) + dump.npc("other_npc", "Other", 0))
    scenario.add_plugin("yit_a.esp", dump.header(masters) + dump.npc("guard", "Renamed By A", 0x1) + dump.npc("other_npc", "Other", 0x1))
    scenario.add_plugin("yit_b.esp", dump.header(masters) + dump.npc("guard", "Guard", 0x2) + dump.npc("other_npc", "Other", 0x2))
    scenario.add_plugin("yit_c.esp", dump.header(masters) + dump.npc("guard", "Guard", 0x4) + dump.npc("other_npc", "Other", 0x4))
    return scenario


def npc_state(records):
    state = {}
    for record in esp.find_records(records, "NPC_"):
        flag = esp.first_sub(record, "FLAG")
        fnam = esp.first_sub(record, "FNAM")
        state[esp.record_name(record)] = {
            "name": esp.text_of(fnam) if fnam is not None else None,
            "flag": int.from_bytes(flag, "little") if flag is not None else None,
        }
    return {"npcs": state, "masters": esp.masters_of(records)}


def case_d0(bench):
    state = npc_state(bench.generate(plugin_set_npc(bench, "D0"), "")[0])
    expect_equal(state["npcs"]["guard"], {"name": "Renamed By A", "flag": 7}, "D0 guard")
    expect_equal(state["npcs"]["other_npc"]["flag"], 7, "D0 other_npc flag")
    return state


def case_d1(bench, name="D1", rule="file:yit_a.esp"):
    state = npc_state(bench.generate(plugin_set_npc(bench, name), rule)[0])
    expect_equal(state["npcs"]["guard"], {"name": "Guard", "flag": 6}, f"{name} guard")
    expect_equal(state["npcs"]["other_npc"]["flag"], 6, f"{name} other_npc flag")
    expect("yit_a.esp" not in [master.lower() for master in state["masters"]], f"{name} masters {state['masters']}")
    return state


def case_d2(bench):
    return case_d1(bench, "D2", "file:YIT_A.ESP")


def case_d3(bench):
    state = npc_state(bench.generate(plugin_set_npc(bench, "D3"), "id:^guard$")[0])
    expect("guard" not in state["npcs"], f"D3 guard still merged: {state}")
    expect_equal(state["npcs"]["other_npc"]["flag"], 7, "D3 other_npc flag")
    return state


def case_d4(bench):
    state = npc_state(bench.generate(plugin_set_npc(bench, "D4"), "type:NPC_")[0])
    expect_equal(state["npcs"], {}, "D4 NPC_ records in patch")
    return state


def case_d5(bench):
    state = npc_state(bench.generate(plugin_set_npc(bench, "D5"), "sub:NPC_:FNAM")[0])
    expect_equal(state["npcs"]["guard"], {"name": None, "flag": 7}, "D5 guard")
    expect_equal(state["npcs"]["other_npc"], {"name": None, "flag": 7}, "D5 other_npc")
    return state


grass_cell = (5, 5)


def plugin_set_groundcover(bench, name):
    scenario = bench.scenario(name)
    scenario.add_plugin("yit_land.esm", dump.header() + dump.exterior_cell("Land", *grass_cell))
    own_object = 7
    scenario.add_plugin("yit_rename.esp", dump.header(["yit_land.esm"]) + dump.exterior_cell("Renamed Land", *grass_cell))
    scenario.add_plugin("yit_grass.esp", dump.header(["yit_land.esm"])
                        + dump.record("CELL", dump.sub("NAME", dump.zstr("Land")) + dump.sub("DATA", dump.cell_data(0, *grass_cell))
                                      + dump.ref(own_object, "grass_tuft")))
    return scenario


def run_esmtool(patch_path):
    if not esmtool_path or not os.path.exists(esmtool_path):
        return {"status": "skipped", "reason": "YAMPT_ESMTOOL not set or esmtool.exe not found"}
    done = subprocess.run([esmtool_path, "dump", patch_path], capture_output=True, text=True, timeout=120)
    output = done.stdout + done.stderr
    return {"status": "ok" if done.returncode == 0 and "nknown" not in output else "fail", "exit": done.returncode,
            "unknown_lines": [line for line in output.splitlines() if "nknown" in line][:5]}


def case_d6(bench):
    control, _ = bench.generate(plugin_set_groundcover(bench, "D6_control"), "")
    control_masters = esp.masters_of(control)
    expect("yit_grass.esp" in control_masters, f"D6 setup vacuous, control masters {control_masters}")
    scenario = plugin_set_groundcover(bench, "D6")
    records, _ = bench.generate(scenario, "file:yit_grass.esp")
    masters = esp.masters_of(records)
    expect("yit_grass.esp" not in masters, f"D6 groundcover is a master: {masters}")
    return {"control_masters": control_masters, "masters": masters,
            "esmtool": run_esmtool(str(scenario.plugins / patch_name))}


def plugin_set_armor(bench, name):
    scenario = bench.scenario(name)
    helm, cuirass, boots = (1, "a_helm"), (3, "a_cuirass", "a_cuirass_f"), (7, "a_boots")

    def both(parts):
        return dump.wearable("ARMO", parts) + dump.wearable("CLOT", parts)

    scenario.add_plugin("yit_w.esm", dump.header() + both([helm, cuirass, boots]))
    scenario.add_plugin("yit_w1.esp", dump.header(["yit_w.esm"]) + both([helm, (3, "b_cuirass", "a_cuirass_f")]))
    scenario.add_plugin("yit_w2.esp", dump.header(["yit_w.esm"]) + both([helm, (3, "a_cuirass", "c_cuirass_f"), boots, (9, "a_new")]))
    scenario.add_plugin("yit_w3.esp", dump.header(["yit_w.esm"]) + both([boots, cuirass, helm]))
    return scenario


def case_e1_e3(bench):
    scenario = plugin_set_armor(bench, "E1")
    records, _ = bench.generate(scenario, "")
    state = {}
    for record_type in ("ARMO", "CLOT"):
        found = esp.find_records(records, record_type)
        expect_equal(len(found), 1, f"E {record_type} records in patch")
        parts = {slot: (male, female) for slot, male, female in esp.body_parts(found[0])}
        state[record_type] = parts
        expect(7 not in parts, f"E1 {record_type} removed part still present: {parts}")
        expect_equal(parts.get(9), ("a_new", None), f"E2 {record_type} added part")
        expect_equal(parts.get(3), ("b_cuirass", "c_cuirass_f"), f"E3 {record_type} merged cuirass")
    state["esmtool"] = run_esmtool(str(scenario.plugins / patch_name))
    return state


def case_e4_e5(bench):
    scenario = plugin_set_armor(bench, "E4")
    scenario.add_plugin("yit_w4.esp", dump.header(["yit_w.esm"]) + dump.wearable("ARMO", [(1, "a_helm"), (7,)])
                        + dump.wearable("CLOT", [(1, "a_helm"), (7,)]))
    run = bench.dump_state(scenario, [("ARMO", "test_item"), ("CLOT", "test_item")])
    state = {}
    for record_type in ("ARMO", "CLOT"):
        record = run.record(record_type, "test_item")
        slots = {}
        for part in [row for row in record["rows"] if row["label"].startswith("Body Part #")]:
            indx = dump.child_row(part, "INDX - Armor Index")
            shown = {text for text in indx["values"] if text}
            expect_equal(len(shown), 1, f"E4 {record_type} slot texts in one row {indx['values']}")
            slot = shown.pop()
            expect(slot not in slots, f"E4 {record_type} slot {slot} in two rows")
            slots[slot] = {"row_conflict": part["row_conflict"], "indx_conflict": indx["row_conflict"]}
        state[record_type] = slots
        expect_equal(slots["Hair"]["row_conflict"], "no_conflict", f"E4 {record_type} unchanged part")
        boots_row = [row for row in record["rows"] if row["label"].startswith("Body Part #")
                     and dump.cell(record, dump.child_row(row, "INDX - Armor Index"), "yit_w4.esp") == "Left Hand"]
        expect_equal(len(boots_row), 1, f"E5 {record_type} INDX-only part lines up with its slot")
        expect(dump.cell(record, dump.child_row(boots_row[0], "INDX - Armor Index"), "yit_w.esm") == "Left Hand",
               f"E5 {record_type} master column in the same row")
    return state


npc_plugin_names = ["yit_m.esm", "yit_a.esp", "yit_b.esp", "yit_c.esp"]


def npc_plugin_bytes():
    masters = ["yit_m.esm"]
    return {
        "yit_m.esm": dump.header() + dump.npc("guard", "Guard", 0) + dump.npc("other_npc", "Other", 0),
        "yit_a.esp": dump.header(masters) + dump.npc("guard", "Renamed By A", 0x1) + dump.npc("other_npc", "Other", 0x1),
        "yit_b.esp": dump.header(masters) + dump.npc("guard", "Guard", 0x2) + dump.npc("other_npc", "Other", 0x2),
        "yit_c.esp": dump.header(masters) + dump.npc("guard", "Guard", 0x4) + dump.npc("other_npc", "Other", 0x4),
    }


def write_bytes(path, content):
    os.makedirs(os.path.dirname(path), exist_ok=True)
    with open(path, "wb") as handle:
        handle.write(content)


def load_through_menu(bench, menu_path, dialog_title, target_path, expected_plugins):
    bench.write_settings("")
    if os.path.exists(yeditor_log):
        os.remove(yeditor_log)
    bench.app.launch()
    from yeditor_actions import act
    act("menu", r"^yEditor($| - )", menu_path)
    act("dialog_path", dialog_title, target_path)
    bench.app.wait_status(rf"^{expected_plugins} plugins?, ", 60)


def finish_mode(bench, scenario, patch_path):
    try:
        bench.app.create_merged_patch(patch_path)
    finally:
        bench.finish(scenario)
    return npc_state(esp.read_plugin(patch_path))


def case_f1_folder(bench):
    scenario = bench.scenario("F1_folder")
    for name, content in npc_plugin_bytes().items():
        scenario.add_plugin(name, content)
    records, _ = bench.generate(scenario, "")
    state = npc_state(records)
    expect_equal(state["npcs"]["guard"], {"name": "Renamed By A", "flag": 7}, "F1 folder guard")
    return state


def case_f1_mo2(bench):
    scenario = bench.scenario("F1_mo2")
    root = str(scenario.folder / "mo2")
    stamp_order = list(npc_plugin_bytes().items())
    for name, content in stamp_order:
        write_bytes(os.path.join(root, "mods", "mod_" + name.split(".")[0], name), content)
    profile = os.path.join(root, "profiles", "qa_profile")
    write_bytes(os.path.join(profile, "loadorder.txt"), ("\n".join(npc_plugin_names) + "\n").encode())
    modlist = "".join(f"+mod_{name.split('.')[0]}\n" for name in npc_plugin_names)
    write_bytes(os.path.join(profile, "modlist.txt"), modlist.encode())
    os.makedirs(os.path.join(root, "overwrite"), exist_ok=True)
    patch_path = os.path.join(root, "overwrite", patch_name)
    load_through_menu(bench, "File->Open MO2 Profile", r"^Select MO2 Profile Folder$", profile, len(npc_plugin_names))
    state = finish_mode(bench, scenario, patch_path)
    expect_equal(state["npcs"]["guard"], {"name": "Renamed By A", "flag": 7}, "F1 mo2 guard")
    return {"patch": patch_path, **state}


def case_f1_openmw(bench):
    scenario = bench.scenario("F1_openmw")
    root = str(scenario.folder / "openmw")
    data_dir = os.path.join(root, "datafiles")
    for name, content in npc_plugin_bytes().items():
        write_bytes(os.path.join(data_dir, name), content)
    os.makedirs(os.path.join(root, "data"), exist_ok=True)
    config = f'data="{data_dir.replace(chr(92), "/")}"\n' + "".join(f"content={name}\n" for name in npc_plugin_names)
    write_bytes(os.path.join(root, "openmw.cfg"), config.encode())
    patch_path = os.path.join(root, "data", patch_name)
    load_through_menu(bench, "File->Open OpenMW Config", r"^Select openmw\.cfg$",
                      os.path.join(root, "openmw.cfg"), len(npc_plugin_names))
    state = finish_mode(bench, scenario, patch_path)
    expect_equal(state["npcs"]["guard"], {"name": "Renamed By A", "flag": 7}, "F1 openmw guard")
    return {"patch": patch_path, **state}


def case_f2(bench):
    from yeditor_actions import act, main_window, poll, regenerate_dialog
    import ui_driver
    scenario = bench.scenario("F2")
    for name, content in npc_plugin_bytes().items():
        scenario.add_plugin(name, content)
    patch_path = str(scenario.plugins / patch_name)
    bench.start(scenario, "")
    try:
        bench.app.create_merged_patch(patch_path)
        first = esp.read_plugin(patch_path)
        stamp = bench.app.file_stamp(patch_path)
        act("click", main_window, "Create Merged Patch", type="Button", mouse=True)
        dialog = poll("regenerate prompt", lambda: ui_driver.find_window(regenerate_dialog, 2), 20)
        expect(dialog is not None, "F2 second run did not ask to regenerate")
        act("keys", regenerate_dialog, "%y")
        poll("second save", lambda: bench.app.file_stamp(patch_path) != stamp, 120, 1.0)
        time.sleep(1.0)
        second = esp.read_plugin(patch_path)
    finally:
        bench.finish(scenario)
    summary = lambda records: [(record["type"], esp.record_name(record), record["subs"]) for record in records]
    expect_equal(summary(second), summary(first), "F2 records after the second run")
    return {"records": len(second)}


cases = {
    "B1": case_b1, "B2": case_b2, "B3": case_b3, "B4": case_b4, "B5": case_b5, "B6": case_b6,
    "C1,C3": case_c1_c3, "C2,C6": case_c2_c6, "C5": case_c5,
    "D0": case_d0, "D1": case_d1, "D2": case_d2, "D3": case_d3, "D4": case_d4, "D5": case_d5, "D6": case_d6,
    "E1,E2,E3,E6": case_e1_e3, "E4,E5": case_e4_e5,
    "F1a": case_f1_folder, "F1b": case_f1_mo2, "F1c": case_f1_openmw, "F2": case_f2,
}


def run_case(bench, name, function):
    started = time.time()
    try:
        detail = function(bench)
        return {"result": "pass", "seconds": round(time.time() - started, 1), "detail": detail}
    except qa_failure_t as failure:
        return {"result": "fail", "seconds": round(time.time() - started, 1), "reason": str(failure)}
    except (step_error_t, dump.CaseFailure) as error:
        return {"result": "error", "seconds": round(time.time() - started, 1), "reason": f"{type(error).__name__}: {error}"}
    except Exception as error:
        return {"result": "error", "seconds": round(time.time() - started, 1),
                "reason": f"{type(error).__name__}: {error} {traceback.format_exc(limit=-3)}"}
    finally:
        bench.app.stop_snapshot_instances()


def run_selected_cases(bench, wanted):
    results = {}
    for name, function in cases.items():
        if wanted and not wanted & set(name.split(",")):
            continue
        outcome = run_case(bench, name, function)
        results[name] = outcome
        print(f"{name}: {outcome['result']} {outcome.get('reason', '')}", flush=True)
    results_path = os.path.join(bench.work_dir, "results.json")
    merged = {}
    if os.path.exists(results_path):
        with open(results_path, encoding="utf-8") as handle:
            merged = json.load(handle)
    merged.update(results)
    with open(results_path, "w", encoding="utf-8") as handle:
        json.dump(merged, handle, indent=1, ensure_ascii=False, default=str)
    return 1 if any(outcome["result"] != "pass" for outcome in results.values()) else 0


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--only")
    parser.add_argument("--list", action="store_true")
    parser.add_argument("--config", default="Release")
    parser.add_argument("--keep", action="store_true")
    parser.add_argument("--work")
    arguments = parser.parse_args()
    sys.stdout.reconfigure(errors="replace")
    if arguments.list:
        print("\n".join(cases))
        return 0
    wanted = {part.strip() for part in arguments.only.split(",")} if arguments.only else None
    shared = workbench_t(arguments.config, arguments.keep)
    shared.requested_dir = arguments.work
    with shared:
        return run_selected_cases(qa_bench_t(shared), wanted)


if __name__ == "__main__":
    sys.exit(main())