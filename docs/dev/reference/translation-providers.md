# Web Translator Architecture

## Provider Config Files

Translation providers are defined as JSON files in `providers/` next to the executable. Each file describes one provider. The application discovers them on startup — no code changes needed to add a provider.

Config schema:
- `name` — display name in the UI
- `kind` — `"simple"` (direct translation API) or `"chat_completion"` (LLM with a system prompt + messages; the prompt is NOT in the config — see System Prompt below)
- `message_style` — only for `chat_completion` kind: `"openai"` (default, system role in messages array) or `"anthropic"` (top-level system field, user-only messages)
- `endpoint` — API URL
- `body_format` — `"json"`, `"form"` (URL-encoded), or `"query"` (URL query parameters, uses GET)
- `headers` — key/value map, supports template variables
- `body` — key/value map of request body fields, supports template variables
- `response_path` — dot-separated JSON path with array indexing (e.g. `translations[0].text`, `content[0].text`)
- `quota_limit` — optional character limit (0 = unlimited)
- `settings` — array of provider-specific settings (see below)
- `languages` — optional object keyed by the lowercase yampt language code (`en`, `pt-br`, `es-la`); each value has a `source` and a `target` code that fill `{{source_lang_code}}` and `{{target_lang_code}}`. Parsed by `web_translator_config`; looked up with `target_language_code` and `source_language_code`. A missing key or an entry without the needed code is an error naming the language, not a guess

### Settings Array

Each provider can define user-configurable settings via the `settings` array. Each entry:
- `key` — internal identifier, used as INI key and template variable name `{{key}}`
- `label` — display name shown in the settings UI
- `type` — `"text"`, `"password"`, or `"choice"`
- `choices` — array of strings (only for `type: "choice"`)
- `default` — default value if user hasn't configured one
- `required` — boolean, whether the provider needs this to function (default: true)

## Template Variables

Available in `headers`, `body`, and the system prompt:

| Variable | Expands to |
|----------|-----------|
| `{{api_key}}` | User's API key from settings |
| `{{text}}` | Source text to translate |
| `{{target_lang}}` | Target language code (as-is from settings) |
| `{{source_lang}}` | Source language from settings (foreign_language) |
| `{{target_lang_code}}` | Target language as this provider spells it, from the `languages` object of the provider JSON (DeepL: `ES`, `ES-419`, `PT-PT`, `PT-BR`, `EN-US`). A language the provider does not list fails the request with an error that names the language instead of being sent |
| `{{source_lang_code}}` | Source language as this provider spells it, from the `languages` object (DeepL: `EN`, `PT`, `ES`); a language without a source code fails the request with an error that names the language |
| `{{deepl_api_host}}` | DeepL API host chosen from the API key by `deepl_host_utils::api_host`: keys ending in `:fx` after trimming surrounding whitespace (DeepL API Free) give `api-free.deepl.com`, every other key (paid plans, including Developer) gives `api.deepl.com`. The request is never retried against the other host |
| `{{<setting_key>}}` | Value of any provider setting by its `key` (e.g. `{{model}}`) |
| `{{examples}}` | System prompt only: marked example lines (`original -> translation`) |
| `{{hyperlinks}}` | System prompt only: per-entry glossary/topic terms from `m_glossary_fn` |

## Source Language

The source language is read from `settings.foreign_language()` and set on each `web_translator_t` instance via `set_source_language()`. It is NOT hardcoded in provider configs — configs use `{{source_lang}}` placeholders.

## System Prompt

The `chat_completion` system prompt is NOT stored in provider JSON configs. There is a single shared, user-editable prompt for all chat providers:

- The canonical default lives in code: `web_translator_config::default_system_prompt()`.
- The user override is stored globally under `[Translation]/SystemPrompt` (`settings.translation_prompt()` / `set_translation_prompt()`), not per provider.
- It is edited in Settings → Auto Translation → **Prompt** tab (a single multi-line box with a "Reset to Default" button).
- At runtime, `translation_suggestion_view_t::apply_provider_settings` calls `web_translator_t::set_system_prompt(shared_prompt)` on every `chat_completion` provider. An empty override falls back to `default_system_prompt()`.
- The prompt supports the same language template variables as headers/body. It is a template with two extra placeholders resolved in `send_chat_request` by in-place substitution (NOT appended): `{{examples}}` is replaced with the marked example lines (`original -> translation`, no header), and `{{hyperlinks}}` with the per-entry glossary/topic terms from `m_glossary_fn(text)`. If a placeholder is absent from the prompt, that content is omitted. The default prompt writes its own "Examples:" and "Hyperlinks:" section headers around these placeholders.
- The Preview tab (Settings → Auto Translation → **Preview**, read-only) shows the resolved prompt: languages and `{{examples}}` filled in; `{{hyperlinks}}` shown as a note since it depends on the entry being translated.

## Settings Storage

Provider settings are stored per provider identifier and setting key under `[WebTranslators]` in the INI file:
- `settings.web_provider_setting("claude", "api_key")` reads `[WebTranslators]/claude/api_key`
- `settings.set_web_provider_setting("claude", "model", "claude-haiku-5-5")` writes `[WebTranslators]/claude/model`

The identifier is the JSON filename stem (e.g. `deepl.json` → identifier `deepl`).

## Translation Settings Page

The Translation page in Settings shows a table auto-populated from discovered provider configs:
- Column 0: Provider name (read-only)
- Column 1: API key (password field)
- Column 2: Status (Configured / Not configured)

## Provider Combo Box

The Auto Translate tab's combo box shows:
- Index 0: CTranslate2 (always present, local model)
- Index 1+: Web providers discovered from `providers/` directory

## Status Name

The status assigned after auto-translation is `model` internally, displayed as **"Generated"** in the UI.

## Tab Name

The translation tab is labeled **"Auto Translate"**.

## Files

| File | Purpose |
|------|---------|
| `translator/web_translator_config.hpp/.cpp` | Config struct + JSON loader |
| `translator/web_translator.hpp/.cpp` | Generic HTTP translator (QObject with signals) |
| `translator/ctranslate2_translator.hpp/.cpp` | Local CTranslate2 model wrapper (unchanged) |
| `translator/translator.hpp` | Pure virtual interface (unchanged) |
| `providers/*.json` | Provider config files (deployed next to exe) |

## Rules

- Never hardcode source or target language in provider JSON configs — always use template variables.
- Never add a new translator class for a web API — create a JSON config file instead.
- The `web_translator_t` class handles both simple (DeepL, Google) and chat_completion (Claude) providers via the `kind` field.
- Provider configs are NOT in `yampt.translator/` project folder — they live in solution root `providers/` and are copied to the output directory by MSBuild.
- The `CopyProviders` MSBuild target copies `providers/*.json` to `$(OutDir)providers/` on build.
