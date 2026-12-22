"""yTranslator end-to-end, live: Auto Translate one entry with one real web provider or one local model.
NOT part of the suite (scripts/test-runners/run_e2e_tests.py): it needs a real key and the network (providers) or an
installed model folder (local models). It runs only when the user asks, one target per run. Targets are the same as in
scripts/test-runners/run_translation_provider_tests.py (providers/*.json and x64/<config>/models); a new provider
config or model folder is a new target with no change here.
Per target: the synthetic workspace and a temporary yTranslator.ini (translator_fixture.py, the user's ini is never
touched), Settings > Auto Translation > Web Providers: type the key of the provider (providers with a key), choose the
provider in the Auto Translate tab, translate the entry "Silver Dagger" (one translation per model for providers that
list models), check the translation cell and the status cell, save, and check the saved entry (new differs from old,
status model). The key comes from the main checkout's .env; only the selected variable is read, nothing is printed.
Usage:
  py scripts/yeditor-e2e-tests/run_translator_live_provider_test.py --list [--config Release]
  py scripts/yeditor-e2e-tests/run_translator_live_provider_test.py --provider <id> [--config Release] [--keep]
  py scripts/yeditor-e2e-tests/run_translator_live_provider_test.py --model <folder> [--config Release] [--keep]
Exit code 0 when the target passed, 1 when it failed, 2 on a usage error, 3 when it is skipped (key missing or model not
installed; no window is opened). Needs x64/<config>/yTranslator.exe and an unlocked interactive desktop.
"""
import argparse
import functools
import os
import sys
import time

script_dir = os.path.dirname(os.path.abspath(__file__))
repo_root = os.path.dirname(os.path.dirname(script_dir))
sys.path.insert(0, script_dir)
sys.path.insert(0, os.path.join(repo_root, "scripts", "test-runners"))
import translation_targets  # noqa: E402

exit_passed, exit_failed, exit_usage, exit_skipped = 0, 1, 2, 3
dagger_key = "WEAP^dagger_id"
source_text = "Silver Dagger"
local_provider_item = "CTranslate2"
reply_timeout_seconds = 60
settings_title = r"^Settings"


def skip_reason(target):
    if target.kind == "model":
        return None
    if not target.key_variable:
        return None
    env_values = translation_targets.load_env(translation_targets.env_file_path())
    if translation_targets.key_present(target.key_variable, env_values):
        return None
    return f"{target.key_variable} not set"


def display_name(target):
    import json
    with open(os.path.join(repo_root, "providers", f"{target.identifier}.json"), encoding="utf-8") as handle:
        return json.load(handle)["name"]


def open_settings_dialog(session):
    import ui_driver
    from yeditor_actions import poll
    session.window().set_focus()
    ui_driver.click_menu_item("Tools", scope=session.window())
    ui_driver.click_menu_item("Preferences...")
    return poll("Settings dialog", lambda: ui_driver.find_window(settings_title, 3), 20)


def click_named(dialog, control_type, name):
    from yeditor_actions import poll, step_error_t
    def find():
        found = [item for item in dialog.descendants(control_type=control_type)
                 if item.element_info.name == name and item.is_visible()]
        return found[0] if found else None
    item = poll(f"{control_type} {name}", find, 10)
    if item is None:
        raise step_error_t(f"{control_type} {name} not found")
    item.click_input()
    time.sleep(1.0)


def key_field_below(dialog, label):
    from yeditor_actions import step_error_t
    top = label.element_info.rectangle.top
    edits = [edit for edit in dialog.descendants(control_type="Edit")
             if edit.is_visible() and edit.element_info.rectangle.top > top]
    if not edits:
        raise step_error_t("no key field below the provider card title")
    return min(edits, key=lambda edit: edit.element_info.rectangle.top)


def enter_key_in_settings(session, provider_name, key):
    from yeditor_actions import step_error_t
    dialog = open_settings_dialog(session)
    click_named(dialog, "ListItem", "Auto Translation")
    click_named(dialog, "TabItem", "Web Providers")
    labels = [text for text in dialog.descendants(control_type="Text")
              if text.element_info.name == provider_name and text.is_visible()]
    if not labels:
        raise step_error_t(f"provider card {provider_name} not found in Settings")
    field = key_field_below(dialog, labels[0])
    field.click_input()
    field.type_keys(key, with_spaces=True, set_foreground=True)
    click_named(dialog, "Button", "OK")


def choose_provider(session, item_text):
    from yeditor_actions import poll
    session.tab("Auto Translate")
    session.combo_by_index(0).select(item_text)
    poll("provider selected", lambda: session.combo_by_index(0).selected_text() == item_text, 10)


def translate_and_check(session, label):
    from scenario_runner import expect
    from yeditor_actions import poll
    session.click_row(dagger_key)
    session.click_button("Translate")
    row = poll(f"translation for {label}", lambda: translated_row(session), reply_timeout_seconds)
    expect(row["Translation"] != source_text, f"{label}: translation cell equals the source")
    expect(row["Status"] != "Untranslated", f"{label}: status cell '{row['Status']}'")
    return row["Translation"]


def translated_row(session):
    row = session.row_for(dagger_key)
    return row if row["Translation"] else None


def check_saved_entry(session):
    import translator_fixture as fixture
    from scenario_runner import expect
    session.save()
    saved = fixture.read_saved_entry(session.workspace, fixture.items_name, dagger_key)
    expect(bool(saved["new"]) and saved["new"] != saved["old"], f"saved entry {saved['old']!r} -> {saved['new']!r}")
    expect(saved["status"] == "model", f"saved status '{saved['status']}'")
    return saved["new"]


def scenario_provider(target, key, model, session):
    import translator_fixture as fixture
    name = display_name(target)
    if target.key_variable:
        enter_key_in_settings(session, name, key)
    session.open_dictionary(fixture.items_name)
    session.click_row(dagger_key)
    choose_provider(session, name)
    if model is not None:
        session.combo_by_index(1).select(model)
    translate_and_check(session, f"{target.identifier} {model or ''}".strip())
    check_saved_entry(session)
    return f"{target.identifier} {model or ''}: translation checked".replace("  ", " ")


def scenario_model(target, session):
    import translator_fixture as fixture
    session.open_dictionary(fixture.items_name)
    session.click_row(dagger_key)
    choose_provider(session, local_provider_item)
    translate_and_check(session, f"model {target.identifier}")
    check_saved_entry(session)
    return f"model {target.identifier}: translation checked"


def scenarios_for(target):
    """One scenario per model of a provider (a translated entry is not translated again), one for a local model."""
    if target.kind == "model":
        return {f"model_{target.identifier}": functools.partial(scenario_model, target)}
    key = translation_targets.load_env(translation_targets.env_file_path()).get(target.key_variable or "", "")
    models = target.models or [None]
    return {f"provider_{target.identifier}" + (f"_{model}" if model else ""):
            functools.partial(scenario_provider, target, key, model) for model in models}

def parse_arguments():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--config", default="Release")
    parser.add_argument("--keep", action="store_true")
    group = parser.add_mutually_exclusive_group(required=True)
    group.add_argument("--list", action="store_true")
    group.add_argument("--provider")
    group.add_argument("--model")
    return parser.parse_args()


def select_target(arguments):
    targets = translation_targets.all_targets(arguments.config)
    kind, identifier = ("provider", arguments.provider) if arguments.provider else ("model", arguments.model)
    target = translation_targets.find_target(targets, kind, identifier)
    if target is None and kind == "model" and not translation_targets.target_ids(targets, "model"):
        print(f"skip model_{identifier}: no local model installed in x64\\{arguments.config}\\models")
        return None, exit_skipped
    if target is None:
        valid = ", ".join(translation_targets.target_ids(targets, kind)) or "none"
        print(f"[error] unknown {kind} '{identifier}'; valid {kind} ids: {valid}")
        return None, exit_usage
    reason = skip_reason(target)
    if reason:
        print(f"skip {kind}_{identifier}: {reason}")
        return None, exit_skipped
    return target, exit_passed


def run_scenarios(target, arguments):
    import translator_script
    sys.argv = [sys.argv[0], "--config", arguments.config] + (["--keep"] if arguments.keep else [])
    return translator_script.main(__doc__, scenarios_for(target))

def main():
    arguments = parse_arguments()
    sys.stdout.reconfigure(errors="replace")
    if arguments.list:
        print("\n".join(translation_targets.target_lines(arguments.config)))
        return exit_passed
    target, status = select_target(arguments)
    if target is None:
        return status
    return run_scenarios(target, arguments)


if __name__ == "__main__":
    sys.exit(main())
