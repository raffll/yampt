"""Compare two merged patches record by record, read-only.

Used as an A/B regression check: build a merged patch from the same load order
with two yEditor builds, then list which records were added, removed, or
changed between them, grouped by record type. Sub-record differences are listed
per changed record.

Usage:
  py scripts/plugin-inspection/compare_merged_patches.py <old.esp> <new.esp> [--limit 20] [--out <json>]

The result is written as JSON to --out (default %TEMP%/merged_patch_compare.json)
and summarized on stdout.
"""
import argparse
import collections
import json
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from plugin_reader import iter_records, record_id  # noqa: E402


def records_of(path):
    result = {}
    for _, record_type, record_flags, sub_records in iter_records(path):
        if record_type == "TES3":
            continue
        key = (record_type, record_id(sub_records))
        result[key] = (record_flags, sub_records)
    return result


def sub_record_diff(old_subs, new_subs):
    def counted(subs):
        counts = collections.Counter()
        keyed = []
        for sub_type, data in subs:
            keyed.append(((sub_type, counts[sub_type]), data))
            counts[sub_type] += 1
        return dict(keyed)

    old_map, new_map = counted(old_subs), counted(new_subs)
    diff = []
    for key in sorted(set(old_map) | set(new_map), key=lambda k: (k[0], k[1])):
        if old_map.get(key) != new_map.get(key):
            state = "added" if key not in old_map else "removed" if key not in new_map else "changed"
            diff.append(f"{key[0]}#{key[1]} {state}")
    return diff


def main():
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("old")
    parser.add_argument("new")
    parser.add_argument("--limit", type=int, default=20)
    parser.add_argument("--out", default=os.path.join(os.environ.get("TEMP", "."), "merged_patch_compare.json"))
    arguments = parser.parse_args()

    old_records, new_records = records_of(arguments.old), records_of(arguments.new)
    report = {"only_old": [], "only_new": [], "changed": []}
    for key in sorted(set(old_records) | set(new_records)):
        if key not in new_records:
            report["only_old"].append(list(key))
        elif key not in old_records:
            report["only_new"].append(list(key))
        elif old_records[key] != new_records[key]:
            old_flags, old_subs = old_records[key]
            new_flags, new_subs = new_records[key]
            diff = sub_record_diff(old_subs, new_subs)
            if old_flags != new_flags:
                diff.insert(0, f"header flags {old_flags:#x} -> {new_flags:#x}")
            report["changed"].append({"record": list(key), "diff": diff})

    with open(arguments.out, "w", encoding="utf-8") as handle:
        json.dump(report, handle, indent=2)

    print(f"old {len(old_records)} records, new {len(new_records)} records")
    for label in ("only_old", "only_new"):
        by_type = collections.Counter(record_type for record_type, _ in report[label])
        print(f"{label}: {len(report[label])} {dict(by_type)}")
        for record_type, rec_id in report[label][:arguments.limit]:
            print(f"  {record_type} {rec_id}")
    by_type = collections.Counter(item["record"][0] for item in report["changed"])
    print(f"changed: {len(report['changed'])} {dict(by_type)}")
    for item in report["changed"][:arguments.limit]:
        print(f"  {item['record'][0]} {item['record'][1]}: {', '.join(item['diff'][:6])}")
    print(f"full result: {arguments.out}")


if __name__ == "__main__":
    main()
