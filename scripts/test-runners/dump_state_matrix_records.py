"""Record builders for the merge test matrix cases of run_dump_state_tests.py.

Each builder returns the bytes of one TES3 record with only the sub-records the case needs. The record layouts are
those of docs/dev/reference/esm-format.md. Imported by dump_state_matrix_cases.py; not run on its own.
"""

import struct

ITEM_ID_WIDTH = 32
NPC_STATS_SIZE = 96
FACTION_DATA_SIZE = 240


def sub_record(sub_type, payload):
    return sub_type.encode("ascii") + struct.pack("<I", len(payload)) + payload


def text_payload(text):
    return text.encode("cp1252") + b"\0"


def text_sub(sub_type, text):
    return sub_record(sub_type, text_payload(text))


def typed_record(rec_type, sub_records):
    body = b"".join(sub_records)
    return rec_type.encode("ascii") + struct.pack("<III", len(body), 0, 0) + body


def weapon_data(value=10, speed=1.0, reach=1.0, health=100):
    packed = struct.pack("<fIHHffH", 1.0, value, 0, health, speed, reach, 0)
    return packed + bytes([1, 2, 3, 4, 5, 6]) + bytes(4)


def weapon(weapon_id, name, data):
    return typed_record("WEAP", [text_sub("NAME", weapon_id), text_sub("FNAM", name), sub_record("WPDT", data)])


def misc_item(item_id, name, value):
    details = struct.pack("<fII", 1.0, value, 0)
    return typed_record("MISC", [text_sub("NAME", item_id), text_sub("FNAM", name), sub_record("MCDT", details)])


def inventory_stack(item_id, count):
    return sub_record("NPCO", struct.pack("<i", count) + text_payload(item_id).ljust(ITEM_ID_WIDTH, b"\0"))


def creature(creature_id, name, stacks):
    parts = [text_sub("NAME", creature_id), text_sub("FNAM", name), sub_record("NPDT", bytes(NPC_STATS_SIZE))]
    parts.append(sub_record("FLAG", struct.pack("<I", 0)))
    parts += [inventory_stack(item_id, count) for item_id, count in stacks]
    return typed_record("CREA", parts)


def topic(topic_name):
    return typed_record("DIAL", [text_sub("NAME", topic_name), sub_record("DATA", bytes([0]))])


def response(response_id, text, condition):
    parts = [
        text_sub("INAM", response_id),
        text_sub("PNAM", ""),
        text_sub("NNAM", ""),
        sub_record("DATA", bytes(12)),
        text_sub("NAME", text),
    ]
    if condition is not None:
        parts += [sub_record("SCVR", condition), sub_record("INTV", struct.pack("<I", 1))]
    return typed_record("INFO", parts)


def cell_with_flags(name, flags, ambient=None):
    parts = [text_sub("NAME", name), sub_record("DATA", struct.pack("<Iii", flags, 0, 0))]
    if ambient is not None:
        parts.append(sub_record("AMBI", ambient))
    return typed_record("CELL", parts)


def ambient_light(sun_red):
    return bytes([0, 0, 0, 0, 0, 0, 0, 0, sun_red, 0, 0, 0]) + struct.pack("<f", 0.5)


def region(region_id, weather_chances):
    parts = [text_sub("NAME", region_id), text_sub("FNAM", "Test Region")]
    parts.append(sub_record("WEAT", bytes(weather_chances)))
    return typed_record("REGN", parts)


def leveled_item(list_id, items):
    parts = [text_sub("NAME", list_id), sub_record("DATA", struct.pack("<I", 0)), sub_record("NNAM", bytes([0]))]
    parts.append(sub_record("INDX", struct.pack("<I", len(items))))
    for item_id, level in items:
        parts += [text_sub("INAM", item_id), sub_record("INTV", struct.pack("<H", level))]
    return typed_record("LEVI", parts)


def faction(faction_id, reactions):
    parts = [text_sub("NAME", faction_id), text_sub("FNAM", "Test Faction")]
    parts.append(sub_record("FADT", bytes(FACTION_DATA_SIZE)))
    for other_faction, reaction in reactions:
        parts += [text_sub("ANAM", other_faction), sub_record("INTV", struct.pack("<i", reaction))]
    return typed_record("FACT", parts)


def effect_slot(effect_code, magnitude_maximum):
    return struct.pack("<hbbIIIII", effect_code, -1, -1, 0, 0, 10, 1, magnitude_maximum)


def potion(potion_id, name, slots):
    parts = [text_sub("NAME", potion_id), text_sub("FNAM", name)]
    parts.append(sub_record("ALDT", struct.pack("<fII", 1.0, 5, 0)))
    parts += [sub_record("ENAM", slot) for slot in slots]
    return typed_record("ALCH", parts)
