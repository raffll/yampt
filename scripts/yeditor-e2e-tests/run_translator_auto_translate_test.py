"""yTranslator end-to-end: Auto Translate with a local fake provider.
Part of the end-to-end suite (scripts/test-runners/run_e2e_tests.py). A throwaway HTTP server on 127.0.0.1 answers
every POST with a fixed translation and records the request bodies; the snapshot gets one provider file
(providers/local_fake.json, "Local Fake") that points at it and no other provider, so no network and no API key is
used. Synthetic dictionaries (translator_fixture.py) and a temporary yTranslator.ini; the user's ini is never touched.
Scenarios: translate_untranslated (the table gets the reply, the server saw one request with the original text),
reply_saved (the saved file holds the reply and its status), translated_entry_refused (an already translated entry is not sent, the tab log says why).
Usage: py scripts/yeditor-e2e-tests/run_translator_auto_translate_test.py [--config Release] [--only a,b] [--keep] [--list]
Needs x64/<config>/yTranslator.exe and an unlocked interactive desktop. Exit code 0 when every scenario passes.
"""
import json
import os
import shutil
import sys
import threading
from http.server import BaseHTTPRequestHandler, HTTPServer
script_dir = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, script_dir)
import translator_fixture as fixture  # noqa: E402
import translator_script  # noqa: E402
from scenario_runner import expect  # noqa: E402
from yeditor_actions import poll  # noqa: E402

provider_name = "Local Fake"
fake_reply = "Pozlacany sztylet"
dagger_key = "WEAP^dagger_id"
cap_key = "CLOT^cap_id"
refusal_line = "[info] only untranslated entries can be translated"
requests_seen = []


class fake_provider_handler_t(BaseHTTPRequestHandler):
    def do_POST(self):
        length = int(self.headers.get("Content-Length", "0"))
        requests_seen.append(self.rfile.read(length).decode("utf-8"))
        body = json.dumps({"translation": fake_reply}).encode("utf-8")
        self.send_response(200)
        self.send_header("Content-Type", "application/json")
        self.send_header("Content-Length", str(len(body)))
        self.end_headers()
        self.wfile.write(body)

    def log_message(self, format, *arguments):
        return


def provider_json(port):
    return {
        "name": provider_name,
        "kind": "simple",
        "endpoint": f"http://127.0.0.1:{port}/translate",
        "body_format": "json",
        "headers": {"Content-Type": "application/json"},
        "body": {"text": "{{text}}", "target": "{{target_lang}}"},
        "response_path": "translation",
        "quota_limit": 0,
    }


def install_provider(bench, port):
    providers_folder = os.path.join(bench.app_dir, "providers")
    shutil.rmtree(providers_folder, ignore_errors=True)
    os.makedirs(providers_folder)
    with open(os.path.join(providers_folder, "local_fake.json"), "w", encoding="utf-8") as handle:
        json.dump(provider_json(port), handle, indent=2)


def choose_fake_provider(session):
    session.tab("Auto Translate")
    session.combo_by_index(0).select(provider_name)
    poll("fake provider selected", lambda: session.combo_by_index(0).selected_text() == provider_name, 10)


def scenario_translate_untranslated(session):
    requests_seen.clear()
    session.open_dictionary(fixture.items_name)
    session.click_row(dagger_key)
    choose_fake_provider(session)
    session.click_button("Translate")
    row = poll("fake reply in the table", lambda: _row_with_reply(session), 20)
    expect(len(requests_seen) == 1, f"server saw {len(requests_seen)} requests: {requests_seen}")
    sent = json.loads(requests_seen[0])
    expect(sent["text"] == "Silver Dagger", f"request body {sent}")
    expect(row["Translation"] == fake_reply, f"translation cell '{row['Translation']}'")
    expect(row["Status"] != "Untranslated", f"status cell '{row['Status']}'")
    return f"one request with text 'Silver Dagger'; the row got '{fake_reply}' with status {row['Status']}"


def _row_with_reply(session):
    row = session.row_for(dagger_key)
    return row if row["Translation"] == fake_reply else None


def scenario_translated_entry_refused(session):
    requests_seen.clear()
    session.open_dictionary(fixture.items_name)
    session.click_row(cap_key)
    choose_fake_provider(session)
    session.click_button("Translate")
    poll("refusal in the tab log", lambda: refusal_line in session.suggestion_text(), 10)
    expect(not requests_seen, f"a translated entry was sent: {requests_seen}")
    expect(session.row_for(cap_key)["Translation"] == "Zwykla czapka", "the cap translation changed")
    return f"nothing sent; log shows '{refusal_line}'; translation unchanged"


def scenario_reply_saved(session):
    requests_seen.clear()
    session.open_dictionary(fixture.items_name)
    session.click_row(dagger_key)
    choose_fake_provider(session)
    session.click_button("Translate")
    poll("fake reply in the table", lambda: _row_with_reply(session), 20)
    session.save()
    saved = fixture.read_saved_entry(session.workspace, fixture.items_name, dagger_key)
    expect(saved["new"] == fake_reply, f"saved new '{saved['new']}'")
    expect(saved["status"] == "model", f"saved status '{saved['status']}'")
    return f"after Save the file holds new='{fake_reply}' and status=model"


scenarios = {
    "translate_untranslated": scenario_translate_untranslated,
    "reply_saved": scenario_reply_saved,
    "translated_entry_refused": scenario_translated_entry_refused,
}


def main():
    server = HTTPServer(("127.0.0.1", 0), fake_provider_handler_t)
    threading.Thread(target=server.serve_forever, daemon=True).start()
    translator_script.prepare_hooks.append(lambda session: install_provider(session.bench, server.server_port))
    try:
        return translator_script.main(__doc__, scenarios)
    finally:
        server.shutdown()


if __name__ == "__main__":
    sys.exit(main())
