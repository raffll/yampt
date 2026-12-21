"""Shared synthetic workspace of the common-path yTranslator end-to-end scripts (library, no real game file).
Two dictionaries in one workspace folder: common_items.json (chapter FNAM: WEAP^dagger_id, MISC^ring_id, CLOT^cap_id translated,
ARMO^shield_id in progress; chapter CELL: inn_id) and common_other.json (one entry). Also writes the temporary
yTranslator.ini that lists the workspace and reads a saved dictionary back.
"""
import json
import os

items_name = "common_items.json"
other_name = "common_other.json"
untranslated_status = "untranslated"
translated_status = "translated"
in_progress_status = "in_progress"
items_rows = {
    "FNAM": [
        ("WEAP^dagger_id", "Silver Dagger", "", untranslated_status),
        ("MISC^ring_id", "Plain Ring", "", untranslated_status),
        ("CLOT^cap_id", "Plain Cap", "Zwykla czapka", translated_status),
        ("ARMO^shield_id", "Silver Shield", "Srebrna tarcza", in_progress_status),
    ],
    "CELL": [("inn_id", "Silver Inn", "", untranslated_status)],
}
other_rows = {"FNAM": [("CLOT^boots_id", "Old Boots", "", untranslated_status)]}
item_keys = ["inn_id", "WEAP^dagger_id", "MISC^ring_id", "CLOT^cap_id", "ARMO^shield_id"]
language_block = "[Language]\nNativeLanguage=PL\nForeignLanguage=EN\nNativeTag=PL\nForeignTag=EN\n"


def entry_json(row):
    key, old, new, status = row
    return {"key": key, "old": old, "new": new, "status": status}


def write_dictionary(workspace, name, rows_by_chapter):
    body = {chapter: [entry_json(row) for row in rows] for chapter, rows in rows_by_chapter.items()}
    with open(os.path.join(workspace, name), "w", encoding="utf-8") as handle:
        json.dump(body, handle, indent=2)


def write_workspace(work_dir):
    workspace = os.path.join(work_dir, "workspace")
    os.makedirs(workspace, exist_ok=True)
    write_dictionary(workspace, items_name, items_rows)
    write_dictionary(workspace, other_name, other_rows)
    return workspace


def ini_text(workspace, extra_sections=""):
    root = workspace.replace("\\", "/")
    return (f"{language_block}\n[Editor]\nSidebarVisible=true\nBottomVisible=true\n\n"
            f"[WorkspaceRoots]\nCount=1\nPath0={root}\n\n{extra_sections}")


def read_saved_entry(workspace, name, key):
    with open(os.path.join(workspace, name), encoding="utf-8") as handle:
        saved = json.load(handle)
    matches = [entry for entries in saved.values() for entry in entries if entry["key"] == key]
    return matches[0]
