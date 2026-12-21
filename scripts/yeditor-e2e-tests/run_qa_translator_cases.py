"""Run work-editor QA cases A1-A10 and F3 against the real yTranslator window (part of the end-to-end suite).
Runs on any machine at any time: the script copies the build to a temporary work folder (<work>\\app) with a temporary
yTranslator.ini, and removes the work folder at the end unless --keep. The user's yTranslator.ini is never read or
written; no real game file, network or key is used.
Setup written by this script into <work>\\translator: a small synthetic dictionary (topics quest, ancestor, tomb; one
response that mentions all three; item names; two cells that contain item names) and a yTranslator.ini in <work>\\app
whose only workspace folder is <work>\\translator\\workspace. The underline of a topic is checked by comparing
screenshots of the Original panel (an underlined topic changes pixels, an equal image means no underline) and by the
Annotations tab text. Row and editor click points and the Original panel rectangle come from UI Automation rectangles
of the live window (translator_actions.py), so the result does not depend on resolution or window size.
Results: <work>\\translator\\results.json.
Usage:
  py scripts/yeditor-e2e-tests/run_qa_translator_cases.py [--config Release] [--keep]
Needs x64/<config>/yTranslator.exe built. Only one UI driven app may run at a time. Exit code 0 when every case passes.
"""
import argparse
import json
import os
import subprocess
import sys
import time
import traceback

from PIL import ImageGrab, ImageChops

script_dir = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, script_dir)
import ui_driver  # noqa: E402
from e2e_workbench import workbench_t  # noqa: E402
from translator_actions import original_panel_box, row_point, translation_editor_point  # noqa: E402
from yeditor_actions import poll, step_error_t  # noqa: E402

main_window = r"^yTranslator"
row_order = ["cell_one", "cell_two", "quest", "ancestor", "tomb", "item_dagger", "item_same", "info_one"]

dictionary_text = {
    "DIAL": [("quest", "quest"), ("ancestor", "ancestor"), ("tomb", "tomb")],
    "INFO": [("info_one", "Tell me about the quest, the ancestor and the tomb.")],
    "FNAM": [("item_dagger", "Silver Dagger"), ("item_same", "Plain Ring")],
    "CELL": [("cell_one", "Silver Dagger Shop"), ("cell_two", "Plain Ring Inn")],
}


class qa_failure_t(Exception):
    pass


def expect(condition, message):
    if not condition:
        raise qa_failure_t(message)


def write_fixture(work_dir):
    workspace = os.path.join(work_dir, "translator", "workspace")
    os.makedirs(workspace, exist_ok=True)
    dictionary = {
        chapter: [{"key": key, "old": old, "new": "", "status": "untranslated"} for key, old in entries]
        for chapter, entries in dictionary_text.items()
    }
    with open(os.path.join(workspace, "qa_dict.json"), "w", encoding="utf-8") as handle:
        json.dump(dictionary, handle, indent=2)
    root = workspace.replace("\\", "/")
    ini_text = ("[Language]\nNativeLanguage=PL\nForeignLanguage=EN\nNativeTag=PL\nForeignTag=EN\n\n"
                f"[Editor]\nSidebarVisible=true\nBottomVisible=true\n\n[WorkspaceRoots]\nCount=1\nPath0={root}\n")
    with open(os.path.join(work_dir, "app", "yTranslator.ini"), "w", encoding="utf-8") as handle:
        handle.write(ini_text)


class translator_app_t:
    def __init__(self, work_dir):
        self.exe_path = os.path.join(work_dir, "app", "yTranslator.exe")

    def stop(self):
        folder = os.path.dirname(self.exe_path).replace("'", "''")
        script = (f"Get-Process yTranslator -ErrorAction SilentlyContinue | "
                  f"Where-Object {{ $_.Path -like '{folder}\\*' }} | Stop-Process -Force")
        subprocess.run(["powershell", "-NoProfile", "-Command", script], capture_output=True)

    def launch(self):
        self.stop()
        time.sleep(1.0)
        subprocess.Popen([self.exe_path, "--debug"], cwd=os.path.dirname(self.exe_path))
        poll("yTranslator window", lambda: ui_driver.find_window(main_window, 5), 40)
        time.sleep(3.0)
        window = self.window()
        window.set_focus()
        item = poll("qa_dict.json in the sidebar", lambda: self.sidebar_item(), 20)
        item.click_input()
        time.sleep(2.0)

    def window(self):
        return ui_driver.find_window(main_window, 10)

    def sidebar_item(self):
        for item in self.window().descendants(control_type="TreeItem"):
            if "qa_dict" in (item.element_info.name or ""):
                return item
        return None

    def click_row(self, key, extend=False):
        window = self.window()
        point = row_point(window, row_order.index(key))
        window.set_focus()
        if extend:
            window.click_input(coords=point, pressed="shift")
        else:
            window.click_input(coords=point)
        time.sleep(0.8)

    def press(self, keys):
        self.window().type_keys(keys, with_spaces=True, set_foreground=True)
        time.sleep(1.0)

    def type_translation(self, text):
        window = self.window()
        window.set_focus()
        window.click_input(coords=translation_editor_point(window))
        time.sleep(0.3)
        self.press("^a" + text)

    def commit_translation(self, key, text):
        self.click_row(key)
        self.type_translation(text)
        self.press("+{ENTER}")

    def set_status(self, key, function_key):
        self.click_row(key)
        self.press(function_key)

    def original_image(self):
        window = self.window()
        window.set_focus()
        time.sleep(0.4)
        rect = window.rectangle()
        image = ImageGrab.grab(bbox=(rect.left, rect.top, rect.right, rect.bottom), all_screens=True)
        return image.crop(original_panel_box(window)).convert("RGB")

    def annotation_names(self):
        names = []
        for element in self.window().descendants(control_type="TreeItem"):
            if "annotations_view_t" in (element.element_info.automation_id or ""):
                names.append(element.element_info.name or "")
        return [name for name in names if name]

    def status_of(self, key):
        self.click_row(key)
        texts = [element.element_info.name or "" for element in self.window().descendants()]
        return texts

    def table_status_column(self):
        return [element.element_info.name for element in self.window().descendants(control_type="DataItem")]


def differs(first, second):
    return ImageChops.difference(first, second).getbbox() is not None


def pixel_count(first, second):
    difference = ImageChops.difference(first, second).convert("L")
    return sum(1 for value in difference.getdata() if value)


def select_response(app):
    app.click_row("info_one")
    return app.original_image()


def run_a(app, work_dir):
    observations = {}
    app.launch()
    baseline = select_response(app)
    app.commit_translation("quest", "zadanie")
    observations["A1"] = not differs(select_response(app), baseline)
    expect(observations["A1"], "A1 topic underlined while In Progress")

    app.set_status("quest", "{F10}")
    after_translated = select_response(app)
    observations["A2"] = differs(after_translated, baseline)
    expect(observations["A2"], "A2 topic not underlined after F10")

    app.set_status("quest", "{F9}")
    observations["A3"] = not differs(select_response(app), baseline)
    expect(observations["A3"], "A3 underline remains after F9")

    app.set_status("quest", "{F10}")
    app.set_status("quest", "{F8}")
    observations["A4"] = not differs(select_response(app), baseline)
    expect(observations["A4"], "A4 underline remains after Copy Original")

    app.set_status("quest", "{F10}")
    app.set_status("quest", "{DELETE}")
    observations["A5"] = not differs(select_response(app), baseline)
    expect(observations["A5"], "A5 underline remains after Set Untranslated")

    app.commit_translation("quest", "zadanie")
    app.set_status("quest", "{F10}")
    expect(differs(select_response(app), baseline), "A6 setup: topic not underlined")
    app.click_row("quest")
    app.type_translation("zadanie2")
    app.press("+{ENTER}")
    observations["A6"] = not differs(select_response(app), baseline)
    expect(observations["A6"], "A6 underline does not follow the edited row status")

    app.commit_translation("quest", "zadanie")
    app.commit_translation("ancestor", "przodek")
    app.commit_translation("tomb", "grob")
    app.click_row("quest")
    app.click_row("tomb", extend=True)
    app.press("{F10}")
    after_many = select_response(app)
    observations["A7"] = pixel_count(after_many, baseline) > pixel_count(after_translated, baseline)
    expect(observations["A7"], "A7 not all selected topics underlined at once")

    app.commit_translation("item_dagger", "srebrny sztylet")
    app.click_row("cell_one")
    observations["A8_before"] = app.annotation_names()
    app.set_status("item_dagger", "{F10}")
    app.click_row("cell_one")
    observations["A8_translated"] = app.annotation_names()
    expect(any("Silver Dagger" in name or "srebrny" in name for name in observations["A8_translated"]),
           f"A8 term missing from Annotations: {observations['A8_translated']}")
    expect(not any("Silver Dagger" in name or "srebrny" in name for name in observations["A8_before"]),
           f"A8 term present while In Progress: {observations['A8_before']}")
    app.set_status("item_dagger", "{F9}")
    app.click_row("cell_one")
    observations["A8_after_revert"] = app.annotation_names()
    expect(not any("Silver Dagger" in name or "srebrny" in name for name in observations["A8_after_revert"]),
           f"A8 term stays after In Progress: {observations['A8_after_revert']}")

    app.commit_translation("item_same", "Plain Ring")
    app.set_status("item_same", "{F10}")
    app.click_row("cell_two")
    observations["A9"] = app.annotation_names()
    expect(not any("Plain Ring" in name for name in observations["A9"]), f"A9 equal translation listed: {observations['A9']}")

    app.set_status("item_dagger", "{F10}")
    app.click_row("cell_one")
    observations["A10_before_save"] = app.annotation_names()
    saved_response = select_response(app)
    app.press("^s")
    time.sleep(1.5)
    app.stop()
    app.launch()
    observations["A10_response_same"] = not differs(select_response(app), saved_response)
    app.click_row("cell_one")
    observations["A10_after_restart"] = app.annotation_names()
    expect(observations["A10_response_same"], "A10 hyperlinks differ after restart")
    expect(observations["A10_after_restart"] == observations["A10_before_save"],
           f"A10 annotations differ after restart: {observations['A10_after_restart']} vs {observations['A10_before_save']}")
    app.stop()
    return observations


def run_f3(app, work_dir):
    write_fixture(work_dir)
    app.launch()
    app.commit_translation("quest", "zadanie")
    app.press("^s")
    time.sleep(1.5)
    app.stop()
    with open(os.path.join(work_dir, "translator", "workspace", "qa_dict.json"), encoding="utf-8") as handle:
        saved = json.load(handle)
    row = [entry for entry in saved["DIAL"] if entry["key"] == "quest"][0]
    expect(row["new"] == "zadanie", f"F3 saved translation {row}")
    app.launch()
    app.click_row("quest")
    time.sleep(0.5)
    expect(row["status"] != "untranslated", f"F3 saved status {row}")
    app.stop()
    return {"saved_row": row}


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--config", default="Release")
    parser.add_argument("--keep", action="store_true")
    arguments = parser.parse_args()
    sys.stdout.reconfigure(errors="replace")
    with workbench_t(arguments.config, arguments.keep) as bench:
        return run_cases(bench.work_dir)


def run_cases(work_dir):
    app = translator_app_t(work_dir)
    results = {}
    for name, function in (("A1-A10", run_a), ("F3", run_f3)):
        write_fixture(work_dir)
        try:
            results[name] = {"result": "pass", "detail": function(app, work_dir)}
        except qa_failure_t as failure:
            results[name] = {"result": "fail", "reason": str(failure)}
        except Exception as error:
            results[name] = {"result": "error", "reason": f"{type(error).__name__}: {error} {traceback.format_exc(limit=-3)}"}
        finally:
            app.stop()
        print(name, results[name]["result"], results[name].get("reason", ""), flush=True)
    with open(os.path.join(work_dir, "translator", "results.json"), "w", encoding="utf-8") as handle:
        json.dump(results, handle, indent=1, ensure_ascii=False, default=str)
    return 0 if all(entry["result"] == "pass" for entry in results.values()) else 1


if __name__ == "__main__":
    sys.exit(main())
