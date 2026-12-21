"""yTranslator end-to-end: open dictionaries from a workspace, select an entry, type and commit, set a status, save.
Part of the end-to-end suite (scripts/test-runners/run_e2e_tests.py). Synthetic dictionaries only (translator_fixture.py:
common_items.json and common_other.json in a temporary workspace folder listed in a temporary yTranslator.ini), a
temporary copy of the build, no network. Values are read from the table cells, the editors, the window title and the
saved JSON file.
Scenarios: open_workspace, select_entry, type_and_commit, status_keys, save_to_disk.
Usage: py scripts/yeditor-e2e-tests/run_translator_edit_save_test.py [--config Release] [--only a,b] [--keep] [--list]
Needs x64/<config>/yTranslator.exe and an unlocked interactive desktop. Exit code 0 when every scenario passes.
"""
import os
import sys
script_dir = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, script_dir)
import translator_fixture as fixture  # noqa: E402
from scenario_runner import expect  # noqa: E402
from translator_script import main  # noqa: E402
from translator_session import display_key  # noqa: E402

dagger_key = "WEAP^dagger_id"
typed_text = "Srebrny sztylet"
status_names = {"untranslated": "Untranslated", "translated": "Translated", "in_progress": "In Progress"}


def expected_rows():
    return {key: (old, new, status_names[status])
            for rows in fixture.items_rows.values() for key, old, new, status in rows}


def scenario_open_workspace(session):
    session.tab("Files")
    names = [item.element_info.name for item in session.window().descendants(control_type="TreeItem")]
    for name in (fixture.items_name, fixture.other_name):
        expect(name in names, f"{name} not in the sidebar, items {names}")
    session.open_dictionary(fixture.items_name)
    shown = {row["Key"]: (row["Original"], row["Translation"], row["Status"]) for row in session.rows()}
    expect(shown == {display_key(key): values for key, values in expected_rows().items()}, f"rows {shown}, expected {expected_rows()}")
    session.open_dictionary(fixture.other_name)
    other = [(row["Key"], row["Original"]) for row in session.rows()]
    expect(other == [(display_key("CLOT^boots_id"), "Old Boots")], f"other dictionary rows {other}")
    return f"5 rows of {fixture.items_name} and the {fixture.other_name} row listed"


def scenario_select_entry(session):
    session.open_dictionary(fixture.items_name)
    session.click_row(dagger_key)
    expect(session.original_text() == "Silver Dagger", f"original panel '{session.original_text()}'")
    expect(session.translation_text() == "", f"translation editor '{session.translation_text()}'")
    session.click_row("CLOT^cap_id")
    expect(session.translation_text() == "Zwykla czapka", f"cap editor '{session.translation_text()}'")
    return "selecting a row shows its original and translation in the two editors"


def scenario_type_and_commit(session):
    session.open_dictionary(fixture.items_name)
    expect(session.title() == "yTranslator", f"title before the edit '{session.title()}'")
    session.click_row(dagger_key)
    session.type_translation(typed_text)
    session.commit()
    row = session.row_for(dagger_key)
    expect(row["Translation"] == typed_text, f"translation cell '{row['Translation']}'")
    expect(row["Status"] == "In Progress", f"status cell '{row['Status']}'")
    expect(session.title() == "yTranslator *", f"title after the edit '{session.title()}'")
    return f"Shift+Enter put '{typed_text}' in the cell with status In Progress, title '{session.title()}'"


def scenario_status_keys(session):
    session.open_dictionary(fixture.items_name)
    session.click_row(dagger_key)
    session.type_translation(typed_text)
    session.commit()
    session.click_row(dagger_key)
    observed = []
    for keys, expected in (("{F10}", "Translated"), ("{F9}", "In Progress"), ("{DELETE}", "Untranslated")):
        session.press(keys)
        row = session.row_for(dagger_key)
        expect(row["Status"] == expected, f"after {keys}: status '{row['Status']}', expected '{expected}'")
        observed.append(f"{keys}={row['Status']}")
    final = session.row_for(dagger_key)
    expect(final["Translation"] == "", f"after Del the translation cell is '{final['Translation']}'")
    return ", ".join(observed) + ", translation cleared"


def scenario_save_to_disk(session):
    session.open_dictionary(fixture.items_name)
    session.click_row(dagger_key)
    session.type_translation(typed_text)
    session.commit()
    session.click_row(dagger_key)
    session.press("{F10}")
    session.save()
    expect(session.title() == "yTranslator", f"title after save '{session.title()}'")
    saved = fixture.read_saved_entry(session.workspace, fixture.items_name, dagger_key)
    expect(saved["new"] == typed_text, f"saved new '{saved['new']}'")
    expect(saved["status"] == fixture.translated_status, f"saved status '{saved['status']}'")
    for rows in fixture.items_rows.values():
        for key, old, new, status in rows:
            if key == dagger_key:
                continue
            entry = fixture.read_saved_entry(session.workspace, fixture.items_name, key)
            expect((entry["old"], entry["new"], entry["status"]) == (old, new, status), f"{key} changed: {entry}")
    return f"file holds new='{typed_text}', status={saved['status']}; the other four entries are unchanged"


scenarios = {
    "open_workspace": scenario_open_workspace,
    "select_entry": scenario_select_entry,
    "type_and_commit": scenario_type_and_commit,
    "status_keys": scenario_status_keys,
    "save_to_disk": scenario_save_to_disk,
}

if __name__ == "__main__":
    sys.exit(main(__doc__, scenarios))
