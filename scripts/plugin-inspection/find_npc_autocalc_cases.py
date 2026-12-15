"""Find NPC_ records whose NPDT size and Autocalc flag can be merged inconsistently, read-only.

A 52-byte NPDT (full stats) goes with Autocalc off, a 12-byte NPDT (autocalc
stats) with Autocalc on (FLAG bit 0x10). Scans the plugins of an MO2 profile in
loadorder.txt order and reports:
  - inconsistent: a single plugin's NPC_ whose NPDT size and Autocalc bit disagree
  - candidates: NPC_ ids defined by three or more plugins where the plugins after
    the first disagree on NPDT size or on the Autocalc bit, so a three-way merge
    can combine one plugin's NPDT with another plugin's FLAG
  - merged: NPC_ records of any "Merged Patch*.esp" in the load order whose
    NPDT size and Autocalc bit disagree

Usage:
  py scripts/plugin-inspection/find_npc_autocalc_cases.py <mo2_root> [--profile Default] [--game-data DIR] [--out <json>]
"""
import argparse
import collections
import json
import os
import struct
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from plugin_reader import iter_records, record_id  # noqa: E402
from find_duplicate_list_items import game_data_from_ini, locate, plugin_names  # noqa: E402

AUTOCALC = 0x10
FULL_STATS_SIZE = 52
AUTOCALC_SIZE = 12


def npc_state(sub_records):
    npdt, autocalc = None, None
    for sub_type, data in sub_records:
        if sub_type == "NPDT":
            npdt = data
        elif sub_type == "FLAG" and len(data) == 4:
            autocalc = bool(struct.unpack_from("<I", data, 0)[0] & AUTOCALC)
    return npdt, autocalc


def predicted_merge(entries):
    """NPDT from the last plugin whose NPDT differs from the master's, the Autocalc bit
    from the last plugin whose bit differs (sub_record_merge rules for NPC_)."""
    master = entries[0]
    npdt_from, flag_from = master, master
    for entry in entries[1:]:
        if entry["raw"] != master["raw"]:
            npdt_from = entry
        if entry["autocalc"] != master["autocalc"]:
            flag_from = entry
    return npdt_from, flag_from


def consistent(size, autocalc):
    return (size == FULL_STATS_SIZE and autocalc is False) or (size == AUTOCALC_SIZE and autocalc is True)


def main():
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("mo2_root")
    parser.add_argument("--profile", default="Default")
    parser.add_argument("--game-data")
    parser.add_argument("--out", default=os.path.join(os.environ.get("TEMP", "."), "npc_autocalc_cases.json"))
    arguments = parser.parse_args()
    game_data = arguments.game_data or game_data_from_ini(arguments.mo2_root)
    mods_dir = os.path.join(arguments.mo2_root, "mods")

    versions = collections.defaultdict(list)
    inconsistent, merged = [], []
    scanned = 0
    for name in plugin_names(arguments.mo2_root, arguments.profile):
        if not name.lower().endswith((".esp", ".esm", ".omwaddon")) or name.lower().endswith(".omwscripts.esp"):
            continue
        path = locate(name, game_data, mods_dir)
        if path is None:
            continue
        scanned += 1
        is_merged = name.lower().startswith("merged patch")
        for _, record_type, _, sub_records in iter_records(path):
            if record_type != "NPC_":
                continue
            npc = record_id(sub_records)
            raw, autocalc = npc_state(sub_records)
            size = None if raw is None else len(raw)
            entry = {"plugin": name, "npdt": size, "autocalc": autocalc}
            if size is not None and autocalc is not None and not consistent(size, autocalc):
                (merged if is_merged else inconsistent).append({"npc": npc, **entry})
            if not is_merged:
                versions[npc.lower()].append({"npc": npc, "raw": raw, **entry})

    candidates, broken = [], []
    for npc, entries in versions.items():
        if len(entries) < 3:
            continue
        overrides = entries[1:]
        sizes = {e["npdt"] for e in overrides}
        flags = {e["autocalc"] for e in overrides}
        if len(sizes) > 1 or len(flags) > 1:
            chain = [{k: v for k, v in e.items() if k != "raw"} for e in entries]
            candidates.append({"npc": entries[0]["npc"], "versions": chain})
            npdt_from, flag_from = predicted_merge(entries)
            if npdt_from["npdt"] and flag_from["autocalc"] is not None \
                    and not consistent(npdt_from["npdt"], flag_from["autocalc"]):
                broken.append({"npc": entries[0]["npc"], "versions": chain,
                               "npdt_from": npdt_from["plugin"], "npdt": npdt_from["npdt"],
                               "flag_from": flag_from["plugin"], "autocalc": flag_from["autocalc"]})

    with open(arguments.out, "w", encoding="utf-8") as handle:
        json.dump({"inconsistent": inconsistent, "candidates": candidates, "broken": broken, "merged": merged},
                  handle, indent=2)

    print(f"{scanned} plugins scanned, {len(versions)} NPC_ ids")
    print(f"inconsistent (one plugin): {len(inconsistent)}")
    for item in inconsistent[:10]:
        print(f"  {item['npc']} in {item['plugin']}: NPDT {item['npdt']}, Autocalc {item['autocalc']}")
    print(f"candidates (3+ plugins, overrides disagree): {len(candidates)}")
    for item in candidates[:15]:
        chain = ", ".join(f"{v['plugin']} {v['npdt']}/{'A' if v['autocalc'] else '-'}" for v in item["versions"])
        print(f"  {item['npc']}: {chain}")
    print(f"predicted inconsistent merges: {len(broken)}")
    for item in broken[:15]:
        chain = ", ".join(f"{v['plugin']} {v['npdt']}/{'A' if v['autocalc'] else '-'}" for v in item["versions"])
        print(f"  {item['npc']}: NPDT {item['npdt']} from {item['npdt_from']}, "
              f"Autocalc {item['autocalc']} from {item['flag_from']}  [{chain}]")
    print(f"merged patch mismatches: {len(merged)}")
    for item in merged[:10]:
        print(f"  {item['npc']} in {item['plugin']}: NPDT {item['npdt']}, Autocalc {item['autocalc']}")
    print(f"full result: {arguments.out}")


if __name__ == "__main__":
    main()
