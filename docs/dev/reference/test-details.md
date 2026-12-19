# Test Runner Details

Rules live in `.kiro/steering/testing.md`. This file holds the details that do not need to be loaded on every task.

## App Integration Tests (`run_dump_state_tests.py`)

Python, no extra packages. It builds synthetic plugins in a temp folder, writes a test `yEditor.ini` (and a `Merged Patch.esp.locks` file where a case needs one), runs the real `x64\<Config>\yEditor.exe --dump-state`, and asserts specific values in the JSON (row labels, column values, found flags, the `context` block) and the exit codes. It prints PASS/FAIL per case, exits non-zero on any failure and removes its temp folder. Build yEditor first.

```powershell
python scripts\test-runners\run_dump_state_tests.py [--config Debug|Release] [--case NAME] [--keep] [--self-check]
```

`--self-check` also runs each case with its key expectations deliberately wrong; every case must fail then. Add a case with the `@case` decorator and route at least one expectation through `ctx.exp(...)` so the self-check can break it.

## Pipeline Integration Tests (`run_cli_pipeline_tests.ps1`)

```powershell
.\scripts\test-runners\run_cli_pipeline_tests.ps1
```

Output goes to `tests/` relative to the working directory:

```
tests/
├── en/         Morrowind_en.json, Tribunal_en.json, Bloodmoon_en.json, Morrowind_en_with_base.json
├── pl/         Morrowind_en_pl.json, Tribunal_en_pl.json, Bloodmoon_en_pl.json, Merged_en_pl.json
├── de/         Morrowind_en_de.json, ...
├── fr/         Morrowind_en_fr.json, ...
└── converted/  *.esp / *.omwaddon
```

## Live Provider Test (`[web_translator_live]`)
Hidden test that sends real requests through `web_translator_t` to each shipped provider. For every provider it translates 10 short Morrowind-style strings (some with `%PCName` and `@topic#` placeholders) and sends one 1-word request per model in the provider's `choices` list to catch retired model ids. Checks: reply is non-empty, differs from the source, keeps placeholders. Each provider logs `[live] <id>: strings_failed=N of 10, models_failed=M of K`. A provider without a key is logged as skipped; `google_free` needs no key. Cost is about 2 cents for all paid providers together.

API keys come only from environment variables, never from `yTranslator.ini`, and are never printed:

| Variable           | Provider |
|--------------------|----------|
| `YAMPT_KEY_DEEPL`  | deepl    |
| `YAMPT_KEY_GOOGLE` | google   |
| `YAMPT_KEY_OPENAI` | chatgpt  |
| `YAMPT_KEY_CLAUDE` | claude   |

Run: set the variables, then `x64\Debug\yampt.tests.exe "[web_translator_live]"`.

`deepl.json` uses `api-free.deepl.com`, which accepts only DeepL API Free keys (suffix `:fx`). Keys of the paid plans (Pro, Developer) must use `api.deepl.com`; such a key against the free endpoint is rejected with HTTP 403. Check the key suffix before running.
## Test Discovery

The Catch2 adapter's `FilenameFilter` in `yampt.runsettings` matches both `yampt.tests` and `yampt.gui.tests`. The `.runsettings` file uses `--reporter xml` for discovery, which handles test names of any length.

## Synthetic ESM Tests

Hand-crafted binary records test exactly the case they include. Real plugins do not cover every edge case, so each edge case found while testing many real plugins is encoded as a synthetic test. When one fails, check sub-record sizes, key formats (zero-padded INDX) and null terminators in the test data first.
