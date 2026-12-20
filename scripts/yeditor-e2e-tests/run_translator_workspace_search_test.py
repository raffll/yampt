"""End-to-end test: the Search tab of yTranslator searches every open dictionary and opens a result.
Runs the real yTranslator window from a snapshot copy in a temporary folder. The snapshot gets a temporary
yTranslator.ini that points at a synthetic workspace with two dictionary files; the first holds the entries "Plain Cap" and
"Silver Dagger", the second holds "Silver Ring". Nothing touches the user's yTranslator.ini.
Checks: searching "silver" in the Search tab lists exactly the two matching entries with their dictionary names; clicking the
result of the second dictionary opens it and loads its translation into the editor; clicking the result of the first dictionary
opens that dictionary and selects its second row (not its first row).
Usage:
  py scripts/yeditor-e2e-tests/run_translator_workspace_search_test.py [--config Release] [--keep]
Needs x64/<config>/yTranslator.exe built. Only one UI driven app may run at a time. Exit code 0 when every check passes.
"""
import argparse
import json
import os
import shutil
import subprocess
import sys
import tempfile
import time
script_dir = os.path.dirname(os.path.abspath(__file__))
repo_root = os.path.dirname(os.path.dirname(script_dir))
sys.path.insert(0, script_dir)
import snapshot_build_output  # noqa: E402
import ui_driver  # noqa: E402
from pywinauto import keyboard  # noqa: E402
from yeditor_actions import poll  # noqa: E402
main_window = r"^yTranslator"
first_dictionary = "search_first.json"
second_dictionary = "search_second.json"
dictionaries = {
    first_dictionary: [("cap_id", "Plain Cap", "Zwykla czapka"), ("dagger_id", "Silver Dagger", "Srebrny sztylet alpha")],
    second_dictionary: [("ring_id", "Silver Ring", "Srebrny pierscien beta")],
}
results_name = "workspace_search_results"
phrase_name = "workspace_search_phrase"
header_height = 30
row_height = 22
result_column_count = 4
class check_failure_t(Exception):
    pass
def expect(condition, message):
    if not condition:
        raise check_failure_t(message)
def prepare_app_folder(work, app_folder):
    workspace = os.path.join(work, "workspace")
    os.makedirs(workspace)
    for name, rows in dictionaries.items():
        entries = [{"key": key, "old": old, "new": new, "status": "translated"} for key, old, new in rows]
        with open(os.path.join(workspace, name), "w", encoding="utf-8") as handle:
            json.dump({"FNAM": entries}, handle, indent=2)
    ini_text = ("[Language]\nNativeLanguage=PL\nForeignLanguage=EN\nNativeTag=PL\nForeignTag=EN\n\n"
                f"[WorkspaceRoots]\nCount=1\nPath0={workspace.replace(chr(92), '/')}\n")
    with open(os.path.join(app_folder, "yTranslator.ini"), "w", encoding="utf-8") as handle:
        handle.write(ini_text)
def stop_app(app_folder):
    folder = app_folder.replace("'", "''")
    script = (f"Get-Process yTranslator -ErrorAction SilentlyContinue | "
              f"Where-Object {{ $_.Path -like '{folder}\\*' }} | Stop-Process -Force")
    subprocess.run(["powershell", "-NoProfile", "-Command", script], capture_output=True)
def window():
    return ui_driver.find_window(main_window, 10)
def sidebar_item(name):
    for item in window().descendants(control_type="TreeItem"):
        if item.element_info.name == name:
            return item
    return None
def launch_app(app_folder):
    subprocess.Popen([os.path.join(app_folder, "yTranslator.exe")], cwd=app_folder)
    poll("yTranslator window", lambda: ui_driver.find_window(main_window, 5), 40)
    time.sleep(3.0)
    window().set_focus()
    poll("dictionaries in the sidebar", lambda: sidebar_item(second_dictionary), 20)
def control_named(automation_id, control_type):
    for control in window().descendants(control_type=control_type):
        if control.element_info.automation_id.endswith("." + automation_id):
            return control
    return None
def results_tree():
    return poll("search results list", lambda: control_named(results_name, "Tree"), 10)
def result_rows():
    tree = results_tree()
    return [item for item in tree.descendants(control_type="TreeItem")]
def show_search_tab():
    tab = [item for item in window().descendants(control_type="TabItem") if item.window_text() == "Search"][0]
    tab.click_input()
    time.sleep(1.0)
def search_for(phrase):
    show_search_tab()
    field = poll("search field", lambda: control_named(phrase_name, "Edit"), 10)
    field.click_input()
    keyboard.send_keys(phrase + "{ENTER}")
    time.sleep(1.5)
def click_result_row(row_index):
    tree = results_tree()
    rectangle = tree.rectangle()
    app_rectangle = window().rectangle()
    point_y = rectangle.top - app_rectangle.top + header_height + row_index * row_height + row_height // 2
    point_x = rectangle.left - app_rectangle.left + 40
    window().click_input(coords=(point_x, point_y))
    time.sleep(2.0)
def result_dictionary_names():
    cells = [row.element_info.name for row in result_rows()]
    return cells[::result_column_count]
def translation_editor_text():
    for control in window().descendants(control_type="Edit"):
        if control.element_info.class_name == "translation_edit_view_t" and control.is_visible():
            return control.window_text()
    return None
def expect_editor(expected_text, description):
    poll(description, lambda: translation_editor_text() == expected_text, 10)
def run_checks():
    search_for("silver")
    names = result_dictionary_names()
    cells = [row.element_info.name for row in result_rows()]
    expect(len(names) == 2, f"expected two results, got cells {cells}")
    expect(cells[1:4] == ["dagger_id", "Silver Dagger", "Srebrny sztylet alpha"], f"first result cells wrong: {cells}")
    order = [first_dictionary, second_dictionary]
    expect(sorted(names) == sorted(order), f"results name the wrong dictionaries: {names}")
    print("pass the search lists the two matching entries with their dictionary names")
    second_row = names.index(second_dictionary)
    click_result_row(second_row)
    expect_editor("Srebrny pierscien beta", "second dictionary result loads its translation")
    print("pass clicking a result opens its dictionary and loads the entry")
    first_row = names.index(first_dictionary)
    show_search_tab()
    click_result_row(first_row)
    expect_editor("Srebrny sztylet alpha", "first dictionary result loads its translation")
    print("pass clicking a result in another dictionary selects the matching row, not the first row")
    return 0
def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--config", default="Release")
    parser.add_argument("--keep", action="store_true")
    arguments = parser.parse_args()
    sys.stdout.reconfigure(errors="replace")
    work = tempfile.mkdtemp(prefix="yampt_workspace_search_")
    app_folder = os.path.join(work, "app")
    snapshot_build_output.snapshot(os.path.join(repo_root, "x64", arguments.config), app_folder)
    prepare_app_folder(work, app_folder)
    try:
        launch_app(app_folder)
        return run_checks()
    except check_failure_t as failure:
        print(f"fail {failure}")
        return 1
    finally:
        stop_app(app_folder)
        if not arguments.keep:
            shutil.rmtree(work, ignore_errors=True)
if __name__ == "__main__":
    sys.exit(main())
