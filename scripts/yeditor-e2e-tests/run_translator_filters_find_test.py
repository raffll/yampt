"""yTranslator end-to-end: type and status filters, toolbar search with Aa and .*, Find & Replace with Replace All.
Part of the end-to-end suite (scripts/test-runners/run_e2e_tests.py). Synthetic dictionaries only (translator_fixture.py),
a temporary copy of the build and a temporary yTranslator.ini. The rows shown in the table are read from the table cells
after every filter change; Replace All is also checked in the saved JSON file.
Scenarios: type_filter, status_filter, search_case_sensitive, search_regex, find_replace_all.
Usage: py scripts/yeditor-e2e-tests/run_translator_filters_find_test.py [--config Release] [--only a,b] [--keep] [--list]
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

inn_key = "inn_id"
dagger_key = "WEAP^dagger_id"
ring_key = "MISC^ring_id"
cap_key = "CLOT^cap_id"
shield_key = "ARMO^shield_id"


def expect_shown(session, expected_keys, context):
    shown = set(session.shown_keys())
    expected = {display_key(key) for key in expected_keys}
    expect(shown == expected, f"{context}: shown {sorted(shown)}, expected {sorted(expected)}")


def scenario_type_filter(session):
    session.open_dictionary(fixture.items_name)
    session.pick_list_item("Filters", "Cells")
    expect_shown(session, [inn_key], "Cells")
    session.pick_list_item("Filters", "Names: Armor")
    expect_shown(session, [shield_key], "Names: Armor")
    session.pick_list_item("Filters", "All")
    expect_shown(session, fixture.item_keys, "All")
    return "Cells shows inn_id, Names: Armor shows the shield, All shows all five rows"


def scenario_status_filter(session):
    session.open_dictionary(fixture.items_name)
    session.pick_list_item("Statuses", "Translated")
    expect_shown(session, [cap_key], "Translated")
    session.pick_list_item("Statuses", "Untranslated")
    expect_shown(session, [inn_key, dagger_key, ring_key], "Untranslated")
    session.pick_list_item("Statuses", "In Progress")
    expect_shown(session, [shield_key], "In Progress")
    session.pick_list_item("Statuses", "All")
    expect_shown(session, fixture.item_keys, "All")
    return "Translated, Untranslated and In Progress each list their rows, All restores five"


def scenario_search_case_sensitive(session):
    session.open_dictionary(fixture.items_name)
    expect(not session.set_toolbar_toggle("Aa", False), "Aa is on at start")
    session.set_toolbar_text("silver")
    expect_shown(session, [inn_key, dagger_key, shield_key], "silver, Aa off")
    session.set_toolbar_toggle("Aa", True)
    expect_shown(session, [], "silver, Aa on")
    session.set_toolbar_text("Silver")
    expect_shown(session, [inn_key, dagger_key, shield_key], "Silver, Aa on")
    session.set_toolbar_text("SILVER")
    expect_shown(session, [], "SILVER, Aa on")
    session.clear_toolbar()
    expect_shown(session, fixture.item_keys, "after Clear")
    return "silver finds three rows with Aa off and none with Aa on; Silver finds three; Clear restores five"


def scenario_search_regex(session):
    session.open_dictionary(fixture.items_name)
    session.set_toolbar_toggle(".*", True)
    session.set_toolbar_text("^Silver (Dagger|Shield)$")
    expect_shown(session, [dagger_key, shield_key], "anchored regex")
    session.set_toolbar_text("(")
    expect_shown(session, [], "invalid regex")
    session.set_toolbar_text("Plain (Ring|Cap)")
    expect_shown(session, [ring_key, cap_key], "regex after the invalid one")
    session.clear_toolbar()
    expect_shown(session, fixture.item_keys, "after Clear")
    return "anchored regex finds two rows, an invalid pattern shows no rows and the app keeps working"


def scenario_find_replace_all(session):
    session.open_dictionary(fixture.items_name)
    session.replace_all("Srebrn", "Zloct")
    message = session.status_message()
    expect("Replaced in 1 entries" in message, f"status bar '{message}'")
    row = session.row_for(shield_key)
    expect(row["Translation"] == "Zlocta tarcza", f"shield translation '{row['Translation']}'")
    expect(session.row_for(cap_key)["Translation"] == "Zwykla czapka", "the cap translation changed")
    expect(session.title() == "yTranslator *", f"title '{session.title()}'")
    session.save()
    saved = fixture.read_saved_entry(session.workspace, fixture.items_name, shield_key)
    expect(saved["new"] == "Zlocta tarcza", f"saved new '{saved['new']}'")
    return "Replace All changed one entry ('Zlocta tarcza'), status bar and title reported it, the file holds it"


scenarios = {
    "type_filter": scenario_type_filter,
    "status_filter": scenario_status_filter,
    "search_case_sensitive": scenario_search_case_sensitive,
    "search_regex": scenario_search_regex,
    "find_replace_all": scenario_find_replace_all,
}

if __name__ == "__main__":
    sys.exit(main(__doc__, scenarios))
