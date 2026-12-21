#!/usr/bin/env python3
"""Integration tests for `yEditor.exe --dump-state`.

Builds synthetic plugins in a temp folder, writes a test yEditor.ini (and a "Merged Patch.esp.locks" file where a
case needs one), runs the real yEditor.exe headless and checks specific values in the JSON it writes, plus the exit
code and that nothing is written next to the plugins. The temp folder is removed at the end.

    python scripts/test-runners/run_dump_state_tests.py [--config Debug|Release] [--case NAME ...] [--keep] [--self-check]

--self-check runs every case a second time with its key expectations deliberately wrong. Each case must fail then,
which shows the assertions can fail.
"""

import argparse
import json
import os
import shutil
import struct
import subprocess
import sys
import tempfile
import traceback
from pathlib import Path

REPO_ROOT = Path(__file__).resolve().parents[2]
MERGED = "Merged Patch.esp"
WARNING_SIGN = "\u26a0"


class CaseFailure(Exception):
    pass


# ---------------------------------------------------------------------------------------------------------------
# Plugin builders (TES3 records, little endian)
# ---------------------------------------------------------------------------------------------------------------


def sub(sub_type, data):
    return sub_type.encode("ascii") + struct.pack("<I", len(data)) + data


def record(rec_type, subs):
    return rec_type.encode("ascii") + struct.pack("<III", len(subs), 0, 0) + subs


def zstr(text):
    return text.encode("cp1252") + b"\0"


def u32(value):
    return struct.pack("<I", value)


def header(masters=()):
    body = sub("HEDR", bytes(300))
    for master in masters:
        body += sub("MAST", zstr(master)) + sub("DATA", bytes(8))
    return record("TES3", body)


def cell_data(flags, grid_x, grid_y):
    return struct.pack("<Iii", flags, grid_x, grid_y)


def npc(npc_id, name, flag_value):
    return record("NPC_", sub("NAME", zstr(npc_id)) + sub("FNAM", zstr(name)) + sub("FLAG", u32(flag_value)))


def interior_cell(name, refs=b""):
    return record("CELL", sub("NAME", zstr(name)) + sub("DATA", cell_data(0x01, 0, 0)) + refs)


def exterior_cell(name, grid_x, grid_y):
    return record("CELL", sub("NAME", zstr(name)) + sub("DATA", cell_data(0x00, grid_x, grid_y)))


def fog_cell(name):
    return record(
        "CELL", sub("NAME", zstr(name)) + sub("DATA", cell_data(0x01, 0, 0)) + sub("AMBI", bytes(16))
    )


def ref(raw_frmr, object_id, owner=None):
    body = sub("FRMR", u32(raw_frmr)) + sub("NAME", zstr(object_id))
    if owner is not None:
        body += sub("ANAM", zstr(owner))
    return body + sub("DATA", bytes(24))


def summon_creature(creature_id):
    return record("CREA", sub("NAME", zstr(creature_id)))


def body_part(slot, male="", female=""):
    body = sub("INDX", bytes([slot]))
    if male:
        body += sub("BNAM", zstr(male))
    if female:
        body += sub("CNAM", zstr(female))
    return body


def wearable(rec_type, parts):
    data_type, data_size = ("AODT", 24) if rec_type == "ARMO" else ("CTDT", 12)
    body = sub("NAME", zstr("test_item")) + sub("MODL", zstr("item.nif")) + sub(data_type, bytes(data_size))
    body += b"".join(body_part(*part) for part in parts)
    return record(rec_type, body + sub("ENAM", zstr("test_enchantment")))


def lock_sidecar(rec_type, record_id, scope, sub_type, frozen):
    """The INI that merge_controller_t::save_merged_patch_locks writes: one entry of the "locks" array."""
    import base64

    lines = [
        "[locks]",
        "1\\rec_type=" + rec_type,
        "1\\record_id=" + record_id,
        "1\\scope=" + str(scope),
        "1\\sub_type=" + sub_type,
        "1\\occurrence=0",
        "1\\field_index=-1",
        "1\\bit_index=-1",
        "1\\sub_size=0",
        "1\\group_start=-1",
        "1\\group_end=-1",
        "1\\frozen=" + base64.b64encode(frozen).decode("ascii"),
        "size=1",
    ]
    return "\n".join(lines) + "\n"


# ---------------------------------------------------------------------------------------------------------------
# Scenario: one temp folder with plugins, a settings file and the output of one or more yEditor runs
# ---------------------------------------------------------------------------------------------------------------


class Run:
    def __init__(self, code, data, log):
        self.code = code
        self.data = data
        self.log = log

    def record(self, rec_type, record_id):
        for entry in self.data["records"]:
            if entry["type"] == rec_type and entry["id"] == record_id:
                return entry
        raise CaseFailure("record %s:%s is not in the JSON" % (rec_type, record_id))


class Scenario:
    def __init__(self, root, exe, name):
        self.exe = exe
        self.folder = Path(root) / name
        self.plugins = self.folder / "plugins"
        self.work = self.folder / "work"
        self.plugins.mkdir(parents=True)
        self.work.mkdir()
        self.ini = self.work / "yEditor.ini"
        self._count = 0
        self._runs = 0

    def add_plugin(self, name, content):
        path = self.plugins / name
        path.write_bytes(content)
        # Open Folder orders plugins by modification time (masters first), so each file is stamped later than
        # the one before.
        self._count += 1
        stamp = 1_700_000_000 + self._count * 60
        os.utime(path, (stamp, stamp))
        return path

    def write_settings(self, **merge_values):
        lines = ["[Editor]", "DisplayCodepage=1252", "", "[merge]"]
        for key, value in merge_values.items():
            lines.append("%s=%s" % (key, value))
        self.ini.write_text("\n".join(lines) + "\n", encoding="utf-8")

    def write_locks(self, text):
        (self.plugins / (MERGED + ".locks")).write_text(text, encoding="utf-8")

    def listing(self):
        return sorted(p.name for p in self.plugins.iterdir())

    def run(self, args, settings=True, expect_json=True):
        self._runs += 1
        out = self.work / ("out%d.json" % self._runs)
        command = [str(self.exe), "--dump-state", str(out)]
        if settings:
            command += ["--settings", str(self.ini)]
        command += [str(a) for a in args]
        done = subprocess.run(
            command, cwd=str(self.work), capture_output=True, timeout=180, stdin=subprocess.DEVNULL
        )
        data = None
        if expect_json:
            if not out.exists():
                raise CaseFailure(
                    "yEditor exited with %d and wrote no JSON; stderr: %s"
                    % (done.returncode, done.stderr.decode("utf-8", "replace")[:500])
                )
            data = json.loads(out.read_text(encoding="utf-8"))
        elif out.exists():
            data = json.loads(out.read_text(encoding="utf-8"))
        return Run(done.returncode, data, (done.stdout + done.stderr).decode("utf-8", "replace"))

    def run_folder(self, records, merge=False, extra=()):
        args = list(extra)
        if merge:
            args.append("--merge")
        for rec_type, record_id in records:
            args += ["--record", "%s:%s" % (rec_type, record_id)]
        args += ["--folder", self.plugins]
        return self.run(args)

    def run_plugins(self, records, plugins, merge=False):
        args = []
        if merge:
            args.append("--merge")
        for rec_type, record_id in records:
            args += ["--record", "%s:%s" % (rec_type, record_id)]
        args += [self.plugins / p for p in plugins]
        return self.run(args)


class Context:
    """What a case gets: scenario factory and expectation helpers. In self-check mode `exp` breaks the expectation."""

    def __init__(self, root, exe, wrong):
        self._root = root
        self._exe = exe
        self.wrong = wrong
        self._scenarios = 0

    def scenario(self, name):
        return Scenario(self._root, self._exe, name)

    def exp(self, value):
        if not self.wrong:
            return value
        if isinstance(value, bool):
            return not value
        if isinstance(value, int):
            return value + 1
        if isinstance(value, str):
            return value + " (deliberately wrong)"
        if isinstance(value, list):
            return value + ["(deliberately wrong)"]
        raise TypeError("cannot break %r" % (value,))


def require(condition, message):
    if not condition:
        raise CaseFailure(message)


def equal(actual, expected, what):
    if actual != expected:
        raise CaseFailure("%s: expected %r, got %r" % (what, expected, actual))


# ---------------------------------------------------------------------------------------------------------------
# JSON readers
# ---------------------------------------------------------------------------------------------------------------


def walk(rows, depth=0):
    for row in rows:
        yield row, depth
        yield from walk(row.get("children", []), depth + 1)


def rows_of(rec):
    return [row for row, _ in walk(rec["rows"])]


def column_index(rec, plugin):
    """Index into row["values"] of the column for a plugin file name (headers read like "<icon> name.esp")."""
    for index, header_text in enumerate(rec["columns"]):
        if header_text == plugin or header_text.endswith(" " + plugin):
            return index
    raise CaseFailure("no column for %r in %r" % (plugin, rec["columns"]))


def cell(rec, row, column):
    return row["values"][column_index(rec, column)]


def find_rows(rec, label):
    return [row for row in rows_of(rec) if row["label"] == label]


def only_row(rec, label):
    found = find_rows(rec, label)
    if len(found) != 1:
        labels = [row["label"] for row in rows_of(rec)]
        raise CaseFailure("expected one row labelled %r, found %d in %r" % (label, len(found), labels))
    return found[0]


def cell_texts(rec, column):
    return [cell(rec, row, column) for row in rows_of(rec)]


# ---------------------------------------------------------------------------------------------------------------
# Cases
# ---------------------------------------------------------------------------------------------------------------

CASES = []


def case(function):
    CASES.append(function)
    return function


def has_column(rec, plugin):
    return any(h == plugin or h.endswith(" " + plugin) for h in rec["columns"])


def merged_value(rec, label):
    """The text in the merged patch column of the row with this label; "" when the patch holds nothing there."""
    if not has_column(rec, MERGED):
        return ""
    return cell(rec, only_row(rec, label), MERGED)


def child_row(row, label):
    for child in row.get("children", []):
        if child["label"] == label:
            return child
    raise CaseFailure("row %r has no child %r" % (row["label"], label))


@case
def frmr_master_resolution(ctx):
    sc = ctx.scenario("frmr_master_resolution")
    sc.write_settings()
    cell_name = "Frmr Cell"
    sc.add_plugin("yit_m.esm", header() + interior_cell(cell_name, ref(0x10, "bottle") + ref(0x11, "bottle")))
    sc.add_plugin("yit_late.esm", header())
    # yit_p1 writes its first master in capitals and loads before its second master.
    sc.add_plugin(
        "yit_p1.esp",
        header(["YIT_M.ESM", "yit_late.esm"])
        + interior_cell(cell_name, ref(0x01000010, "bottle") + ref(0x02000011, "bottle") + ref(0x05000012, "bottle")),
    )
    sc.add_plugin("yit_p2.esp", header(["yit_m.esm"]) + interior_cell(cell_name, ref(0x05000012, "bottle")))
    run = sc.run_plugins([("CELL", cell_name)], ["yit_m.esm", "yit_p1.esp", "yit_p2.esp", "yit_late.esm"])
    equal(run.code, 0, "exit code")
    rec = run.record("CELL", cell_name)
    equal(rec["found"], True, "found")

    frmr = "FRMR - Object Reference"
    frmr_rows = [row for row in rows_of(rec) if row["label"] == frmr]

    # yit_p1's reference 16 of master 1 (written YIT_M.ESM) is the object yit_m.esm places: one shared row.
    shared = [row for row in frmr_rows if cell(rec, row, "yit_m.esm") == "yit_m.esm, master 0, ref 16"]
    equal(len(shared), 1, "rows holding yit_m.esm's reference 16")
    equal(cell(rec, shared[0], "yit_p1.esp"), ctx.exp("yit_m.esm, master 1, ref 16"), "yit_p1 cell in that row")

    # The second master loads after yit_p1, so yit_p1's reference 17 is its own object in a row of its own.
    not_loaded = "yit_p1.esp, master 2, ref 17 " + WARNING_SIGN + " master not loaded before this plugin"
    own = [row for row in frmr_rows if cell(rec, row, "yit_p1.esp") == not_loaded]
    equal(len(own), 1, "rows holding the not-loaded-master reference")
    equal(cell(rec, own[0], "yit_m.esm"), "", "yit_m.esm cell in that row")
    equal(cell(rec, own[0], "yit_p2.esp"), "", "yit_p2.esp cell in that row")

    # Master byte 5 does not exist in either plugin, so each gets its own row although the raw value is the same.
    invalid_p1 = "yit_p1.esp, master 5, ref 18 " + WARNING_SIGN + " invalid master: plugin has 2 masters"
    invalid_p2 = "yit_p2.esp, master 5, ref 18 " + WARNING_SIGN + " invalid master: plugin has " + ctx.exp("1 master")
    rows_p1 = [row for row in frmr_rows if cell(rec, row, "yit_p1.esp") == invalid_p1]
    rows_p2 = [row for row in frmr_rows if cell(rec, row, "yit_p2.esp") == invalid_p2]
    equal(len(rows_p1), 1, "rows holding yit_p1's invalid master reference")
    equal(len(rows_p2), 1, "rows holding yit_p2's invalid master reference")
    require(rows_p1[0] is not rows_p2[0], "the two invalid references share a row")
    equal(cell(rec, rows_p1[0], "yit_p2.esp"), "", "yit_p2.esp cell in yit_p1's invalid row")
    equal(cell(rec, rows_p2[0], "yit_p1.esp"), "", "yit_p1.esp cell in yit_p2's invalid row")


# M.esm places guard and other_npc. A, B and C each set one FLAG bit on both, so the merge combines the bits. A also
# renames guard. Each rule is run on and off; the checks read the "Merged Patch.esp" column.
def npc_merge(ctx, name, rule):
    sc = ctx.scenario(name)
    if rule:
        sc.write_settings(excludes=rule)
    else:
        sc.write_settings()
    masters = ["yit_m.esm"]
    sc.add_plugin("yit_m.esm", header() + npc("guard", "Guard", 0) + npc("other_npc", "Other", 0))
    sc.add_plugin("yit_a.esp", header(masters) + npc("guard", "Renamed By A", 0x1) + npc("other_npc", "Other", 0x1))
    sc.add_plugin("yit_b.esp", header(masters) + npc("guard", "Guard", 0x2) + npc("other_npc", "Other", 0x2))
    sc.add_plugin("yit_c.esp", header(masters) + npc("guard", "Guard", 0x4) + npc("other_npc", "Other", 0x4))
    run = sc.run_folder([("NPC_", "guard"), ("NPC_", "other_npc")], merge=True)
    equal(run.code, 0, "exit code")
    equal(run.data["context"]["merge"]["created"], True, "merged patch created")
    return run.record("NPC_", "guard"), run.record("NPC_", "other_npc")


def npc_summary(rec, name_label="FNAM - Name"):
    return [
        merged_value(rec, name_label),
        merged_value(rec, "Female"),
        merged_value(rec, "Essential"),
        merged_value(rec, "Respawn"),
    ]


@case
def merge_exclusion_file(ctx):
    guard, other = npc_merge(ctx, "excl_file_off", "")
    equal(npc_summary(guard), ["Renamed By A", "Yes", "Yes", "Yes"], "guard without the rule")
    equal(npc_summary(other), ["Other", "Yes", "Yes", "Yes"], "other_npc without the rule")

    guard, other = npc_merge(ctx, "excl_file_on", "file:yit_a.esp")
    equal(npc_summary(guard), ctx.exp(["Guard", "No", "Yes", "Yes"]), "guard with yit_a.esp excluded")
    equal(npc_summary(other), ["Other", "No", "Yes", "Yes"], "other_npc with yit_a.esp excluded")


@case
def merge_exclusion_record_id(ctx):
    guard, other = npc_merge(ctx, "excl_id_off", "")
    equal(npc_summary(guard), ["Renamed By A", "Yes", "Yes", "Yes"], "guard without the rule")

    guard, other = npc_merge(ctx, "excl_id_on", "id:^guard$")
    equal(npc_summary(guard), ["", "", "", ""], "guard with its ID excluded")
    equal(npc_summary(other), ctx.exp(["Other", "Yes", "Yes", "Yes"]), "other_npc with guard excluded")


@case
def merge_exclusion_record_type(ctx):
    guard, other = npc_merge(ctx, "excl_type_off", "")
    equal(npc_summary(other), ["Other", "Yes", "Yes", "Yes"], "other_npc without the rule")

    guard, other = npc_merge(ctx, "excl_type_on", "type:NPC_")
    equal(npc_summary(guard), ["", "", "", ""], "guard with NPC_ excluded")
    equal(npc_summary(other), ctx.exp(["", "", "", ""]), "other_npc with NPC_ excluded")


@case
def merge_exclusion_sub_record(ctx):
    guard, other = npc_merge(ctx, "excl_sub_off", "")
    equal(npc_summary(guard), ["Renamed By A", "Yes", "Yes", "Yes"], "guard without the rule")

    guard, other = npc_merge(ctx, "excl_sub_on", "sub:NPC_:FNAM")
    excluded = "[Excluded] FNAM - Name"
    equal(npc_summary(guard, excluded), ctx.exp(["", "Yes", "Yes", "Yes"]), "guard with NPC_ FNAM excluded")
    equal(npc_summary(other, excluded), ["", "Yes", "Yes", "Yes"], "other_npc with NPC_ FNAM excluded")


# Every fix writes a record into the merged patch that no merge would write on its own:
#   fog fix: Fog Cell (interior, no fog) gets fog density 0.01
#   summon fix: clannfear_summon gets the Persistent record flag
#   cell name fix: an exterior cell renamed by one plugin and renamed back by a later one keeps the new name
def fixes_run(ctx, name, rule):
    sc = ctx.scenario(name)
    if rule:
        sc.write_settings(excludes=rule)
    else:
        sc.write_settings()
    sc.add_plugin(
        "yit_f.esm",
        header() + fog_cell("Fog Cell") + summon_creature("clannfear_summon") + exterior_cell("Old Name", 3, 4),
    )
    sc.add_plugin("yit_f2.esp", header(["yit_f.esm"]) + exterior_cell("New Name", 3, 4))
    sc.add_plugin("yit_f3.esp", header(["yit_f.esm"]) + exterior_cell("Old Name", 3, 4))
    run = sc.run_folder([("CELL", "Fog Cell"), ("CREA", "clannfear_summon"), ("CELL", "GRID[3,4]")], merge=True)
    equal(run.code, 0, "exit code")
    fog = merged_value(run.record("CELL", "Fog Cell"), "Fog Density")
    summon = merged_value(run.record("CREA", "clannfear_summon"), "Persistent")
    cell_name = merged_value(run.record("CELL", "GRID[3,4]"), "NAME - ID")
    return fog, summon, cell_name


@case
def merge_fixes(ctx):
    equal(fixes_run(ctx, "fix_all", ""), ("0.0100", "Yes", ctx.exp("New Name")), "fixes with no exclusion")
    equal(fixes_run(ctx, "fix_cell_excluded", "type:CELL"), ("", "Yes", ""), "fixes with CELL excluded")
    equal(fixes_run(ctx, "fix_crea_excluded", "type:CREA"), ("0.0100", "", "New Name"), "fixes with CREA excluded")


@case
def merged_cell_reference_owner(ctx):
    sc = ctx.scenario("ref_owner")
    sc.write_settings()
    m1, m2 = "yit_m1.esm", "yit_m2.esm"
    owner_ref = (2 << 24) | 1
    sc.add_plugin(m1, header())
    sc.add_plugin(m2, header() + interior_cell("Ref Cell", ref(1, "chest", "owner_m2")))
    sc.add_plugin("yit_b.esp", header([m1, m2]) + interior_cell("Ref Cell", ref(owner_ref, "chest", "owner_m2")))
    sc.add_plugin("yit_x.esp", header([m1, m2]) + interior_cell("Ref Cell", ref(owner_ref, "chest", "owner_x")))
    sc.add_plugin(
        "yit_c.esp", header([m1, m2, "yit_b.esp"]) + interior_cell("Ref Cell", ref(owner_ref, "chest", "owner_m2"))
    )
    run = sc.run_folder([("CELL", "Ref Cell")], merge=True)
    equal(run.code, 0, "exit code")
    rec = run.record("CELL", "Ref Cell")
    chest = only_row(rec, "#1 chest")
    # yit_x changes the owner, yit_c (the last plugin) changes it back; the earlier change reaches the merged patch.
    equal(cell(rec, child_row(chest, "ANAM - Owner"), MERGED), ctx.exp("owner_x"), "merged owner")
    # yit_m1 has no cell, so the merged patch lists yit_m2.esm as its first master.
    equal(
        cell(rec, child_row(chest, "FRMR - Object Reference"), MERGED),
        "yit_m2.esm, master 1, ref 1",
        "merged reference label",
    )


def armor_scenario(ctx, rec_type):
    sc = ctx.scenario("parts_" + rec_type)
    sc.write_settings()
    helm, cuirass, boots = (1, "a_helm"), (3, "a_cuirass", "a_cuirass_f"), (7, "a_boots")
    # yit_w1 removes the boots and changes the cuirass BNAM; yit_w2 changes the cuirass CNAM and adds a part;
    # yit_w3 (the last plugin) is the master's parts in another order.
    sc.add_plugin("yit_w.esm", header() + wearable(rec_type, [helm, cuirass, boots]))
    sc.add_plugin("yit_w1.esp", header(["yit_w.esm"]) + wearable(rec_type, [helm, (3, "b_cuirass", "a_cuirass_f")]))
    sc.add_plugin(
        "yit_w2.esp",
        header(["yit_w.esm"]) + wearable(rec_type, [helm, (3, "a_cuirass", "c_cuirass_f"), boots, (9, "a_new")]),
    )
    sc.add_plugin("yit_w3.esp", header(["yit_w.esm"]) + wearable(rec_type, [boots, cuirass, helm]))
    run = sc.run_folder([(rec_type, "test_item")], merge=True)
    equal(run.code, 0, "exit code")
    return run.record(rec_type, "test_item")


@case
def armor_clothing_parts(ctx):
    for rec_type in ("ARMO", "CLOT"):
        rec = armor_scenario(ctx, rec_type)
        parts = [row for row in rec["rows"] if row["label"].startswith("Body Part #")]
        slot_texts = {}
        for part in parts:
            indx = child_row(part, "INDX - Armor Index")
            shown = [text for text in indx["values"] if text]
            # Every column that has the part shows the same slot: the parts line up by body slot.
            require(len(set(shown)) == 1, "%s: slots differ within a row: %r" % (rec_type, indx["values"]))
            slot_texts[shown[0]] = part

        merged_slots = sorted(
            cell(rec, child_row(part, "INDX - Armor Index"), MERGED) for part in parts
        )
        merged_slots = [text for text in merged_slots if text]
        # The removed part (boots, "Left Hand") is gone, the added part ("Left Wrist") is there.
        equal(merged_slots, ctx.exp(["Cuirass", "Hair", "Left Wrist"]), rec_type + ": merged slots")

        cuirass = slot_texts["Cuirass"]
        equal(cell(rec, child_row(cuirass, "BNAM - Male Part Name"), MERGED), "b_cuirass", rec_type + ": merged BNAM")
        equal(
            cell(rec, child_row(cuirass, "CNAM - Female Part Name"), MERGED), "c_cuirass_f", rec_type + ": merged CNAM"
        )
        equal(cell(rec, child_row(slot_texts["Left Wrist"], "BNAM - Male Part Name"), MERGED), "a_new", "added part")


@case
def locked_value_survives_merge(ctx):
    sc = ctx.scenario("locks")
    sc.write_settings()
    masters = ["yit_m.esm"]
    sc.add_plugin("yit_m.esm", header() + npc("guard", "Guard", 0))
    sc.add_plugin("yit_a.esp", header(masters) + npc("guard", "Renamed By A", 0x1))
    sc.add_plugin("yit_b.esp", header(masters) + npc("guard", "Guard", 0x2))

    run = sc.run_folder([("NPC_", "guard")], merge=True)
    equal(run.data["context"]["locks"]["count"], 0, "locks without a locks file")
    equal(merged_value(run.record("NPC_", "guard"), "FNAM - Name"), "Renamed By A", "merged name without a lock")

    frozen = npc("guard", "Locked Name", 0)
    sc.write_locks(lock_sidecar("NPC_", "guard", 1, "FNAM", frozen))
    run = sc.run_folder([("NPC_", "guard")], merge=True)
    equal(run.code, 0, "exit code")
    locks = run.data["context"]["locks"]
    equal(locks["file_exists"], True, "locks file found")
    require(locks["count"] > ctx.exp(0), "context.locks.count is %r, expected more than 0" % locks["count"])
    rec = run.record("NPC_", "guard")
    equal(merged_value(rec, "FNAM - Name"), "Locked Name", "merged name with the lock")
    equal(merged_value(rec, "Female"), "Yes", "unlocked FLAG bit still merged")


@case
def cli_exit_codes_and_no_output_files(ctx):
    sc = ctx.scenario("cli")
    sc.write_settings()
    sc.add_plugin("yit_m.esm", header() + npc("guard", "Guard", 0))
    sc.add_plugin("yit_a.esp", header(["yit_m.esm"]) + npc("guard", "Renamed By A", 0x1))
    before = sc.listing()
    record_arg = ["--record", "NPC_:guard"]
    plugin_args = ["--folder", sc.plugins]
    missing_ini = sc.work / "no_such.ini"

    def code_of(args, settings=True):
        return sc.run(args, settings=settings, expect_json=False).code

    equal(code_of(record_arg + plugin_args), ctx.exp(0), "plain run")
    equal(code_of(["--merge"] + record_arg + plugin_args), 0, "run with --merge")
    equal(code_of(["--record", "NPC_:nobody"] + plugin_args), 1, "missing record")
    equal(code_of(record_arg + ["--settings", missing_ini] + plugin_args, settings=False), 1, "missing settings file")
    equal(code_of(plugin_args), 2, "no --record")
    equal(code_of(["--record", "NPC_"] + plugin_args), 2, "--record without an ID")
    equal(code_of(record_arg), 2, "neither --folder nor plugins")
    equal(code_of(record_arg + plugin_args + [sc.plugins / "yit_a.esp"]), 2, "both --folder and a plugin")
    equal(code_of(record_arg + plugin_args + ["--no-such-option"]), 2, "unknown option")
    equal(code_of(record_arg + ["--folder"]), 2, "--folder without a value")

    equal(sc.listing(), ctx.exp(before), "files next to the plugins")


@case
def session_uses_the_settings_file(ctx):
    sc = ctx.scenario("session_file")
    sc.add_plugin("yit_m.esm", header() + npc("guard", "Guard", 0))
    sc.add_plugin("yit_a.esp", header(["yit_m.esm"]) + npc("guard", "Renamed By A", 0x1))
    sc.ini.write_text(
        "[Editor]\nDisplayCodepage=1252\n\n[session]\nload_source=1\nload_base_path=%s\n" % sc.plugins.as_posix(),
        encoding="utf-8",
    )
    run = sc.run(["--restore-session", "--record", "NPC_:guard"])
    equal(run.code, 0, "exit code")
    equal(run.data["context"]["load"]["mode"], "session", "load mode")
    equal(len(run.data["context"]["load"]["plugins"]), ctx.exp(2), "plugins restored from the settings file")
    saved = sc.ini.read_text(encoding="utf-8")
    require("main_splitter=" in saved, "the session was not saved back to the settings file")


import dump_state_matrix_cases  # noqa: E402

dump_state_matrix_cases.install(sys.modules[__name__])


# ---------------------------------------------------------------------------------------------------------------
# Runner
# ---------------------------------------------------------------------------------------------------------------


def run_case(function, root, exe, wrong):
    context = Context(root, exe, wrong)
    try:
        function(context)
    except CaseFailure as failure:
        return str(failure)
    except Exception:  # a crash in the case itself is a failure too
        return traceback.format_exc()
    return None


def main():
    if hasattr(sys.stdout, "reconfigure"):
        sys.stdout.reconfigure(encoding="utf-8", errors="replace")

    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--config", default="Debug", help="build configuration under x64\\ (default Debug)")
    parser.add_argument("--case", action="append", help="run only this case (repeatable)")
    parser.add_argument("--keep", action="store_true", help="keep the temp folder and print its path")
    parser.add_argument("--self-check", action="store_true", help="also run each case with wrong expectations")
    args = parser.parse_args()

    exe = REPO_ROOT / "x64" / args.config / "yEditor.exe"
    if not exe.exists():
        print("yEditor.exe not found: %s (build the %s configuration first)" % (exe, args.config))
        return 2

    selected = [f for f in CASES if not args.case or f.__name__ in args.case]
    if not selected:
        print("no case matches %s; cases: %s" % (args.case, ", ".join(f.__name__ for f in CASES)))
        return 2

    root = tempfile.mkdtemp(prefix="yampt_dump_state_it_")
    failed = 0
    try:
        for function in selected:
            failure = run_case(function, os.path.join(root, "ok"), exe, wrong=False)
            if failure is None:
                print("PASS  %s" % function.__name__)
            else:
                failed += 1
                print("FAIL  %s\n      %s" % (function.__name__, failure.replace("\n", "\n      ")))

            if args.self_check:
                broken = run_case(function, os.path.join(root, "wrong"), exe, wrong=True)
                if broken is None:
                    failed += 1
                    print("FAIL  %s (self-check: passed with wrong expectations)" % function.__name__)
                else:
                    print("PASS  %s (self-check: fails with wrong expectations)\n      %s" % (function.__name__, broken.splitlines()[-1]))
    finally:
        if args.keep:
            print("kept %s" % root)
        else:
            shutil.rmtree(root, ignore_errors=True)

    print("%d case(s) run, %d failed" % (len(selected), failed))
    return 1 if failed else 0


if __name__ == "__main__":
    sys.exit(main())
