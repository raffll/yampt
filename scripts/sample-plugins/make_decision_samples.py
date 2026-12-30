"""Generate small synthetic Morrowind plugins, one folder per merge decision confirmed in
.agents/tasks/decisions-review/answers.md, so each decision can be seen in yEditor.
Each case folder holds Base.esm and the plugins in load order (names start with the load number).
The files are stamped one minute apart, so Open Folder loads them in that order.
Run:  py scripts/sample-plugins/make_decision_samples.py <output folder>
Prints one line per case: folder name, a tab, TYPE:ID of the record to look at.
No real game or mod content is used; every name below is invented.
"""
import os
import struct
import sys
from collections import namedtuple

from make_sample_plugins import record, sub, u32, zstr

MASTER_FILE = "Base.esm"
STAMP_START = 1_700_000_000
STAMP_STEP = 60
DEFAULT_MISSING = 0xFFFFFFFF

case_t = namedtuple("case_t", ["folder_name", "record_id", "plugin_bodies"])


def plugin_header(has_master):
    body = sub("HEDR", bytes(300))
    if has_master:
        body += sub("MAST", zstr(MASTER_FILE)) + sub("DATA", bytes(8))
    return record("TES3", body)


def with_flags(record_bytes, flag_bits):
    return record_bytes[:12] + u32(flag_bits) + record_bytes[16:]


def named_record(record_type, record_id, subs):
    return record(record_type, sub("NAME", zstr(record_id)) + b"".join(subs))


def fixed_text(text, size):
    return text.encode("ascii").ljust(size, b"\0")


def set_u32(payload, offset, value):
    return payload[:offset] + u32(value) + payload[offset + 4:]


def set_byte(payload, offset, value):
    return payload[:offset] + bytes([value]) + payload[offset + 1:]


def versions(base_body, *later_bodies):
    return [("Base.esm", base_body)] + [("%d_%s.esp" % (index + 1, label), body) for index, (label, body) in enumerate(later_bodies)]


def topic_with_response(marker_name):
    topic = record("DIAL", sub("NAME", zstr("hello")) + sub("DATA", bytes([0])))
    parts = [sub("INAM", zstr("100")), sub("PNAM", zstr("")), sub("NNAM", zstr("")), sub("DATA", bytes(12))]
    parts.append(sub("NAME", zstr("Hello there.")))
    if marker_name:
        parts.append(sub(marker_name, bytes([1])))
    return topic + record("INFO", b"".join(parts))


def small_misc(new_name):
    details = struct.pack("<fII", 1.0, 5, 0)
    return named_record("MISC", "misc_probe", [sub("FNAM", zstr(new_name)), sub("MCDT", details)])


def deleted_misc():
    return named_record("MISC", "misc_probe", [sub("DELE", u32(0))])


def region_with(parts):
    return named_record("REGN", "regn_probe", [sub("FNAM", zstr("Test Region"))] + parts)


def sound_sub(name, chance):
    return sub("SNAM", fixed_text(name, 32) + bytes([chance]))


def person_with(parts):
    return named_record("NPC_", "npc_probe", [sub("FNAM", zstr("Test Person"))] + parts)


def wander_package():
    return sub("AI_W", bytes([1] * 14))


def travel_package(destination_x):
    return sub("AI_T", u32(destination_x) + bytes(12))


def travel_cell(cell_name):
    return sub("CNDT", zstr(cell_name))


def door_destination(destination_x):
    return sub("DODT", u32(destination_x) + bytes(20))


def door_cell(cell_name):
    return sub("DNAM", zstr(cell_name))


def wearable(record_type, body_parts, has_enchantment):
    data_type, data_size = ("AODT", 24) if record_type == "ARMO" else ("CTDT", 12)
    subs = [sub("MODL", zstr("item.nif")), sub(data_type, bytes(data_size))]
    for slot, male_part, female_part in body_parts:
        subs += [sub("INDX", bytes([slot])), sub("BNAM", zstr(male_part))]
        if female_part:
            subs.append(sub("CNAM", zstr(female_part)))
    if has_enchantment:
        subs.append(sub("ENAM", zstr("test_enchantment")))
    return named_record(record_type, "test_item", subs)


def quest_marker_cases():
    marker_added = versions(
        topic_with_response(None), ("quest_finished", topic_with_response("QSTF")), ("quest_name", topic_with_response("QSTN"))
    )
    marker_removed = versions(
        topic_with_response("QSTN"), ("marker_removed", topic_with_response(None)), ("same_as_base", topic_with_response("QSTN"))
    )
    return [
        case_t("f1_info_quest_marker", "INFO:hello|100", marker_added),
        case_t("f1b_info_quest_marker_removed", "INFO:hello|100", marker_removed),
    ]


def header_flag_cases():
    flagged = lambda bits: with_flags(small_misc("one"), bits)
    ignored_case = versions(small_misc("one"), ("ignored_flag", flagged(0x1000)), ("renamed", small_misc("two")))
    persistent_case = versions(small_misc("one"), ("persistent_flag", flagged(0x400)), ("renamed", small_misc("two")))
    return [
        case_t("f2_header_ignored_flag", "MISC:misc_probe", ignored_case),
        case_t("f2b_header_persistent_flag_control", "MISC:misc_probe", persistent_case),
    ]


def region_sound_case():
    base = region_with([sound_sub("sound_a", 10), sound_sub("sound_b", 20), sound_sub("sound_c", 30)])
    removed = region_with([sound_sub("sound_a", 10), sound_sub("sound_c", 30)])
    changed = region_with([sound_sub("sound_a", 10), sound_sub("sound_b", 20), sound_sub("sound_c", 40)])
    sounds = versions(base, ("removes_sound_b", removed), ("changes_sound_c", changed))
    return [case_t("f3_region_sound_removed", "REGN:regn_probe", sounds)]


def ai_package_cases():
    wander_then_travel = person_with([wander_package(), travel_package(1)])
    extra_wander = person_with([wander_package(), travel_package(1), wander_package()])
    package_order = versions(wander_then_travel, ("adds_wander", extra_wander), ("same_as_base", wander_then_travel))
    base_cell = person_with([travel_package(1), travel_cell("cell_one")])
    front_package = person_with([travel_package(2), travel_cell("cell_two"), travel_package(1), travel_cell("cell_one")])
    new_cell = person_with([travel_package(1), travel_cell("cell_one_b")])
    package_cells = versions(base_cell, ("adds_package_in_front", front_package), ("renames_cell", new_cell))
    return [
        case_t("m09_npc_ai_package_order", "NPC_:npc_probe", package_order),
        case_t("f3b_npc_ai_package_cells", "NPC_:npc_probe", package_cells),
    ]


def door_destination_case():
    base = person_with([door_destination(1), door_destination(2), door_cell("cell_two")])
    front = person_with([door_destination(0), door_cell("cell_zero"), door_destination(1), door_destination(2), door_cell("cell_two")])
    doors = versions(base, ("adds_door_in_front", front), ("same_as_base", base))
    return [case_t("f3c_npc_door_destinations", "NPC_:npc_probe", doors)]


def ingredient_payload():
    payload = bytes(56)
    payload = set_u32(payload, 8, 10)
    payload = set_u32(payload, 24, 5)
    return set_u32(payload, 40, DEFAULT_MISSING)


def ingredient_with(payload):
    return named_record("INGR", "ingr_probe", [sub("FNAM", zstr("Test Ingredient")), sub("IRDT", payload)])


def class_payload():
    payload = bytes(60)
    for slot in range(5):
        payload = set_u32(payload, 12 + 8 * slot, 10 + slot)
        payload = set_u32(payload, 16 + 8 * slot, slot)
    return payload


def class_with(payload):
    return named_record("CLAS", "clas_probe", [sub("FNAM", zstr("Test Class")), sub("CLDT", payload)])


def race_payload():
    return set_u32(set_u32(bytes(140), 0, 3), 4, 5)


def race_with(payload):
    return named_record("RACE", "race_probe", [sub("FNAM", zstr("Test Race")), sub("RADT", payload)])


def faction_payload():
    return set_u32(set_u32(bytes(240), 8, 10), 12, 10)


def faction_with(payload):
    return named_record("FACT", "fact_probe", [sub("FNAM", zstr("Test Faction")), sub("FADT", payload)])


def weather_with(first_chances):
    return region_with([sub("WEAT", bytes(first_chances))])


def color_with(payload):
    return region_with([sub("CNAM", payload)])


def one_value_cases():
    ingredient = ingredient_payload()
    ingredient_versions = versions(
        ingredient_with(ingredient),
        ("effect_changed", ingredient_with(set_u32(ingredient, 8, 11))),
        ("skill_changed", ingredient_with(set_u32(ingredient, 24, 7))),
    )
    clas = class_payload()
    class_versions = versions(
        class_with(clas),
        ("first_major_changed", class_with(set_u32(clas, 16, 5))),
        ("second_major_changed", class_with(set_u32(clas, 24, 5))),
    )
    race = race_payload()
    race_versions = versions(
        race_with(race), ("skill_changed", race_with(set_u32(race, 0, 4))), ("bonus_changed", race_with(set_u32(race, 4, 10)))
    )
    return [
        case_t("f4_ingredient_effect_slot", "INGR:ingr_probe", ingredient_versions),
        case_t("f4b_class_major_skills", "CLAS:clas_probe", class_versions),
        case_t("f4c_race_skill_and_bonus", "RACE:race_probe", race_versions),
    ]


def more_one_value_cases():
    color = bytes([10, 20, 30, 0])
    color_versions = versions(
        color_with(color), ("red_changed", color_with(set_byte(color, 0, 200))), ("green_changed", color_with(set_byte(color, 1, 201)))
    )
    faction = faction_payload()
    faction_versions = versions(
        faction_with(faction),
        ("first_requirement_changed", faction_with(set_u32(faction, 8, 20))),
        ("second_requirement_changed", faction_with(set_u32(faction, 12, 30))),
    )
    weather_versions = versions(
        weather_with([10, 10, 10, 10, 10, 10, 10, 30]),
        ("clear_and_foggy", weather_with([20, 0, 10, 10, 10, 10, 10, 30])),
        ("clear_and_cloudy", weather_with([10, 20, 0, 10, 10, 10, 10, 30])),
    )
    return [
        case_t("f4d_region_map_color", "REGN:regn_probe", color_versions),
        case_t("f4e_faction_rank_requirement", "FACT:fact_probe", faction_versions),
        case_t("f4f_region_weather_chances", "REGN:regn_probe", weather_versions),
    ]


def deletion_case():
    deletion = versions(
        small_misc("one"), ("changes_name", small_misc("two")), ("deletes_record", deleted_misc()), ("changes_name_again", small_misc("three"))
    )
    return [case_t("deletion_changed_again_after_delete", "MISC:misc_probe", deletion)]


def wearable_cases():
    helm, cuirass, boots = (1, "a_helm", ""), (3, "a_cuirass", "a_cuirass_f"), (7, "a_boots", "")
    cases = []
    for record_type in ("ARMO", "CLOT"):
        base = wearable(record_type, [helm, cuirass, boots], True)
        first = wearable(record_type, [helm, (3, "b_cuirass", "a_cuirass_f")], False)
        second = wearable(record_type, [helm, (3, "a_cuirass", "c_cuirass_f"), boots, (9, "a_new", "")], True)
        parts = versions(base, ("removes_enchantment_and_boots", first), ("changes_female_part_and_adds_one", second))
        cases.append(case_t("armor_parts_" + record_type.lower() + "_before_enchantment", record_type + ":test_item", parts))
    return cases


def all_cases():
    cases = quest_marker_cases() + header_flag_cases() + region_sound_case() + ai_package_cases()
    return cases + door_destination_case() + one_value_cases() + more_one_value_cases() + deletion_case() + wearable_cases()


def write_case(output_folder, case):
    case_folder = os.path.join(output_folder, case.folder_name)
    os.makedirs(case_folder, exist_ok=True)
    for index, (file_name, body) in enumerate(case.plugin_bodies):
        path = os.path.join(case_folder, file_name)
        with open(path, "wb") as plugin_file:
            plugin_file.write(plugin_header(index > 0) + body)
        stamp = STAMP_START + index * STAMP_STEP
        os.utime(path, (stamp, stamp))


def main():
    if len(sys.argv) != 2:
        print("usage: make_decision_samples.py <output folder>")
        return 2
    output_folder = sys.argv[1]
    for case in all_cases():
        write_case(output_folder, case)
        print(case.folder_name + "\t" + case.record_id)
    return 0


if __name__ == "__main__":
    sys.exit(main())
