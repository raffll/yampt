"""Targets of the live translation test suite, read from the sources the app uses (library).
Providers come from providers/*.json (the file stem is the id; a config with no password setting needs no key; the
models are the choices of the "model" setting). Local models are the folders under x64/<Config>/models that hold
sentencepiece.bpe.model and a model folder, the same scan the app does. The key variable of a provider is
YAMPT_KEY_<ID uppercased>. The same rules are in yampt.tests/source/live_targets.cpp. Also holds the .env reader,
the child environment and the masking used by run_translation_provider_tests.py. Keys are never printed.
"""
import json
import os
import subprocess

repo_root = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
key_prefix = "YAMPT_KEY_"
key_setting = "api_key"
model_setting = "model"
mask_text = "***"
env_file_variable = "YAMPT_ENV_FILE"


class target_t:
    def __init__(self, kind, identifier, key_variable=None, models=()):
        self.kind = kind
        self.identifier = identifier
        self.key_variable = key_variable
        self.models = list(models)


def key_variable_for(identifier, settings):
    if not any(setting.get("type") == "password" for setting in settings):
        return None
    return key_prefix + identifier.upper()


def model_choices(settings):
    for setting in settings:
        if setting.get("type") == "choice" and setting.get("key") == model_setting:
            return list(setting.get("choices", []))
    return []


def provider_from_json(identifier, content):
    config = json.loads(content)
    if not config.get("name"):
        return None
    settings = config.get("settings", [])
    return target_t("provider", identifier, key_variable_for(identifier, settings), model_choices(settings))


def provider_targets(providers_folder):
    targets = []
    if not os.path.isdir(providers_folder):
        return targets
    for name in sorted(os.listdir(providers_folder)):
        if not name.endswith(".json"):
            continue
        with open(os.path.join(providers_folder, name), encoding="utf-8") as handle:
            target = provider_from_json(name[:-len(".json")], handle.read())
        if target is not None:
            targets.append(target)
    return targets


def model_targets(models_folder):
    if not os.path.isdir(models_folder):
        return []
    names = [name for name in sorted(os.listdir(models_folder))
             if os.path.isfile(os.path.join(models_folder, name, "sentencepiece.bpe.model"))
             and os.path.isdir(os.path.join(models_folder, name, "model"))]
    return [target_t("model", name) for name in names]


def all_targets(config):
    return (provider_targets(os.path.join(repo_root, "providers"))
            + model_targets(os.path.join(repo_root, "x64", config, "models")))


def find_target(targets, kind, identifier):
    for target in targets:
        if target.kind == kind and target.identifier == identifier:
            return target
    return None


def target_ids(targets, kind):
    return [target.identifier for target in targets if target.kind == kind]


def target_line(target, env_values):
    """One line of --list: the key variable name and whether it is present, never a value."""
    if target.kind == "model":
        return f"model {target.identifier}  installed"
    if not target.key_variable:
        return f"provider {target.identifier}  key=not needed"
    state = "present" if key_present(target.key_variable, env_values) else "missing"
    models = f"  models={len(target.models)}" if target.models else ""
    return f"provider {target.identifier}  key={target.key_variable}  {state}{models}"


def target_lines(config):
    env_values = load_env(env_file_path())
    return [target_line(target, env_values) for target in all_targets(config)]


def main_checkout_root():
    """The checkout that holds the gitignored .env: the parent of the common git folder."""
    done = subprocess.run(["git", "-C", repo_root, "rev-parse", "--path-format=absolute", "--git-common-dir"],
                          capture_output=True, text=True)
    common_folder = done.stdout.strip()
    if done.returncode != 0 or not common_folder:
        return repo_root
    return os.path.dirname(common_folder)


def env_file_path():
    """YAMPT_ENV_FILE names another file (used to run with no keys); the default is .env of the main checkout."""
    return os.environ.get(env_file_variable) or os.path.join(main_checkout_root(), ".env")


def parse_env_text(text):
    """NAME=value lines; blank lines and # comments are skipped; surrounding quotes are removed."""
    values = {}
    for line in text.splitlines():
        line = line.strip()
        if not line or line.startswith("#") or "=" not in line:
            continue
        name, value = line.split("=", 1)
        value = value.strip()
        if len(value) >= 2 and value[0] == value[-1] and value[0] in "\"'":
            value = value[1:-1]
        values[name.strip()] = value
    return values


def load_env(path):
    if not os.path.isfile(path):
        return {}
    with open(path, encoding="utf-8-sig") as handle:
        return parse_env_text(handle.read())


def child_environment(base_environment, env_values, variable):
    """The current environment without any YAMPT_KEY_*, plus only the selected variable when .env has a value."""
    environment = {name: value for name, value in base_environment.items() if not name.upper().startswith(key_prefix)}
    if variable and env_values.get(variable):
        environment[variable] = env_values[variable]
    return environment


def key_present(variable, env_values):
    return bool(variable) and bool(env_values.get(variable))


def secret_values(env_values):
    """Every non-empty value of .env, also in its URL-quoted form, longest first."""
    from urllib.parse import quote
    secrets = set()
    for value in env_values.values():
        if value:
            secrets.add(value)
            secrets.add(quote(value, safe=""))
    return sorted(secrets, key=len, reverse=True)


def mask(text, secrets):
    for secret in secrets:
        text = text.replace(secret, mask_text)
    return text
