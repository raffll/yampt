"""Find placed-object references that yEditor may resolve to the wrong master, read-only.

Scans the plugins of an MO2 profile (loadorder.txt order) and reports:
  - out_of_range: CELL references (FRMR) whose master index points past the
    plugin's master list
  - case_mismatch: MAST entries whose name matches a loaded plugin only when
    case is ignored

Usage:
  py scripts/plugin-inspection/find_frmr_master_issues.py <mo2_root> [--profile Default] [--game-data DIR] [--out <json>]

Masters are looked up in --game-data (default: <gamePath>/Data Files from
ModOrganizer.ini), other plugins in <mo2_root>/mods/*/. The result is written as
JSON to --out (default %TEMP%/frmr_master_issues.json) and summarized on stdout.
"""
import argparse
import collections
import json
import os
import struct
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from plugin_reader import decode_text, iter_records, read_header, record_id  # noqa: E402
from find_duplicate_list_items import game_data_from_ini, locate, plugin_names  # noqa: E402


def main():
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("mo2_root")
    parser.add_argument("--profile", default="Default")
    parser.add_argument("--game-data")
    parser.add_argument("--out", default=os.path.join(os.environ.get("TEMP", "."), "frmr_master_issues.json"))
    arguments = parser.parse_args()

    game_data = arguments.game_data or game_data_from_ini(arguments.mo2_root)
    mods_dir = os.path.join(arguments.mo2_root, "mods")

    loaded = []
    for name in plugin_names(arguments.mo2_root, arguments.profile):
        if not name.lower().endswith((".esp", ".esm", ".omwaddon")) or name.lower().endswith(".omwscripts.esp"):
            continue
        path = locate(name, game_data, mods_dir)
        if path is not None:
            loaded.append((name, path))

    loaded_names = [name for name, _ in loaded]
    case_mismatch = []
    out_of_range = collections.defaultdict(list)

    for name, path in loaded:
        header = read_header(path) or {"masters": []}
        masters = [master["name"] for master in header["masters"]]
        for master in masters:
            if master not in loaded_names and master.lower() in (n.lower() for n in loaded_names):
                case_mismatch.append({"plugin": name, "declares": master})

        for _, record_type, _, sub_records in iter_records(path):
            if record_type != "CELL":
                continue
            cell = record_id(sub_records)
            for sub_type, data in sub_records:
                if sub_type != "FRMR" or len(data) != 4:
                    continue
                value = struct.unpack_from("<I", data, 0)[0]
                master_index = value >> 24
                if master_index > len(masters):
                    out_of_range[name].append({"cell": cell, "frmr": value, "master_index": master_index,
                                               "masters": len(masters)})

    with open(arguments.out, "w", encoding="utf-8") as handle:
        json.dump({"case_mismatch": case_mismatch, "out_of_range": out_of_range}, handle, indent=2)

    print(f"{len(loaded)} plugins scanned")
    print(f"case_mismatch: {len(case_mismatch)}")
    for item in case_mismatch[:20]:
        print(f"  {item['plugin']} declares {item['declares']}")
    total = sum(len(refs) for refs in out_of_range.values())
    print(f"out_of_range: {total} references in {len(out_of_range)} plugins")
    for plugin, refs in list(out_of_range.items())[:20]:
        cells = sorted({ref["cell"] for ref in refs})
        print(f"  {plugin}: {len(refs)} refs, masters {refs[0]['masters']}, cells {cells[:5]}")
    print(f"full result: {arguments.out}")


if __name__ == "__main__":
    main()
