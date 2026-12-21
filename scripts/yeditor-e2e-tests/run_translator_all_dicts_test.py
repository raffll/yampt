"""End-to-end test: the All Dicts toggle of yTranslator.
Runs the real yTranslator window from a snapshot copy in a temporary folder. The snapshot gets a temporary yTranslator.ini
that points at a synthetic workspace with two dictionary files; alpha.json holds "Plain Cap" and "Silver Dagger", beta.json
holds "Silver Ring". Nothing touches the user's yTranslator.ini.
Checks: the All Dicts button starts off; with it on and the text "silver" typed, the Records table lists the active
dictionary's row followed by the read-only row of the other dictionary; selecting the read-only row loads its translation in
the editor, read-only, and the active dictionary does not change; double-clicking its translation cell does not open an
editor; opening the other dictionary swaps the editable and the read-only part.
Usage:
  py scripts/yeditor-e2e-tests/run_translator_all_dicts_test.py [--config Release] [--keep]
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
first_dictionary = "alpha.json"
second_dictionary = "beta.json"
dictionaries = {
    first_dictionary: [("cap_id", "Plain Cap", "Zwykla czapka"), ("dagger_id", "Silver Dagger", "Srebrny sztylet alpha")],
    second_dictionary: [("ring_id", "Silver Ring", "Srebrny pierscien beta")],
}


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
        if item.element_info.name == name and "sidebar_view_t" in item.element_info.automation_id:
            return item
    return None


def launch_app(app_folder):
    subprocess.Popen([os.path.join(app_folder, "yTranslator.exe")], cwd=app_folder)
    poll("yTranslator window", lambda: ui_driver.find_window(main_window, 5), 40)
    time.sleep(3.0)
    window().maximize()
    time.sleep(1.0)
    window().set_focus()
    poll("dictionaries in the sidebar", lambda: sidebar_item(second_dictionary), 20)


def control_named(automation_id, control_type=None):
    for control in window().descendants(control_type=control_type):
        if control.element_info.automation_id.endswith("." + automation_id):
            return control
    return None


def open_dictionary(name):
    sidebar_item(name).click_input()
    time.sleep(1.5)


def table_cells():
    table = poll("records table", lambda: control_named("records_table", "Table"), 10)
    return [cell.element_info.name for cell in table.descendants(control_type="DataItem")]


def translation_editor():
    for control in window().descendants(control_type="Edit"):
        if control.element_info.class_name == "translation_edit_view_t" and control.is_visible():
            return control
    return None


def type_search(text):
    field = poll("search field", lambda: control_named("records_search_field", "Edit"), 10)
    field.click_input()
    keyboard.send_keys("^a{BACKSPACE}" + text)
    time.sleep(1.5)


def click_table_row(row_index, column_index):
    table = control_named("records_table", "Table")
    cells = table.descendants(control_type="DataItem")
    cells[row_index * column_count() + column_index].click_input()
    time.sleep(1.0)


def column_count():
    table = control_named("records_table", "Table")
    return len([item for item in table.descendants(control_type="Header")])


def active_file_label():
    for control in window().descendants(control_type="Text"):
        if control.window_text().endswith(".json"):
            return control.window_text()
    return ""


def beta_leads(cells):
    return "Silver Ring" in cells and "Silver Dagger" in cells and cells.index("Silver Ring") < cells.index("Silver Dagger")


def toggle_is_on(button):
    return button.get_toggle_state() == 1 if hasattr(button, "get_toggle_state") else button.iface_toggle.CurrentToggleState == 1


def run_checks():
    open_dictionary(first_dictionary)
    toggle = poll("All Dicts button", lambda: control_named("all_dicts_toggle"), 10)
    expect(not toggle_is_on(toggle), "All Dicts must start off")
    print("pass the All Dicts button starts off")
    type_search("silver")
    cells = table_cells()
    expect("Silver Ring" not in cells and "Silver Dagger" in cells, f"toggle off must show only the active rows: {cells}")
    regex_toggle = control_named("search_regex_toggle")
    regex_toggle.click_input()
    expect(toggle_is_on(regex_toggle), "the .* button must turn on")
    toggle.click_input()
    time.sleep(1.5)
    cells = table_cells()
    expect("Silver Ring" in cells and cells.index("Silver Dagger") < cells.index("Silver Ring"), f"ring must follow dagger: {cells}")
    expect(second_dictionary in cells, f"Dictionary column must name the source: {cells}")
    print("pass the other dictionary's row follows the active rows and names its dictionary")
    ring_index = cells.index("Silver Ring")
    columns = column_count()
    click_table_row(ring_index // columns, 0)
    editor = translation_editor()
    poll("read-only translation loaded", lambda: editor.window_text() == "Srebrny pierscien beta", 10)
    expect(editor.iface_value.CurrentIsReadOnly, "the editor must be read-only for another dictionary's row")
    expect(active_file_label().endswith("/" + first_dictionary), f"active dictionary changed: {active_file_label()}")
    print("pass selecting a read-only row loads it read-only")
    click_table_row(ring_index // columns, 3)
    click_table_row(ring_index // columns, 3)
    keyboard.send_keys("{F2}changed{ENTER}")
    time.sleep(1.0)
    expect("changed" not in " ".join(table_cells()), "a read-only row must not be edited")
    print("pass a read-only row cannot be edited")
    open_dictionary(second_dictionary)
    poll("beta rows lead after the switch", lambda: beta_leads(table_cells()), 10)
    cells = table_cells()
    expect(cells[-1] == first_dictionary, f"after the switch alpha must be the read-only part: {cells}")
    expect(toggle_is_on(control_named("all_dicts_toggle")), "All Dicts must stay on after a switch")
    expect(control_named("records_search_field", "Edit").window_text() == "silver", "the search text must stay after a switch")
    expect(toggle_is_on(control_named("search_regex_toggle")), "the .* button must stay on after a switch")
    print("pass switching the dictionary swaps the editable and the read-only rows")
    return 0


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--config", default="Release")
    parser.add_argument("--keep", action="store_true")
    arguments = parser.parse_args()
    sys.stdout.reconfigure(errors="replace")
    work = tempfile.mkdtemp(prefix="yampt_all_dicts_")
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