"""Find real list records that hold the same item more than once, read-only.

Scans the plugins of an MO2 profile (loadorder.txt order) and reports leveled
lists (LEVI/LEVC) and inventories (CONT/NPC_/CREA) where one plugin lists the
same item id more than once and at least one other plugin defines the same
record. These are the real test cases for yEditor's list row alignment.

Usage:
  py scripts/plugin-inspection/find_duplicate_list_items.py <mo2_root> [--profile Default] [--game-data DIR] [--limit 30] [--min-plugins 2]
      [--out <json>]

Masters are looked up in --game-data (default: <gamePath>/Data Files from
ModOrganizer.ini), other plugins in <mo2_root>/mods/*/. The result is written as
JSON to --out (default %TEMP%/duplicate_list_items.json) and summarized on
stdout.
"""
import argparse
import collections
import json
import os
import re
import struct
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from plugin_reader import decode_text, iter_records, record_id  # noqa: E402

leveled_item_sub = {"LEVI": "INAM", "LEVC": "CNAM"}
inventory_types = {"CONT", "NPC_", "CREA"}


def game_data_from_ini(mo2_root):
    ini_path = os.path.join(mo2_root, "ModOrganizer.ini")
    with open(ini_path, encoding="utf-8", errors="replace") as handle:
        for line in handle:
            match = re.match(r"\s*gamePath\s*=\s*(.+)", line)
            if match:
                value = match.group(1).strip()
                if value.startswith("@ByteArray(") and value.endswith(")"):
                    value = value[len("@ByteArray("):-1]
                return os.path.join(value.replace("\\\\", "\\"), "Data Files")
    return None


def plugin_names(mo2_root, profile):
    path = os.path.join(mo2_root, "profiles", profile, "loadorder.txt")
    names = []
    with open(path, encoding="utf-8", errors="replace") as handle:
        for line in handle:
            line = line.strip()
            if not line or line.startswith(("#", "-")):
                continue
            names.append(line.lstrip("*"))
    return names


def locate(name, game_data, mods_dir):
    candidates = [os.path.join(game_data, name)] if game_data else []
    for mod in sorted(os.listdir(mods_dir)):
        candidates.append(os.path.join(mods_dir, mod, name))
    for candidate in candidates:
        if os.path.isfile(candidate):
            return candidate
    return None


def list_items(record_type, sub_records):
    if record_type in leveled_item_sub:
        wanted = leveled_item_sub[record_type]
        return [decode_text(data).lower() for sub_type, data in sub_records if sub_type == wanted]
    items = []
    for sub_type, data in sub_records:
        if sub_type == "NPCO" and len(data) == 36:
            count = struct.unpack_from("<i", data, 0)[0]
            items.append((decode_text(data[4:36]).lower(), count))
    return items


def main():
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("mo2_root")
    parser.add_argument("--profile", default="Default")
    parser.add_argument("--game-data")
    parser.add_argument("--limit", type=int, default=30)
    parser.add_argument("--min-plugins", type=int, default=2, help="plugins that must define the record")
    parser.add_argument("--out", default=os.path.join(os.environ.get("TEMP", "."), "duplicate_list_items.json"))
    arguments = parser.parse_args()

    game_data = arguments.game_data or game_data_from_ini(arguments.mo2_root)
    mods_dir = os.path.join(arguments.mo2_root, "mods")

    defined = collections.defaultdict(list)
    missing = []
    for name in plugin_names(arguments.mo2_root, arguments.profile):
        if not name.lower().endswith((".esp", ".esm", ".omwaddon")) or name.lower().endswith(".omwscripts.esp"):
            continue
        path = locate(name, game_data, mods_dir)
        if path is None:
            missing.append(name)
            continue
        for _, record_type, _, sub_records in iter_records(path):
            if record_type not in leveled_item_sub and record_type not in inventory_types:
                continue
            items = list_items(record_type, sub_records)
            defined[(record_type, record_id(sub_records).lower())].append((name, items))

    cases = []
    for (record_type, rec_id), versions in defined.items():
        if len(versions) < arguments.min_plugins:
            continue
        duplicates = []
        for name, items in versions:
            keys = [item if isinstance(item, str) else item[0] for item in items]
            repeated = sorted({key for key in keys if keys.count(key) > 1})
            if repeated:
                duplicates.append({"plugin": name, "repeated": repeated})
        if duplicates:
            cases.append({
                "type": record_type,
                "id": rec_id,
                "plugins": [name for name, _ in versions],
                "duplicates": duplicates,
                "versions": [{"plugin": name, "items": items} for name, items in versions],
            })

    multi = sum(1 for versions in defined.values() if len(versions) >= 2)
    print(f"{len(defined)} list records scanned, {multi} defined by 2+ plugins")
    cases.sort(key=lambda case: (-len(case["plugins"]), case["type"], case["id"]))
    with open(arguments.out, "w", encoding="utf-8") as handle:
        json.dump({"game_data": game_data, "missing_plugins": missing, "cases": cases}, handle, indent=2)

    print(f"{len(cases)} records with a repeated item and {arguments.min_plugins}+ plugins; missing plugins: {len(missing)}")
    for case in cases[:arguments.limit]:
        where = ", ".join(f"{d['plugin']}: {', '.join(d['repeated'])}" for d in case["duplicates"])
        print(f"{case['type']} {case['id']} in {len(case['plugins'])} plugins | repeated in {where}")
    print(f"full result: {arguments.out}")


if __name__ == "__main__":
    main()
