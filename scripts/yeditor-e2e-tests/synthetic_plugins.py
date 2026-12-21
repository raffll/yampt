"""Synthetic Morrowind plugins for the end-to-end scripts: no real game file, no corpus.
Library, imported by the end-to-end scripts. Builds on the in-memory builders of run_dump_state_tests.py and adds the
pieces those lack: a realistic TES3 header, GMST and NPC records with a real 52-byte NPDT, writing a set of plugins
with staggered file times (folder load order follows the file time) and reading the NPC stats back.
NPDT layout (docs/dev/reference/esm-format.md): Level u16 at 0, Strength u8 at 2, 52 bytes in total.
"""
import os
import struct
import sys
import time
script_dir = os.path.dirname(os.path.abspath(__file__))
repo_root = os.path.dirname(os.path.dirname(script_dir))
sys.path.insert(0, os.path.join(repo_root, "scripts", "test-runners"))
import run_dump_state_tests as builders  # noqa: E402
npdt_size = 52
npdt_level_offset = 0
npdt_strength_offset = 2
author_size = 32
description_size = 256
header_version = 1.3


def header_realistic(masters=(), record_count=0):
    """TES3 header with version 1.3, author, description and the record count, as the Construction Set writes it."""
    author = b"yampt end-to-end".ljust(author_size, b"\0")
    description = b"synthetic test plugin".ljust(description_size, b"\0")
    hedr = struct.pack("<fI", header_version, 0) + author + description + struct.pack("<I", record_count)
    body = builders.sub("HEDR", hedr)
    for master in masters:
        body += builders.sub("MAST", builders.zstr(master)) + builders.sub("DATA", bytes(8))
    return builders.record("TES3", body)


def gmst(setting_name, value):
    return builders.record("GMST", builders.sub("NAME", builders.zstr(setting_name))
                           + builders.sub("FLTV", struct.pack("<f", value)))


def npc_stats(npc_id, name, level, strength):
    stats = bytearray(npdt_size)
    struct.pack_into("<H", stats, npdt_level_offset, level)
    stats[npdt_strength_offset] = strength
    return builders.record("NPC_", builders.sub("NAME", builders.zstr(npc_id)) + builders.sub("FNAM", builders.zstr(name))
                           + builders.sub("NPDT", bytes(stats)) + builders.sub("FLAG", builders.u32(0)))


def plugin_bytes(masters, records):
    """A whole plugin: a realistic header with the right record count followed by the records."""
    return header_realistic(masters, len(records)) + b"".join(records)


def write_plugins(folder, plugins):
    """plugins: [(file name, bytes, age in seconds)]; the larger the age, the earlier in the load order."""
    os.makedirs(folder, exist_ok=True)
    now = time.time()
    for file_name, content, age_seconds in plugins:
        path = os.path.join(folder, file_name)
        with open(path, "wb") as handle:
            handle.write(content)
        os.utime(path, (now - age_seconds, now - age_seconds))


def read_npc_stats(plugin_path):
    """(Level, Strength) of the first NPC in the plugin."""
    with open(plugin_path, "rb") as handle:
        blob = handle.read()
    npdt = blob.find(b"NPDT") + 8
    return int.from_bytes(blob[npdt:npdt + 2], "little"), blob[npdt + 2]
