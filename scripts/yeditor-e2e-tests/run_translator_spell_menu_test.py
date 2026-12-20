"""End-to-end test: right-clicking a misspelled word in the yTranslator translation editor shows spelling suggestions.
Runs the real yTranslator window from a snapshot copy in a temporary folder. The snapshot gets a temporary
yTranslator.ini that points at a tiny synthetic spell dictionary (words hello and world) and at a synthetic dictionary
files with one entry each, whose translations are "helo world" and "zzzq". Nothing touches the user's yTranslator.ini.
Checks: right-click on the misspelled "helo" lists the suggestion "hello" and "Add to dictionary", choosing "hello"
replaces the word; right-click on the correct word "world" shows no "Add to dictionary" item; right-click on "zzzq",
choosing "Add to dictionary" and right-clicking it again shows no "Add to dictionary" item.
Usage:
  py scripts/yeditor-e2e-tests/run_translator_spell_menu_test.py [--config Release] [--keep]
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
dictionary_names = ["spell_menu_first.json", "spell_menu_second.json"]
add_label = "Add to dictionary"
header_bottom_offset = 30
row_height = 30
first_word_offset = (15, 10)
rows = [("item_one", "Silver Dagger", "helo world"), ("item_two", "Plain Ring", "zzzq")]
class check_failure_t(Exception):
    pass
def expect(condition, message):
    if not condition:
        raise check_failure_t(message)
def prepare_app_folder(work, app_folder):
    workspace = os.path.join(work, "workspace")
    os.makedirs(workspace)
    for dictionary_name, (key, old, new) in zip(dictionary_names, rows):
        entry = {"key": key, "old": old, "new": new, "status": "translated"}
        with open(os.path.join(workspace, dictionary_name), "w", encoding="utf-8") as handle:
            json.dump({"FNAM": [entry]}, handle, indent=2)
    aff_path = os.path.join(work, "synthetic.aff")
    dic_path = os.path.join(work, "synthetic.dic")
    with open(aff_path, "w", encoding="utf-8") as handle:
        handle.write("SET UTF-8\n")
    with open(dic_path, "w", encoding="utf-8") as handle:
        handle.write("2\nhello\nworld\n")
    ini_text = ("[Language]\nNativeLanguage=PL\nForeignLanguage=EN\nNativeTag=PL\nForeignTag=EN\n"
                f"SpellAffPath={aff_path.replace(chr(92), '/')}\nSpellDicPath={dic_path.replace(chr(92), '/')}\n\n"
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
def launch_app(app_folder):
    subprocess.Popen([os.path.join(app_folder, "yTranslator.exe")], cwd=app_folder)
    poll("yTranslator window", lambda: ui_driver.find_window(main_window, 5), 40)
    time.sleep(3.0)
    app_window = window()
    app_window.set_focus()
    poll("dictionaries in the sidebar", lambda: sidebar_item(dictionary_names[-1]), 20)
def sidebar_item(name):
    for item in window().descendants(control_type="TreeItem"):
        if item.element_info.name == name:
            return item
    return None
def select_dictionary_row(dictionary_name):
    sidebar_item(dictionary_name).click_input()
    time.sleep(2.0)
    app_window = window()
    table = [control for control in app_window.descendants(control_type="Table")
             if control.element_info.class_name == "record_table_view_t"][0]
    rectangle = table.rectangle()
    point_y = rectangle.top - app_window.rectangle().top + header_bottom_offset + row_height // 2
    point_x = rectangle.left - app_window.rectangle().left + 200
    app_window.click_input(coords=(point_x, point_y))
    time.sleep(1.0)
def translation_editor(expected_text):
    def find():
        for control in window().descendants(control_type="Edit"):
            if control.element_info.class_name == "translation_edit_view_t" and control.is_visible():
                if control.window_text() == expected_text:
                    return control
        return None
    return poll(f"translation editor showing {expected_text!r}", find, 15)
def open_menu_on_first_word(editor):
    editor.click_input(button="right", coords=first_word_offset)
    time.sleep(1.0)
    return [item.element_info.name for item in ui_driver.visible_menu_items() if item.element_info.name]
def close_menu():
    keyboard.send_keys("{ESC}")
    time.sleep(0.5)
def has_add_item(labels):
    return any(add_label in label for label in labels)
def run_checks():
    select_dictionary_row(dictionary_names[0])
    editor = translation_editor("helo world")
    labels = open_menu_on_first_word(editor)
    expect("hello" in labels, f"misspelled word: suggestion hello missing, menu {labels}")
    expect(has_add_item(labels), f"misspelled word: {add_label} missing, menu {labels}")
    print("pass misspelled word: suggestion and Add to dictionary listed")
    ui_driver.click_menu_item("hello")
    time.sleep(1.0)
    translation_editor("hello world")
    print("pass suggestion replaces the misspelled word")
    labels = open_menu_on_first_word(editor)
    close_menu()
    expect(not has_add_item(labels), f"correct word: unexpected {add_label}, menu {labels}")
    expect(len(labels) > 0, "correct word: the standard editor menu is missing")
    print("pass correct word: standard editor menu without Add to dictionary")
    select_dictionary_row(dictionary_names[1])
    editor = translation_editor("zzzq")
    labels = open_menu_on_first_word(editor)
    expect(has_add_item(labels), f"second misspelled word: {add_label} missing, menu {labels}")
    ui_driver.click_menu_item(add_label)
    time.sleep(1.0)
    labels = open_menu_on_first_word(editor)
    close_menu()
    expect(not has_add_item(labels), f"after Add to dictionary: menu still offers it, menu {labels}")
    print("pass Add to dictionary: the word is no longer offered")
    return 0
def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--config", default="Release")
    parser.add_argument("--keep", action="store_true")
    arguments = parser.parse_args()
    sys.stdout.reconfigure(errors="replace")
    work = tempfile.mkdtemp(prefix="yampt_spell_menu_")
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