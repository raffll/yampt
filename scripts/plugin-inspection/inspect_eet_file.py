"""List the record and sub-record pairs in an EET file with counts, read-only.

Mirrors yampt.core eet_reader_t (header, then length-prefixed entries:
rec_type, context, key_text, sub_type, orig, trans; status byte at tail
offset 8, 0x63 = translated). Shows a few sample keys per pair so the EET
key and text shapes can be compared with the native dictionary.

Usage:
  py scripts/plugin-inspection/inspect_eet_file.py <file.eet> [--samples 2] [--only INFO,BSGN]
"""
import argparse
import collections
import struct
import sys


def read_entries(path):
    data = open(path, "rb").read()
    if data[:4] != b"EET_":
        raise SystemExit("not an EET file")
    pos = 12
    if data[pos:pos + 4] != b"GAME":
        raise SystemExit("bad game tag")
    pos += 4
    name_len = struct.unpack_from("<H", data, pos)[0]
    pos += 2 + name_len
    if data[pos:pos + 4] != b"LINE":
        raise SystemExit("bad line tag")
    pos += 4
    count = struct.unpack_from("<I", data, pos)[0]
    pos += 4

    def text():
        nonlocal pos
        length = struct.unpack_from("<I", data, pos)[0]
        pos += 4
        value = data[pos:pos + length]
        pos += length
        return value.decode("utf-8", errors="replace")

    for _ in range(count):
        size = struct.unpack_from("<I", data, pos)[0]
        pos += 4
        end = pos + size
        rec_type, context, key, sub_type, orig, trans = (text() for _ in range(6))
        tail = data[pos:end]
        status = tail[8] if len(tail) > 8 else 0xFF
        pos = end
        yield rec_type, sub_type, context, key, orig, trans, status


def main():
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("eet")
    parser.add_argument("--samples", type=int, default=2)
    parser.add_argument("--only", default="")
    arguments = parser.parse_args()
    only = {t.strip() for t in arguments.only.split(",") if t.strip()}

    counts = collections.Counter()
    translated = collections.Counter()
    samples = collections.defaultdict(list)
    for rec_type, sub_type, context, key, orig, trans, status in read_entries(arguments.eet):
        pair = (rec_type, sub_type)
        counts[pair] += 1
        translated[pair] += status == 0x63
        if len(samples[pair]) < arguments.samples:
            samples[pair].append((context, key, orig[:60]))

    for pair in sorted(counts):
        if only and pair[0] not in only:
            continue
        print(f"{pair[0]} {pair[1]}: {counts[pair]} ({translated[pair]} translated)")
        for context, key, orig in samples[pair]:
            print(f"    context={context!r} key={key!r} orig={orig!r}")


if __name__ == "__main__":
    main()
