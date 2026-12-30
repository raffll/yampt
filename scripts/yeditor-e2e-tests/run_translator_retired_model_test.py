"""End-to-end test: a retired saved model stays listed, selected and warned about after Refresh in yTranslator.
Runs the real Release yTranslator window from a snapshot copy in a temporary folder. The snapshot gets one synthetic
provider (a local test provider whose models endpoint is a throwaway HTTP server on 127.0.0.1) and a temporary
yTranslator.ini whose saved model for that provider is not offered by the provider. Nothing touches the user's
yTranslator.ini and no real API key or network is used (the key is the literal text "test-key").
Checks: after startup the model list shows the saved model first and selected and the warning is in the Auto Translate
message box; after Refresh the list is the fetched models with the saved model first and selected and the box holds the
warning again; after picking another model no further warning is added and the temporary ini holds the picked model.
Usage:
  py scripts/yeditor-e2e-tests/run_translator_retired_model_test.py [--config Release] [--keep]
Needs x64/<config>/yTranslator.exe built. Only one UI driven app may run at a time. Exit code 0 when every check passes.
"""
import argparse
import json
import os
import shutil
import subprocess
import sys
import tempfile
import threading
import time
from http.server import BaseHTTPRequestHandler, HTTPServer
script_dir = os.path.dirname(os.path.abspath(__file__))
repo_root = os.path.dirname(os.path.dirname(script_dir))
sys.path.insert(0, script_dir)
import snapshot_build_output  # noqa: E402
import ui_driver  # noqa: E402
from pywinauto import keyboard  # noqa: E402
from yeditor_actions import poll  # noqa: E402
main_window = r"^yTranslator"
provider_identifier = "local_test"
provider_display_name = "Local Test"
retired_model = "retired_model"
fetched_models = ["fetched_alpha", "fetched_beta"]
static_models = ["static_one", "static_two"]
warning_marker = "is no longer offered"
class check_failure_t(Exception):
    pass
def expect(condition, message):
    if not condition:
        raise check_failure_t(message)
class models_handler_t(BaseHTTPRequestHandler):
    def do_GET(self):
        body = json.dumps({"data": [{"id": name} for name in fetched_models]}).encode("utf-8")
        self.send_response(200)
        self.send_header("Content-Type", "application/json")
        self.send_header("Content-Length", str(len(body)))
        self.end_headers()
        self.wfile.write(body)
    def log_message(self, format, *arguments):
        return
def provider_json(port):
    return {
        "name": provider_display_name,
        "kind": "chat_completion",
        "endpoint": f"http://127.0.0.1:{port}/v1/chat/completions",
        "models_endpoint": f"http://127.0.0.1:{port}/v1/models",
        "models_path": "data",
        "models_id_key": "id",
        "body_format": "json",
        "headers": {"Content-Type": "application/json", "Authorization": "Bearer {{api_key}}"},
        "body": {"model": "{{model}}", "max_tokens": "16"},
        "response_path": "choices[0].message.content",
        "quota_limit": 0,
        "settings": [
            {"key": "api_key", "label": "API Key", "type": "password"},
            {"key": "model", "label": "Model", "type": "choice", "choices": static_models,
             "default": static_models[0]},
        ],
    }
def prepare_app_folder(app_folder, port):
    providers_folder = os.path.join(app_folder, "providers")
    shutil.rmtree(providers_folder, ignore_errors=True)
    os.makedirs(providers_folder)
    with open(os.path.join(providers_folder, f"{provider_identifier}.json"), "w", encoding="utf-8") as handle:
        json.dump(provider_json(port), handle, indent=2)
    ini_text = ("[Language]\nNativeLanguage=PL\nForeignLanguage=EN\nNativeTag=PL\nForeignTag=EN\nEncodingIndex=0\n\n"
                f"[WebTranslators]\n{provider_identifier}\\api_key=test-key\n"
                f"{provider_identifier}\\model={retired_model}\n")
    with open(os.path.join(app_folder, "yTranslator.ini"), "w", encoding="utf-8") as handle:
        handle.write(ini_text)
def stop_app(app_folder):
    folder = app_folder.replace("'", "''")
    script = (f"Get-Process yTranslator -ErrorAction SilentlyContinue | "
              f"Where-Object {{ $_.Path -like '{folder}\\*' }} | Stop-Process -Force")
    subprocess.run(["powershell", "-NoProfile", "-Command", script], capture_output=True)
def launch_app(app_folder):
    subprocess.Popen([os.path.join(app_folder, "yTranslator.exe")], cwd=app_folder)
    poll("yTranslator window", lambda: ui_driver.find_window(main_window, 5), 40)
    time.sleep(3.0)
def window():
    return ui_driver.find_window(main_window, 10)
def visible_combos():
    return [combo for combo in window().descendants(control_type="ComboBox") if combo.is_visible()]
def model_combo():
    combos = visible_combos()
    expect(len(combos) == 2, f"expected the provider and model combos, found {len(combos)}")
    return combos[1]
def combo_items(combo):
    combo.expand()
    time.sleep(0.5)
    items = [item.window_text() for item in window().descendants(control_type="ListItem")
             if item.element_info.class_name == "" and item.is_visible()]
    keyboard.send_keys("{ESC}")
    time.sleep(0.5)
    return items
def warning_count():
    return sum((element.window_text() or "").count(warning_marker)
               for element in window().descendants(control_type="Edit")
               if element.element_info.class_name == "QPlainTextEdit" and element.is_visible())
def saved_model_in_ini(ini_path):
    prefix = provider_identifier + "\\model="
    with open(ini_path, encoding="utf-8") as handle:
        for line in handle:
            if line.startswith(prefix):
                return line.strip().split("=", 1)[1]
    return None
def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--config", default="Release")
    parser.add_argument("--keep", action="store_true")
    arguments = parser.parse_args()
    sys.stdout.reconfigure(errors="replace")
    work = tempfile.mkdtemp(prefix="yampt_retired_model_")
    app_folder = os.path.join(work, "app")
    snapshot_build_output.snapshot(os.path.join(repo_root, "x64", arguments.config), app_folder)
    server = HTTPServer(("127.0.0.1", 0), models_handler_t)
    threading.Thread(target=server.serve_forever, daemon=True).start()
    prepare_app_folder(app_folder, server.server_port)
    try:
        launch_app(app_folder)
        return run_checks(app_folder)
    except check_failure_t as failure:
        print(f"fail {failure}")
        return 1
    finally:
        stop_app(app_folder)
        server.shutdown()
        if not arguments.keep:
            shutil.rmtree(work, ignore_errors=True)
def open_auto_translate_with_provider():
    app_window = window()
    app_window.set_focus()
    time.sleep(0.5)
    tab = [item for item in app_window.descendants(control_type="TabItem") if item.window_text() == "Auto Translate"][0]
    tab.click_input()
    time.sleep(1.0)
    visible_combos()[0].select(provider_display_name)
    time.sleep(1.0)
    keyboard.send_keys("{ESC}")
    time.sleep(0.5)
def expect_retired_model_listed_first(stage, other_models):
    combo = model_combo()
    listed = combo_items(combo)
    expect(listed == [retired_model] + other_models, f"{stage}: model list {listed}")
    expect(combo.selected_text() == retired_model, f"{stage}: selected {combo.selected_text()}")
    expect(warning_count() > 0, f"{stage}: warning is not in the message box")
def run_checks(app_folder):
    ini_path = os.path.join(app_folder, "yTranslator.ini")
    open_auto_translate_with_provider()
    expect_retired_model_listed_first("startup", static_models)
    warnings_at_startup = warning_count()
    print("pass startup: saved model first, selected, warning in the message box")
    refresh = [button for button in window().descendants(control_type="Button") if button.window_text() == "Refresh"][0]
    refresh.click_input()
    poll("fetched models in the list", lambda: combo_items(model_combo()) == [retired_model] + fetched_models, 15)
    expect_retired_model_listed_first("after Refresh", fetched_models)
    expect(warning_count() > warnings_at_startup, "after Refresh: the warning was not added to the message box again")
    warnings_after_refresh = warning_count()
    expect(saved_model_in_ini(ini_path) == retired_model, f"ini model after Refresh: {saved_model_in_ini(ini_path)}")
    print("pass refresh: fetched models listed, saved model first, selected, warning added again, ini unchanged")
    model_combo().select(fetched_models[1])
    time.sleep(1.0)
    expect(warning_count() == warnings_after_refresh, "after the pick: a warning was added")
    expect(model_combo().selected_text() == fetched_models[1], f"selected {model_combo().selected_text()}")
    expect(saved_model_in_ini(ini_path) == fetched_models[1], f"ini model after pick: {saved_model_in_ini(ini_path)}")
    print("pass pick another model: no new warning, ini holds the picked model")
    return 0
if __name__ == "__main__":
    sys.exit(main())
