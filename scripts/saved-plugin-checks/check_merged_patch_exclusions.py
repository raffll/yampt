"""Parse a saved Merged Patch.esp and check merge-exclusion rules against the source plugins.
Read-only. Used by run_exclusion_scenarios.py, runnable on its own.

Checks (each returns a dict with status PASS/FAIL/INFO and evidence):
  masters      header MAST list holds no excluded plugin file
  provenance   no sub-record or placed reference (FRMR block) of the patch exists only in an excluded
               plugin's version of the same record (file rules), no record/sub-record matched by an
               id/type/sub rule is present
  frmr         every FRMR master byte points at an existing patch master, and that master is the plugin
               the source reference named; refs the source plugin owned (byte 0) are counted as "reowned"
  partOrder    every ARMO/CLOT part group is INDX(1 byte), optional BNAM, optional CNAM (OpenMW loadarmo.cpp)
  esmtool      OpenMW's own esmtool (from the OpenMW install given by --esmtool) dumps the file, with and
               without cell browsing, and exits 0

Usage:
  py scripts/saved-plugin-checks/check_merged_patch_exclusions.py <patch.esp> --sources <folder with the source plugins>
      [--rules "file:A.esp\\nid:^x$\\ntype:ARMO\\nsub:ARMO:FNAM"] [--esmtool <esmtool.exe>] [--json out.json]
"""
import argparse
import json
import os
import re
import struct
import subprocess
import sys
sys.path.insert(0, os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))), "plugin-inspection"))
from plugin_reader import decode_text, iter_records, read_header  # noqa: E402

evidence_limit = 8
part_record_types = ("ARMO", "CLOT")
plugin_extensions = (".esp", ".esm", ".omwaddon")


def parse_rules(text):
    rules = []
    for line in text.replace("\\n", "\n").split("\n"):
        line = line.strip()
        if ":" not in line:
            continue
        kind, target = line.split(":", 1)
        rules.append((kind.strip(), target.strip()))
    return rules


def sub_value(subs, wanted):
    for sub_type, data in subs:
        if sub_type == wanted:
            return data
    return None


def record_key(record_type, subs):
    if record_type == "CELL":
        name = decode_text(sub_value(subs, "NAME") or b"")
        data = sub_value(subs, "DATA") or b""
        if len(data) >= 12:
            flags, grid_x, grid_y = struct.unpack_from("<Iii", data, 0)
            if not flags & 1:
                return f"{name.lower()}@{grid_x},{grid_y}"
        return name.lower()
    if record_type == "LAND":
        data = sub_value(subs, "INTV") or b""
        return f"{struct.unpack_from('<ii', data, 0)}" if len(data) >= 8 else ""
    if record_type in ("SKIL", "MGEF"):
        data = sub_value(subs, "INDX") or b""
        return str(struct.unpack_from("<I", data, 0)[0]) if len(data) >= 4 else ""
    for wanted in ("NAME", "INAM"):
        value = sub_value(subs, wanted)
        if value is not None:
            return decode_text(value).lower()
    return ""


def engine_record_id(record_type, subs):
    """Record id as yEditor groups it: exterior cells are GRID[x,y], interior cells their name, other types NAME/INAM."""
    if record_type == "CELL":
        data = sub_value(subs, "DATA") or b""
        if len(data) >= 12:
            flags, grid_x, grid_y = struct.unpack_from("<Iii", data, 0)
            if not flags & 1:
                return f"GRID[{grid_x},{grid_y}]"
    return decode_text(sub_value(subs, "NAME") or sub_value(subs, "INAM") or b"")
def split_cell(subs):
    header = []
    blocks = []
    for sub in subs:
        if sub[0] == "FRMR":
            blocks.append([sub])
        elif blocks:
            blocks[-1].append(sub)
        else:
            header.append(sub)
    return header, blocks


def block_signature(block):
    low_index = struct.unpack_from("<I", block[0][1], 0)[0] & 0xFFFFFF if len(block[0][1]) >= 4 else -1
    rest = b"".join(sub_type.encode("latin-1") + data for sub_type, data in block[1:])
    return low_index, rest


def block_master_byte(block):
    return struct.unpack_from("<I", block[0][1], 0)[0] >> 24 if len(block[0][1]) >= 4 else 0


def tokens_of(record_type, subs):
    """Provenance tokens: (kind, payload) for every sub-record, or for every FRMR block of a CELL."""
    if record_type != "CELL":
        return {("sub", sub_type, data) for sub_type, data in subs}
    header, blocks = split_cell(subs)
    result = {("sub", sub_type, data) for sub_type, data in header}
    result.update(("ref",) + block_signature(block) for block in blocks)
    return result


def load_plugin(path):
    header = read_header(path) or {"masters": []}
    records = {}
    for offset, record_type, flags, subs in iter_records(path):
        if record_type == "TES3":
            continue
        records.setdefault((record_type, record_key(record_type, subs)), []).append((offset, flags, subs))
    return {"path": path, "masters": [m["name"] for m in header["masters"]], "records": records}


def load_sources(folder, skip_names):
    sources = {}
    for name in sorted(os.listdir(folder)):
        if name.lower().endswith(plugin_extensions) and name not in skip_names:
            sources[name] = load_plugin(os.path.join(folder, name))
    return sources


def is_excluded_file(name, rules):
    return any(kind == "file" and target.lower() == name.lower() for kind, target in rules)


def check_masters(patch, rules):
    excluded = [target for kind, target in rules if kind == "file"]
    present = [m for m in patch["masters"] if any(m.lower() == e.lower() for e in excluded)]
    return {"status": "FAIL" if present else "PASS", "masters": patch["masters"], "excludedPresent": present}


def rule_matches_record(rules, record_type, record_id_text):
    for kind, target in rules:
        if kind == "type" and target == record_type:
            return f"type:{target}"
        if kind == "id":
            try:
                if re.search(target, record_id_text, re.IGNORECASE):
                    return f"id:{target}"
            except re.error:
                continue
    return None


def check_provenance(patch, sources, rules):
    excluded_files = {name for name in sources if is_excluded_file(name, rules)}
    sub_rules = {target for kind, target in rules if kind == "sub"}
    leaks = []
    rule_hits = []
    for (record_type, key), versions in patch["records"].items():
        subs = versions[-1][2]
        record_id_text = engine_record_id(record_type, subs) or key
        hit = rule_matches_record(rules, record_type, record_id_text)
        if hit:
            rule_hits.append({"record": f"{record_type} {record_id_text}", "rule": hit})
        for sub_type, _ in subs:
            if sub_type == "FRMR":
                break
            if f"{record_type}:{sub_type}" in sub_rules:
                rule_hits.append({"record": f"{record_type} {record_id_text}", "rule": f"sub:{record_type}:{sub_type}"})
        if not excluded_files:
            continue
        excluded_tokens = set()
        allowed_tokens = set()
        for name, source in sources.items():
            for _, _, source_subs in source["records"].get((record_type, key), []):
                (excluded_tokens if name in excluded_files else allowed_tokens).update(tokens_of(record_type, source_subs))
        only_excluded = excluded_tokens - allowed_tokens
        if not only_excluded:
            continue
        patch_tokens = tokens_of(record_type, subs)
        shared = patch_tokens & only_excluded
        if shared:
            sample = sorted(shared, key=lambda t: str(t[:2]))[0]
            leaks.append({"record": f"{record_type} {record_id_text}", "tokens": len(shared),
                          "sample": [str(item) if not isinstance(item, bytes) else item[:24].hex() for item in sample]})
    status = "FAIL" if leaks or rule_hits else "PASS"
    return {"status": status, "excludedFiles": sorted(excluded_files), "leaks": len(leaks), "leakExamples": leaks[:evidence_limit],
            "ruleHits": len(rule_hits), "ruleHitExamples": rule_hits[:evidence_limit], "patchRecords": len(patch["records"])}


def owner_names(source_name, source, master_byte):
    if master_byte == 0:
        return source_name.lower()
    if master_byte - 1 < len(source["masters"]):
        return source["masters"][master_byte - 1].lower()
    return None


def check_frmr(patch, patch_name, sources):
    dangling = []
    mismatched = []
    reowned = 0
    checked = 0
    for (record_type, key), versions in patch["records"].items():
        if record_type != "CELL":
            continue
        subs = versions[-1][2]
        _, blocks = split_cell(subs)
        source_blocks = {}
        for name, source in sources.items():
            for _, _, source_subs in source["records"].get(("CELL", key), []):
                for block in split_cell(source_subs)[1]:
                    source_blocks.setdefault(block_signature(block), []).append((name, source, block_master_byte(block)))
                    source_blocks.setdefault((block_signature(block)[0], None), []).append((name, source, block_master_byte(block)))
        for block in blocks:
            checked += 1
            master_byte = block_master_byte(block)
            where = f"CELL {key} FRMR low={block_signature(block)[0]} byte={master_byte}"
            if master_byte > len(patch["masters"]):
                dangling.append({"ref": where, "mastersInPatch": len(patch["masters"])})
                continue
            candidates = source_blocks.get(block_signature(block), [])
            if not candidates:
                continue
            owners = {owner_names(name, source, byte) for name, source, byte in candidates}
            patch_owner = patch["masters"][master_byte - 1].lower() if master_byte else patch_name.lower()
            if master_byte == 0:
                if not any(byte == 0 for _, _, byte in candidates):
                    continue
                reowned += 1
                continue
            if patch_owner not in owners:
                mismatched.append({"ref": where, "patchMaster": patch_owner, "sourceOwners": sorted(o for o in owners if o)})
    status = "FAIL" if dangling or mismatched else "PASS"
    return {"status": status, "refsChecked": checked, "dangling": len(dangling), "mismatched": len(mismatched),
            "reownedNewRefs": reowned, "danglingExamples": dangling[:evidence_limit], "mismatchedExamples": mismatched[:evidence_limit]}


def check_part_order(patch_path):
    problems = []
    groups = 0
    for offset, record_type, _, subs in iter_records(patch_path):
        if record_type not in part_record_types:
            continue
        label = f"{record_type} {decode_text(sub_value(subs, 'NAME') or b'')} @0x{offset:x}"
        index = 0
        while index < len(subs):
            sub_type, data = subs[index]
            if sub_type == "INDX":
                groups += 1
                if len(data) != 1:
                    problems.append(f"{label}: INDX size {len(data)}")
                index += 1
                for expected in ("BNAM", "CNAM"):
                    if index < len(subs) and subs[index][0] == expected:
                        index += 1
                continue
            if sub_type in ("BNAM", "CNAM"):
                problems.append(f"{label}: {sub_type} not following INDX/BNAM at sub-record {index} (OpenMW: Unknown subrecord)")
            index += 1
    return {"status": "FAIL" if problems else "PASS", "partGroups": groups, "problems": problems[:evidence_limit], "problemCount": len(problems)}


def run_esmtool(esmtool, patch_path):
    if not esmtool or not os.path.exists(esmtool):
        return {"status": "INFO", "note": "esmtool not available"}
    result = {"status": "PASS", "runs": []}
    for extra in ([], ["-C"]):
        completed = subprocess.run([esmtool, "-q", *extra, "dump", patch_path], capture_output=True, text=True,
                                   errors="replace", cwd=os.path.dirname(esmtool), timeout=600)
        tail = (completed.stdout + completed.stderr).strip().splitlines()[-3:]
        result["runs"].append({"args": extra, "exit": completed.returncode, "tail": tail})
        if completed.returncode != 0 or any("rror" in line or "xception" in line for line in tail):
            result["status"] = "FAIL"
    return result


def check_patch(patch_path, sources_folder, rules, esmtool=None):
    patch_name = os.path.basename(patch_path)
    patch = load_plugin(patch_path)
    sources = load_sources(sources_folder, {patch_name})
    return {
        "patch": patch_path, "records": len(patch["records"]),
        "masters": check_masters(patch, rules),
        "provenance": check_provenance(patch, sources, rules),
        "frmr": check_frmr(patch, patch_name, sources),
        "partOrder": check_part_order(patch_path),
        "esmtool": run_esmtool(esmtool, patch_path),
    }


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("patch")
    parser.add_argument("--sources", required=True)
    parser.add_argument("--rules", default="")
    parser.add_argument("--esmtool")
    parser.add_argument("--json")
    arguments = parser.parse_args()
    report = check_patch(arguments.patch, arguments.sources, parse_rules(arguments.rules), arguments.esmtool)
    text = json.dumps(report, indent=2)
    if arguments.json:
        with open(arguments.json, "w", encoding="utf-8") as handle:
            handle.write(text)
    print(text)


if __name__ == "__main__":
    main()
