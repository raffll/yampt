# Test Runner Details

Rules live in `.kiro/steering/testing.md`. This file holds the details that do not need to be loaded on every task.

## App Integration Tests (`run_dump_state_tests.py`)

Python, no extra packages. It builds synthetic plugins in a temp folder, writes a test `yEditor.ini` (and a `Merged Patch.esp.locks` file where a case needs one), runs the real `x64\<Config>\yEditor.exe --dump-state`, and asserts specific values in the JSON (row labels, column values, found flags, the `context` block) and the exit codes. It prints PASS/FAIL per case, exits non-zero on any failure and removes its temp folder. Build yEditor first.

```powershell
python scripts\test-runners\run_dump_state_tests.py [--config Debug|Release] [--case NAME] [--keep] [--self-check]
```

`--self-check` also runs each case with its key expectations deliberately wrong; every case must fail then. Add a case with the `@case` decorator and route at least one expectation through `ctx.exp(...)` so the self-check can break it.

## yTranslator App Integration Tests (`[app]` cases in `yampt.tests`)

Catch2 test cases in `yampt.tests/source/tests.translator_dump_app.cpp`, tagged `[app]` as their layer tag. Each case builds synthetic dictionaries and a test `yTranslator.ini` (native language set, so no first-run dialog is attempted) in a per-case folder under `test_temp::dir()`, writes a steps file, starts the real `yTranslator.exe --dump-state out.json --steps steps.json --settings <ini>` from the folder of the test executable (`yampt.tests/source/app_process.hpp`, reusable for other apps) and checks the exit code and specific values of `out.json` with nlohmann::json. A missing `yTranslator.exe` fails the case with a message; there is no skip and no fallback. Build the whole solution before running them.

```powershell
x64\<Config>\yampt.tests.exe "[app]"
```

`translator_dump::scenario_t` (`translator_dump_scenario.hpp`) is the fixture: `write_dictionary` writes a dictionary (`{"CELL": [{"key","old","new","status"}], ...}`), `run(steps)` runs the app and returns the exit code, the process output and the parsed JSON. Every run asserts that the ini and every dictionary are byte-identical afterwards. Add a case by building a scenario, calling `run` with the steps and checking values of the `dump` snapshots (`snapshot_of(output, name)`).

Steps file: `{"steps": [ {"step": "open", "path": "..."}, ... ]}`. Steps: `open` (`path`), `select` (`row` as `TYPE:KEY`), `type` (`text`), `commit`, `copy_original`, `set_status` (`status` `in_progress` or `translated`), `set_untranslated`, `type_filter` and `status_filter` (`label` of a filter row), `search` (optional `text`, `case_sensitive`, `regex`, `all_dicts`, `columns`), `dump` (optional `name`). The run stops at the first failed step, which is recorded with `"ok": false` and an `error`.

`out.json` holds `context` (settings file, steps file, `window.visible` which is always false, the replaced steps) and `steps` (one object per step run, a `dump` step also has `name` and `snapshot`). A snapshot has the blocks `sidebar`, `table`, `filter_tree`, `status_filter`, `editor` (texts, `read_only`, `loaded_text` and `highlights` per pane with `annotations` carrying a `kind`, `grammar`, `adapted_diff` and `overflow` spans as character `start`, `end` and `text`), `annotations`, `validation`, `history`, `auto_translate` (providers, the active one, `message_box` with the text of the message box, `text_outside_box` with the visible labels of the tab), `book_preview`, `status_bar` and `log`. Exit codes: 0 all steps ran and the file was written, 1 settings file missing, a step failed or the file could not be written, 2 options or steps file invalid.

The dump never writes the given settings file: it works on a copy in a temporary folder. It never saves a dictionary, does not scan the workspace folder and sends no translation request. The sidebar lists only the files the steps open.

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

## Live Translation Test Suite (`[live_provider]`, `[live_model]`)
Hidden tests that send real requests to every web provider and run every installed local model, one target at a time. They run only when the user asks, never in the pre-commit or pre-push set. No target list is written in the tests: targets come from the sources the app uses, so a new provider config or a new model folder is a new target with no change to the test code.
| Case                                                  | Tags                          | Targets                                                                   |
|-------------------------------------------------------|-------------------------------|---------------------------------------------------------------------------|
| `web_translator_t::translate, live provider`          | `[i][.real][live_provider]`   | One `DYNAMIC_SECTION` per `providers\*.json`, named by the provider id    |
| `translation_engine_t::translate, live local model`   | `[i][.real][live_model]`      | One `DYNAMIC_SECTION` per model folder in `x64\<Config>\models`           |
- Provider sections translate the fixed text `Hello` from English to German and check `success`, an empty `error`, a non-empty text that differs from the source. A provider that lists models in its `model` choice setting (chatgpt, claude) gets one call per listed model, each in its own `model <name>` section. A provider with a key also gets an `invalid key` section: key `yampt-invalid-key`, and the check is a failed request, a non-empty error text and no translation (the app has no dedicated authentication-failed message).
- Model sections write `languages.txt` (`eng_Latn`, `deu_Latn`) into the model folder, then check `load` (the engine loads, source `eng_Latn`, target `deu_Latn`) and `translate test strings` (three Morrowind names succeed with a non-empty text, the empty string succeeds with an empty text, `Hello` gives a different non-empty text). These sections carry the assertions of the two retired `[.real]` cases of `tests.translation_engine.cpp`.
- A model target is a folder that holds `sentencepiece.bpe.model` and a `model` folder, the scan the app does. The app has no model catalog or download list, so a model that is not installed cannot be listed: with no model folder the case reports one SKIPPED line.
- Target enumeration, the key rule and the coverage checks live in `yampt.tests/source/live_targets.hpp` and `.cpp`.
Key variables: `YAMPT_KEY_<ID uppercased>` for a provider whose config has a `password` setting; a config without one needs no key. Keys come only from environment variables, never from `yTranslator.ini`, and are never printed.
| Variable             | Provider    |
|----------------------|-------------|
| `YAMPT_KEY_CHATGPT`  | chatgpt     |
| `YAMPT_KEY_CLAUDE`   | claude      |
| `YAMPT_KEY_DEEPL`    | deepl       |
| `YAMPT_KEY_GOOGLE`   | google      |
| (none)               | google_free |
`deepl.json` chooses the host from the key: a key ending in `:fx` (DeepL API Free) goes to `api-free.deepl.com`, any other key goes to `api.deepl.com`.
SKIPPED, never passed: a keyed provider without its variable and a missing model report `SKIPPED` (Catch2 `SKIP`, exit code 4, summary `1 skipped`) before any request is sent. `google_free` needs no key, so selecting it always sends a request. A SKIP ends the whole test case, so an unfiltered run, or one that selects several sections, stops at the first skipped target and never reaches the later ones (checked with `-c deepl -c google`). Always select exactly one target with `-c <id>`; the runner does.
Coverage cases (tag `[live_coverage]`, visible, no network, no keys, part of every normal run): every `providers\*.json` is loaded (a file with a parse error or an empty `name` is dropped by `load_all` and fails here), no provider is missing, each config has an identifier of lowercase letters, digits and underscores, a name, an endpoint and a response path, at most one `password` setting with the key `api_key`, no required `text` setting, a `model` choice with a default inside its choices for every chat provider, only known template variables (`text`, `target_lang`, `target_lang_code`, `source_lang`, `source_lang_code`, `deepl_api_host` and the config's own setting keys), `en` and `de` resolving in a `languages` map, and no two providers sharing a key variable. A model folder with only half of a model fails `translation_engine_t::load, every model folder is complete`. The `[u]` cases build broken configs from inline JSON and check that each rule fires.
Runner `scripts\test-runners\run_translation_provider_tests.py` (shared target reading in `translation_targets.py`):
```
py scripts\test-runners\run_translation_provider_tests.py --list [--config Debug]
py scripts\test-runners\run_translation_provider_tests.py --provider <id> [--config Debug] [--dry-run]
py scripts\test-runners\run_translation_provider_tests.py --model <folder> [--config Debug] [--dry-run]
py scripts\test-runners\run_translation_provider_tests.py --self-check
```
- Exactly one target per call; there is no `--all`. An unknown id is a usage error (exit 2) that lists the valid ids.
- `--list` prints one line per target: the key variable name, `present` or `missing`, and the number of models. It never prints a value. It reads the main checkout's gitignored `.env` (`NAME=value` lines); `YAMPT_ENV_FILE` names another file, which is how to run with no keys.
- A run starts `x64\<Config>\yampt.tests.exe "[live_provider]" -c <id>` (or `"[live_model]"`) with every `YAMPT_KEY_*` variable removed from the child environment except the selected one. Every value found in `.env`, also URL-quoted, is replaced by `***` in all output and in the result file `%TEMP%\yampt_translation_provider_tests\<id>.json`. The result file holds the full test output (`output`, no line limit) and the per-section summary (`sections`); the run prints the summary, one line per section and model with its passed and failed assertion counts. The only file written into the repository is the status file below.
- Result values: `PASSED`, `FAILED`, `SKIPPED`, `NOT RUN` and `PASSED_WITH_ISSUES`. The runner computes `PASSED_WITH_ISSUES` itself: when a run fails, it reads the Catch2 XML report and takes every failed check as the pair of its section and its exact problem text (for example `morrowind strings` and `placeholder lost: @Tribunal Temple#`). If every failed check is listed in the Check column of an open issue of the target in the issues table of the status file, the result is `PASSED_WITH_ISSUES` and the matched issue ids go into the Behavior summary. A failed check that no open issue lists, a report that cannot be read, an exception, or a failure count that does not add up gives `FAILED`. Matching is by exact text, never fuzzy. The runner never adds, changes or closes an issue; only the user does.
- Exit codes: 0 passed or passed with issues, 1 failed, 2 usage error or missing build, 3 skipped (the reason is in the output). `--dry-run` prints the command and the key variable name and starts nothing.
End-to-end counterpart `scripts\yeditor-e2e-tests\run_translator_live_provider_test.py` (same `--list`, `--provider <id>`, `--model <folder>`, same target lists, `--config`, `--keep`): in the real Release `yTranslator.exe` with a temporary `yTranslator.ini` and the synthetic dictionary, it types the key in Settings > Auto Translation > Web Providers, chooses the provider in the Auto Translate tab, translates the entry `Silver Dagger` (one scenario, with a fresh launch, per listed model), checks the translation and status cells, saves and checks the saved entry (`new` differs from `old`, `status` is `model`). A missing key or model exits 3 before any window opens. It is not part of the suite of `run_e2e_tests.py` (it needs keys and the network); that runner only lists it as a live script so `--self-check` accepts it. The Settings dialog steps are written without a window run and may need one correction pass at the first run.
Current status of every target (key presence, last live run, result, known behavior) and the list of issues are kept in `translation-provider-status.md`; the runner updates the row of the target it ran after each live run and reads the issues without writing them. `--self-check` fails when a target has no row, when an issue has no target, no `open` status or no note under Known behavior, and when the recorded sample reports are classified wrongly (`PASSED_WITH_ISSUES`, `FAILED`, an unrecorded failure next to a recorded one).
Cost of one run of every paid provider is about 2 cents. An OpenAI billing error means the user tops up credit, not a yampt bug.

## Merge Test Matrix (`sub_record_merge_t::merge, truth table matrix, *`)
Unit tests in `yampt.tests/source/tests.merge_matrix.cpp` with helpers in `yampt.tests/source/merge_matrix/`. For every record type, the generator lists the units from the decode tables (each sub-record, with one unit per schema size), builds a record version per slot with `sub_record_merge_t::merge` inputs, and runs every pattern of 2, 3 and 4 versions with absence (5, 15 and 52 patterns). Each result is checked against the general rule of `merge-truth-table.md`: scan from the winner down, the first version that differs from Base is the result (I1 to I3), `changed` is true exactly when the merged record differs from the winner (I4), and sub-record order follows the winner (I10): a sub-record the winner lacks sits at its `record_composition` slot, after no sub-record whose slot comes later, and only a type with no slot may be appended at the end. In every INFO case, including the two-version groups and the `dialogue_conditions` cases, the merged record keeps its conditions as one block (I11): all SCVR, INTV and FLTV sub-records are contiguous, the block comes after NAME and before BNAM when those exist, and each SCVR is directly followed by its INTV or FLTV. Two-version groups must return the winner unchanged.
- A failing case prints one line: `[matrix] WEAP WPDT size=32 row=4.6 pattern=B,v,w,B invariant=I3 expected=w got=v`. `row` is the truth-table row (`extra` when the table has none), `-` in the pattern is an absent sub-record.
- At most 200 lines are printed; set `YAMPT_MATRIX_ALL=1` to print all of them. The ENAM entries of ALCH, ENCH and SPEL are ignored by the I10 order check because the ENAM phase rewrites them as a group at the record end, and a test pins that ENAM is the last sub-record of those types. The INFO SCVR, INTV and FLTV sub-records are ignored by the I10 order check because the condition-list phase writes the selected list as a whole where the winner's list was; I11 checks their placement instead. The summary line reads `[matrix] total=... failed=... known=... stale=... unexpected=...`.
- A failure is accepted only when `merge_matrix_known_failures.cpp` lists it (record type, sub-type, payload size, row, pattern, invariant, and the `TODO.md` item that tracks the bug; one entry per failing case, no wildcards). Every entry needs the user's approval. A listed failure that passes is stale and fails the test: remove the entry.
- A record cannot exist without its required sub-records (OpenMW fails with `Missing NPDT subrecord` for NPC_ and CREA unless the record is deleted). `merge_matrix_required_sub_records.cpp` lists, per record type, every sub-record whose absence makes an `esm.fail("Missing ...")` in the loaders of `components/esm3/load*.cpp`, with the loader file and the line of the `fail` call (NAME is the record id and never a unit; its rows document the loader). The generators never make a required sub-record absent in any version: patterns with absence are skipped for those units in the main runner, the independence, empty-value and CELL header cases, while value patterns stay. Add a record type or sub-record to the table when a loader gains a `Missing` check.
  | Record | Sub-record | OpenMW loader line                 |
  |--------|------------|------------------------------------|
  | ACTI   | NAME       | components/esm3/loadacti.cpp:43    |
  | ALCH   | NAME       | components/esm3/loadalch.cpp:64    |
  | ALCH   | ALDT       | components/esm3/loadalch.cpp:66    |
  | APPA   | NAME       | components/esm3/loadappa.cpp:59    |
  | APPA   | AADT       | components/esm3/loadappa.cpp:61    |
  | ARMO   | NAME       | components/esm3/loadarmo.cpp:95    |
  | ARMO   | AODT       | components/esm3/loadarmo.cpp:97    |
  | BODY   | NAME       | components/esm3/loadbody.cpp:53    |
  | BODY   | BYDT       | components/esm3/loadbody.cpp:55    |
  | BOOK   | NAME       | components/esm3/loadbook.cpp:111   |
  | BOOK   | BKDT       | components/esm3/loadbook.cpp:113   |
  | BSGN   | NAME       | components/esm3/loadbsgn.cpp:48    |
  | CELL   | DATA       | components/esm3/loadcell.cpp:124   |
  | CLAS   | NAME       | components/esm3/loadclas.cpp:140   |
  | CLAS   | CLDT       | components/esm3/loadclas.cpp:142   |
  | CLOT   | NAME       | components/esm3/loadclot.cpp:67    |
  | CLOT   | CTDT       | components/esm3/loadclot.cpp:69    |
  | CONT   | NAME       | components/esm3/loadcont.cpp:85    |
  | CONT   | CNDT       | components/esm3/loadcont.cpp:87    |
  | CONT   | FLAG       | components/esm3/loadcont.cpp:89    |
  | CREA   | NAME       | components/esm3/loadcrea.cpp:195   |
  | CREA   | FLAG       | components/esm3/loadcrea.cpp:199   |
  | CREA   | NPDT       | components/esm3/loadcrea.cpp:197   |
  | DOOR   | NAME       | components/esm3/loaddoor.cpp:49    |
  | ENCH   | NAME       | components/esm3/loadench.cpp:51    |
  | ENCH   | ENDT       | components/esm3/loadench.cpp:53    |
  | FACT   | NAME       | components/esm3/loadfact.cpp:158   |
  | FACT   | FADT       | components/esm3/loadfact.cpp:160   |
  | INGR   | NAME       | components/esm3/loadingr.cpp:129   |
  | INGR   | IRDT       | components/esm3/loadingr.cpp:131   |
  | LAND   | INTV       | components/esm3/loadland.cpp:89    |
  | LEVC   | NAME       | components/esm3/loadlevlist.cpp:75 |
  | LEVI   | NAME       | components/esm3/loadlevlist.cpp:75 |
  | LIGH   | NAME       | components/esm3/loadligh.cpp:62    |
  | LIGH   | LHDT       | components/esm3/loadligh.cpp:64    |
  | LOCK   | NAME       | components/esm3/loadlock.cpp:59    |
  | LOCK   | LKDT       | components/esm3/loadlock.cpp:61    |
  | LTEX   | NAME       | components/esm3/loadltex.cpp:43    |
  | LTEX   | INTV       | components/esm3/loadltex.cpp:45    |
  | MISC   | NAME       | components/esm3/loadmisc.cpp:59    |
  | MISC   | MCDT       | components/esm3/loadmisc.cpp:61    |
  | NPC_   | NAME       | components/esm3/loadnpc.cpp:233    |
  | NPC_   | FLAG       | components/esm3/loadnpc.cpp:237    |
  | NPC_   | NPDT       | components/esm3/loadnpc.cpp:235    |
  | PGRD   | DATA       | components/esm3/loadpgrd.cpp:141   |
  | PROB   | NAME       | components/esm3/loadprob.cpp:59    |
  | PROB   | PBDT       | components/esm3/loadprob.cpp:61    |
  | RACE   | NAME       | components/esm3/loadrace.cpp:174   |
  | RACE   | RADT       | components/esm3/loadrace.cpp:176   |
  | REGN   | NAME       | components/esm3/loadregn.cpp:124   |
  | REPA   | NAME       | components/esm3/loadrepa.cpp:59    |
  | REPA   | RIDT       | components/esm3/loadrepa.cpp:61    |
  | SCPT   | SCHD       | components/esm3/loadscpt.cpp:159   |
  | SKIL   | INDX       | components/esm3/loadskil.cpp:107   |
  | SKIL   | SKDT       | components/esm3/loadskil.cpp:111   |
  | SNDG   | NAME       | components/esm3/loadsndg.cpp:46    |
  | SNDG   | DATA       | components/esm3/loadsndg.cpp:48    |
  | SOUN   | NAME       | components/esm3/loadsoun.cpp:50    |
  | SOUN   | DATA       | components/esm3/loadsoun.cpp:52    |
  | SPEL   | NAME       | components/esm3/loadspel.cpp:55    |
  | SPEL   | SPDT       | components/esm3/loadspel.cpp:57    |
  | SSCR   | NAME       | components/esm3/loadsscr.cpp:39    |
  | SSCR   | DATA       | components/esm3/loadsscr.cpp:41    |
  | STAT   | NAME       | components/esm3/loadstat.cpp:39    |
  | WEAP   | NAME       | components/esm3/loadweap.cpp:180   |
  | WEAP   | WPDT       | components/esm3/loadweap.cpp:182   |
- Phase 1 covers DOOR, MISC, WEAP, ALCH and NPC_. Phase 2 covers the other generic-path types: ACTI, APPA, BODY, BOOK, BSGN, CLAS, CONT, CREA, ENCH, GLOB, GMST, INGR, LIGH, LOCK, LTEX, MGEF, PROB, RACE, REPA, SKIL, SNDG, SOUN, SPEL, SSCR and STAT. LAND, PGRD and SCPT are merge-excluded and only assert the flag. Keyed lists (NPCO, NPCS) are bystanders. A synthetic record holds one member of each set of alternatives in `sub-record-order.md` (GMST `STRV`, `INTV` or `FLTV`; INFO `QSTN`, `QSTF` or `QSTR`; INFO `INTV` or `FLTV` after `SCVR`): the unit under test when it is a member, else the first. When the unit is a member of the INFO condition pair and a version leaves it out, that version leaves out the whole `SCVR` pair. Run one type with `x64\Debug\yampt.tests.exe "sub_record_merge_t::merge\, truth table matrix\, WEAP"` (the comma needs the backslash).
- The INFO quest markers (QSTN, QSTF, QSTR) are a single choice: each is checked alone like any sub-record, and they are left out of the independence level because one decides for all three.
- A sub-record whose rule is `skip_merge` (LTEX INTV) is checked as winner-only: the result must equal the winner value in every pattern (reported as I2). A schema without a fixed size but with one fixed-width field (GLOB FNAM, one byte) gets a payload of that width, because the merge reads the field at its real width.
- Phase 3 is in `tests.merge_matrix_phase3.cpp`, one `TEST_CASE` per level, each running all 30 generic-path types. A case at these levels prints `level=<level> detail=<field, bit or layout>` in its failure line, and a known-failure entry names the same level and detail. Levels:
  - `field`: every value field of every schema (value patterns of 2 to 4 versions); only that field differs between versions. A min/max pair from the paired rules (WEAP WPDT damage, CREA NPDT attacks) is one unit, because the pair rule moves both together.
  - `byte_splice`: every multi-byte field, each version changing a different byte of it (the old `merge_bug` fixture); the field must come whole from one version.
  - `bit`: every named flag bit and `bool_bit` of every schema, both base values, two-value patterns (2, 4 and 8 patterns). The NPC autocalc bit, which follows the NPDT size, is left out.
  - `header_bit`: all 32 bits of the record header flags (including blocked, `0x2000`). Persistent and blocked are checked by the 3-way rules, deleted (`0x20`) and ignored (`0x1000`) too (alone in a case, the latest changer of the record is the latest changer of the bit), and every other bit as winner-only. The `independent_header_bit` level keeps deleted and ignored off in every version, because they follow the whole record rather than their own pattern.
  - `independent_sub_record`, `independent_field`, `independent_bit`, `independent_header_bit` (I6, I8): all units of one record (or one sub-record) at once, each with a different pattern, rotated through every pattern; each unit must resolve as it does alone. ENAM effect lists, variable-size NPDT and the size-linked FLAG are left out, because their own mechanisms decide them.
  - `trailing_null` (I5): every text sub-record, 3 and 4 versions, with an extra trailing null on the base, the winner, the intermediates or growing per version; the text must resolve as without the nulls, and `changed` must be true only when the text differs from the winner.
  - `empty_value` (I9): every text sub-record with the extra symbol `e` (a sub-record whose payload is one null byte), against absence and values.
  - `empty_sub_record` (I9): every text sub-record with the extra symbol `e` as a sub-record with size 0, in two layouts (size 0 only, and size 0 followed by the uncounted 0 byte), against absence and values; the empty value must resolve as a value, not as absence.
  - `size_change`: NPC_ NPDT where the versions mix 12- and 52-byte payloads (the old `mismatch_npc` fixture).
  - Every case at these levels also checks I4 and I7 (feeding the merged record back as the winner returns `changed == false`).
- `tests.merge_matrix_fixtures.cpp` pins the remaining cases of the old fixture folder (the local Morrowind `tests` folder) with specific values: WEAP WPDT Value and Speed from two plugins, NPC_ NPDT 52 Strength and Health from two plugins, the WPDT Health byte splice, a 12-byte NPDT intermediate over an unchanged 52-byte winner, and the BOOK blocked flag.
- Phase 4 is in `tests.merge_matrix_lists.cpp`: one `TEST_CASE` per list mechanism, each with its own enumerator file (`merge_matrix_leveled_cases`, `merge_matrix_keyed_cases`, `merge_matrix_faction_cases`, `merge_matrix_enam_cases`, `merge_matrix_armor_cases`); the mechanisms share only the case builder (`merge_matrix_list_support`) and the runner (`merge_matrix_list_runner`), never a merge path. Run them with the tag `[matrix_lists]`. The key under test sits between constant bystander keys. Each key runs the 5, 15 and 52 patterns of 2, 3 and 4 versions with absence (presence only where the key has no value) and is checked per key against the general rule (I2, I3). The `*_independent_*` levels put two keys with different patterns in one record (every pair of patterns) and compare each key with the result of the same record where the other key is absent in every version (I6, "resolves as it does alone"), so a defect of one key is reported once, at its own level. Levels:
  - Leveled lists, `leveled_list_merge_t::merge` for LEVI and LEVC, 2 to 4 versions (a leveled list is merged for two versions too): `leveled_item` (one item, its level in INTV, or absent), `leveled_occurrence` (a second occurrence of an item whose first occurrence stays), `leveled_independent_items`, `leveled_header_value` (NNAM), `leveled_header_bit` (DATA flag bits), `leveled_header_flags` (the 32 header bits). The merged list is sorted by level, so the order is not checked. Feeding the result back as the winner must return the same record (I7).
  - Keyed lists (NPCO of CONT, CREA and NPC_; NPCS of CREA, NPC_ and RACE; the types and keys come from `keyed_list_specs`): `keyed_key`, `keyed_independent` and `keyed_duplicate` (one item id listed twice with different counts, in every version, must come out unchanged). NPCS has no value, because its 32-byte payload is the key, so its patterns are presence only.
  - FACT reactions: `faction_reaction` and `faction_independent` (ANAM plus INTV, keyed by the faction name).
  - ENAM effect lists (ALCH, ENCH, SPEL), one unit per record: `enam_slot_first` (slot 0 under test, slot 1 unchanged), `enam_slot_last` (slot 1 present or absent), `enam_slot_field` (every ENAM field and the magnitude min/max pair, with a bystander slot 1) and `enam_effect_list` (the whole list is the value: a middle effect present, edited or removed between two constant effects, so the later effects shift; the merged list must equal the list of the version the truth table selects). There is no independence level for effects, because the list is not merged per effect.
  - ARMO and CLOT parts: `armor_part_group` (a whole body part, keyed by its slot), `armor_part_male` (BNAM), `armor_part_female` (CNAM), `armor_independent_parts`, `armor_independent_names`, `armor_header_value` (MODL), `armor_header_flags`.
  - The tests `ARMO unit levels`, `CLOT unit levels` and `FACT unit levels` run the phase 1 and phase 3 levels on those types, without INDX, BNAM, CNAM, ANAM and INTV, which the mechanisms above own.
  - `leveled_fixture_remove_wins` (LEVI and LEVC) is the old `sc_remove_wins` fixture: an intermediate removes an item, the winner lists it twice, and the truth-table result (two entries) is checked.
  - The I10 order check ignores the sub-records a mechanism rewrites as a group at the record end: ENAM slots, the FACT reaction pairs (ANAM and INTV) and the ARMO and CLOT body parts (INDX, BNAM, CNAM). A test each pins that FACT reactions and ARMO parts are written after the other sub-records. A unit takes the sizes of the record's own schema when it has one, so FACT RNAM is the 32-byte field only.
  - A sanity test checks that the extractors of every list level return a value exactly when the pattern has the key in that version.
- `tests.merge_matrix_list_fixtures.cpp` pins the remaining cases of the old fixture folder with specific values: the `merge_fixtures\leveled_lists` scenarios and `list_creatures` (item and count changes, removal, calculation flags), the NPCO inventory union, the ENCH ENAM magnitude minimum raised by an intermediate, `armo_field_merge` (six versions of ARMO AODT) and `armo_cnam` (a female part name added by an intermediate; the body part INDX is one byte, as the format and the merge expect). `sc_remove_wins` is not pinned there but run as the `leveled_fixture_remove_wins` level above.
- Phase 5 is in `tests.merge_matrix_phase5.cpp` (tag `[matrix_cells]`) with its own helpers: `merge_matrix_cell_builder` (CELL versions with a header and reference groups), `merge_matrix_cell_effective` (the load-order view of a version: carry-over groups of the CELL behavior table are filled from the previous version, references a version does not carry are inherited), `merge_matrix_cell_runner` (compares the merged patch laid over the winner with the truth table), `merge_matrix_cell_header_cases`, `merge_matrix_cell_group_cases`, `merge_matrix_dialogue_cases` and `merge_matrix_region_cases`. Whole-record deletion (a version that is the id sub-record plus `DELE`) is in `tests.merge_matrix_deleted_records.cpp` (tag `[matrix_deleted]`) with `merge_matrix_deleted_cases`. Its known failures are in `merge_matrix_deleted_known_failures_part_*.cpp`, generated from a `[matrix_deleted]` run log by `scripts/matrix-known-failures/generate_deleted_known_failures.py <log>`. A reference is keyed by an explicit identity per version, not by its FRMR value. The guard patch (docs/dev/reference/guard-patch-requirements.md) is in `tests.merge_matrix_guard.cpp` (tag `[matrix_guard]`): it runs the real merge (`auto_merge_t::execute`) on synthetic plugins with one guard plugin at every position, with and without the record, and checks fields, flag bits, whole-record presence, leveled list entries and NPCO/NPCS entries against `merge_matrix_guard_oracle`, plus the shockball and Com_Chest_11_k01 examples. Run it with `YAMPT_MATRIX_ALL=1` and group the failures by rule with `scripts/test-runners/summarize_guard_matrix.py <log> <report.md>`. Its known failures are in `merge_matrix_guard_known_failures_part_*.cpp`, generated from that log by `scripts/matrix-known-failures/generate_guard_known_failures.py <log>`.
  - CELL header levels: `cell_header_sub_record` (every header sub-record, absence means carry-over; NAM0 is skipped on merge, so the winner stays), `cell_header_water` (INTV and WHGT as one group; if the winner has either kind, an intermediate's other kind is not added), `cell_header_independent`, `cell_header_empty` (an empty region is not absent). The generic unit levels run on CELL too (fields, byte splice, bits, header bits, trailing nulls).
  - CELL reference levels: `cell_group_owner` (ANAM of one reference, truth table; when the winner does not carry the reference nothing is written), `cell_group_added` (reference not in the master: the winner's whole reference wins), `cell_group_deleted` (the winner's whole reference wins over an intermediate DELE), `cell_group_marker` (MVRF and CNDT stay with the winner's reference, no orphan marker), `cell_group_independent_refs`, `cell_group_and_header`. The rest of a reference (scale, position) must always be the winner's.
  - REGN, DIAL and INFO run the generic unit levels. REGN adds `region_weather_size` (WEAT of 8 and 10 bytes) and `region_sound_occurrence` (two SNAM sounds with fixed names, the pattern in the chance); its SNAM sounds are a keyed list (key: the sound name) and also run with the NPCO and NPCS keyed-list levels. The NPC_ and CREA AI packages with their CNDT, and their DODT destinations with DNAM, are each one whole list (`whole_list_groups` in the behavior table): they run the value levels but have no field, bit or independence units, like ENAM. INFO adds `dialogue_conditions` (SCVR with INTV or FLTV: the whole list is the value, the last version that differs from Base wins).
- `tests.merge_matrix_cell_fixtures.cpp` pins the remaining old fixture cases with specific values (`cell_absent_subrecords`, `Ref Test Interior`, the `Background` INFO and DIAL) and explicit CELL reference scenarios: same object index with different owners, missing reference identities (an `[error]` is logged and no reference is merged), NAM0 never written, moved reference marker, DELE kept, winner scale kept.
- Phase 6 is the dump-state cases `matrix_items`, `matrix_actors`, `matrix_dialogue`, `matrix_world` and `matrix_lists` in `scripts/test-runners/dump_state_matrix_cases.py` (record builders in `dump_state_matrix_records.py`, installed by `run_dump_state_tests.py`). Each case starts `yEditor --dump-state --merge` once on four plugins (a base master and three that load after it; a record missing from the last plugin has the versions [B, I1, W]) and asserts the values in the `Merged Patch.esp` column for the truth-table shapes of its group, and that a record whose result equals the winner is not written to the merged patch:
  - `matrix_items`: WEAP (WPDT Value, WPDT Speed, FNAM) and MISC (FNAM) in rows 3.2, 3.3, 4.2, 4.6 and 4.9.
  - `matrix_actors`: CREA NPCO, one stack added by one plugin and another removed by a later one, and a count changed by an intermediate (3.3).
  - `matrix_dialogue`: INFO text changed by an intermediate with an unchanged winner (3.3), and the conditions (SCVR) taken whole from the last version that changed them.
  - `matrix_world`: CELL DATA flag bit (3.3), the carry-over AMBI that the winner omits, and REGN WEAT (3.3).
  - `matrix_lists`: LEVI level per occurrence, FACT reaction value and ALCH ENAM slot magnitude (4.6).
- Decisions: the old fixture folder (the local Morrowind `tests` folder) stays. Of that folder, the summon, fog and cell-name fixers and the single-plugin records are not `merge()` behavior (component tests), and `all_types` and `encoding` are decode fixtures, not merge cases.
## Sub-record Order Coverage (`[order_coverage]`)
Cases that check sub-record order against the table in `yampt.tests/source/sub_record_order/` (generated from `docs/dev/reference/sub-record-order.md`, which follows the order OpenMW writes). The copy and load-save sweeps run in the normal run and fail on any order failure; they carry no known-failure entries. The other two are hidden reports, run on request:
```
x64\<Config>\yampt.tests.exe "[.order_coverage]"
```
| Case                                                                       | Runs | Reports                                                                                      |
|----------------------------------------------------------------------------|------|----------------------------------------------------------------------------------------------|
| `sub_record_schema_t::record_composition, composition disagreements with M ids` | hidden | Disagreements between the table and `record_composition`, with the M01-M15 id. Not 0 yet: the open M09 to M15 items in TODO.md |
| `sub_record_merge_t::merge, order coverage I12 failures grouped by bug`    | hidden | Merge matrix invariant I12 (merged record follows the table), grouped by bug. I12 itself runs in every matrix case, so this report repeats those checks |
| `merge_patch_ops_t::patch_sub_record, order coverage copy failures grouped by path` | normal | Copy of one sub-record, one field or one bound group into a record that lacks it |
| `plugin_scan_t::load_plugin, order coverage load-save failures grouped by stage`    | normal | Load, copy, save and reload of one record per table type                          |
- I12 is on by default (`merge_matrix_runner::run_options_t::table_order`), next to I10 and I11.
- The copy cases call the same `merge_patch_ops_t` functions as the Copy menu items. Copy to Merged Patch and Copy to Active Plugin share one code path, so one set of cases covers both.

## End-to-End Suite Runner (`run_e2e_tests.py`)
Runs every end-to-end script against the real `yEditor.exe` and `yTranslator.exe` windows, one after the other (only one UI-driven app may run at a time). Run on request or before a release, never in the pre-commit set. It needs an interactive, unlocked desktop, the build of the chosen config and the Python modules `pywinauto` and `Pillow`.
```
py scripts\test-runners\run_e2e_tests.py [--app yeditor|ytranslator] [--config Release] [--keep]
py scripts\test-runners\run_e2e_tests.py --list
py scripts\test-runners\run_e2e_tests.py --self-check
```
- Every suite script runs on any machine at any time: it builds its plugins and dictionaries on the fly in a temporary folder, copies the build output there and writes its own temporary `yEditor.ini` or `yTranslator.ini` next to the copied exe (the user's ini files are never read or written), uses no real game file, MO2 install, network or API key, and removes the temporary folder at the end. `--keep` leaves it, and a failed `run_yeditor_scenarios.py` keeps it for the failure screenshot.
- Preflight: the runner stops with an `[error]` line when the build, `pywinauto` or `Pillow` is missing, or when any `yEditor` or `yTranslator` process is running. A running instance is never closed by the runner and could otherwise be driven by mistake. Every script stops on a running instance as well.
- Result file: `<repo>\.agents\e2e\results.json` (the `.agents` folder is gitignored) with the start time, the config, the totals and, per script, `app`, `script`, `status` (`pass`, `fail` or `timeout`), `exit_code`, `seconds` and the last 30 output lines. One line per script is printed. Exit code 0 when every script passed. A script has 20 minutes.
- `--self-check` fails when a `.py` file in `scripts\yeditor-e2e-tests` is listed in none of the four tables of the runner (suite, library, exploration tool, live script) or a listed file is missing, so a new script cannot be left out of the suite unnoticed.

| Script                                      | App         | Kind             | Data it builds                                                                                                                                                                                                                                                                                                                                                                                                 |
|---------------------------------------------|-------------|------------------|----------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------|
| `run_yeditor_scenarios.py` (`--regression`) | yEditor     | suite            | NPC `ahnassi` with master `Morrowind.esm` in three versions (base, Level 10, Strength 60), a single plugin for the header check, a stub folder with `StubMod.omwaddon.esp`, `StubMod.omwaddon` and `Plain.esp`                                                                                                                                                                                                 |
| `run_qa_work_editor_cases.py`               | yEditor     | suite            | One folder per case with small plugin sets built from the `run_dump_state_tests.py` builders (cells, creatures, NPCs, references, armor and clothing), an MO2 profile tree and an OpenMW config tree. The esmtool check runs only when `YAMPT_ESMTOOL` names an `esmtool.exe` and is not asserted                                                                                                              |
| `run_yeditor_open_edit_copy_test.py`        | yEditor     | suite            | Shared set from `yeditor_fixture.py`: `Base.esm` (NPCs guard, merchant, trader), `Mod_A.esp` (guard Level 6, trader Level 7, new NPC scout), `Mod_B.esp` (guard Strength 60 and name `Guard Captain`, trader Strength 55, merchant unchanged). Scenarios: open a folder, compare columns (cells and preview panes), edit a field and save (checked on disk), copy a record to the active plugin (disk and Log) |
| `run_yeditor_merge_exclude_lock_test.py`    | yEditor     | suite            | The same shared set from `yeditor_fixture.py`. Scenarios: Create Merged Patch (patch contents, status, Log lines), exclude a record, exclude a sub-record (patch contents and saved rule), lock a record (the edited Level survives patch regeneration)                                                                                                                                                        |
| `run_yeditor_filter_and_files_test.py`      | yEditor     | suite            | The shared set for Conflicts Only, Advanced Filters (record ids listed per filter) and Create New Plugin (files on disk and Log lines). Clean All uses `Dirty.esp` (an evil GMST, a junk exterior cell, one NPC) and `Plain.esp` (one NPC)                                                                                                                                                                     |
| `run_qa_translator_cases.py`                | yTranslator | suite            | One dictionary `qa_dict.json` (topics, a response that mentions them, item names, two cells that contain item names). Click points and the Original panel rectangle come from UI Automation rectangles                                                                                            |
| `run_translator_retired_model_test.py`      | yTranslator | suite            | One local test provider, a throwaway HTTP server on `127.0.0.1`, the literal key `test-key`                                                                                                                                                                                                                                                                                                                    |
| `run_translator_spell_menu_test.py`         | yTranslator | suite            | A tiny spell dictionary (`hello`, `world`) and two dictionaries with one entry each. The first row is found from UI Automation rectangles                                                                                                                                                                                                                                                                      |
| `run_translator_all_dicts_test.py`          | yTranslator | suite            | Two dictionaries in one workspace (`alpha.json`: "Plain Cap" and "Silver Dagger"; `beta.json`: "Silver Ring"), listed in a temporary ini. Scenarios: the All Dicts button starts off, searching "silver" lists the active dictionary row and the read-only row of the other dictionary, selecting the read-only row loads its translation, its translation cell does not open an editor, opening the other dictionary swaps the editable and the read-only part |
| `run_translator_edit_save_test.py`          | yTranslator | suite            | Two dictionaries in one workspace (`common_items.json`: three untranslated and one in progress entry in chapters FNAM and CELL, one translated entry; `common_other.json`: one entry), listed in a temporary ini. Scenarios: open from a workspace, select an entry, type and commit with Shift+Enter, status keys F10, F9 and Del, save (table cells, title and the saved file are checked)                   |
| `run_translator_filters_find_test.py`       | yTranslator | suite            | The same two dictionaries. Scenarios: type filter, status filter, toolbar search with Aa and with `.*` (including an invalid pattern, which shows no rows), Find & Replace with Replace All (status bar, cell, saved file)                                                                                                                                                                                     |
| `run_translator_auto_translate_test.py`     | yTranslator | suite            | The same two dictionaries and a provider file `providers\local_fake.json` that points at a throwaway HTTP server on `127.0.0.1`; the server records the requests and returns a fixed translation. No other provider is installed. Scenarios: translate an untranslated entry (request body, cell, status), saved file after the translation, a translated entry is refused (log line, nothing sent)            |
| `run_exclusion_scenarios.py`                | yEditor     | exploration tool | Real corpus plugins; not part of the suite                                                                                                                                                                                                                                                                                                                                                                     |
| `make_merged_patch_per_build.py`            | yEditor     | exploration tool | A real MO2 profile; not part of the suite                                                                                                                                                                                                                                                                                                                                                                      |
| `make_mo2_sandbox.py`                       | yEditor     | exploration tool | A real MO2 install (creates a junction); not part of the suite                                                                                                                                                                                                                                                                                                                                                 |

Libraries imported by the scripts, with no data of their own except the shared yEditor plugin set: `e2e_workbench.py` (temporary work folder, build copy, test ini, refusal to run next to another instance), `scenario_runner.py`, `common_script.py` (command line and scenario loop of the three common-path yEditor scripts), `yeditor_fixture.py` (the shared plugin set and reading an NPC back from a saved plugin), `yeditor_common_actions.py` (cell and preview-pane reads, menu labels, Log tab, toolbar check boxes, Create New Plugin, Clean All), `synthetic_plugins.py`, `translator_actions.py`, `translator_fixture.py` (the shared yTranslator dictionaries), `translator_session.py` (the yTranslator window driver), `translator_script.py` (scenario loop of the new yTranslator scripts), `yeditor_actions.py`, `ui_driver.py`, `snapshot_build_output.py`, `qa_plugin_reader.py`, `report_ui_steps.py`, `summarize_ui_tree.py`.

## Retired Model End-to-End Test (`run_translator_retired_model_test.py`)

Drives the real Release `yTranslator.exe` window with pywinauto. Run on request, like the other end-to-end scripts, never in the pre-commit set.

```
py scripts\yeditor-e2e-tests\run_translator_retired_model_test.py [--config Release] [--keep]
```

- Copies the build output to a temporary folder and replaces its `providers` folder with one local test provider whose models endpoint is a throwaway HTTP server on `127.0.0.1`. The temporary `yTranslator.ini` holds the literal key `test-key` and a saved model the provider does not offer. The user's `yTranslator.ini`, real keys and the network are never used.
- Checks that the saved model is listed first and selected, and that the warning is in the Auto Translate message box at startup and again after Refresh, and that picking another model adds no warning and saves the picked model.
- Exit code 0 when every check passes. `--keep` leaves the temporary folder. Close any running yTranslator started from that folder first; only one UI-driven app may run at a time.

## Test Discovery

The Catch2 adapter's `FilenameFilter` in `yampt.runsettings` matches `yampt.tests`. The `.runsettings` file uses `--reporter xml` for discovery, which handles test names of any length.

## Synthetic ESM Tests

Hand-crafted binary records test exactly the case they include. Real plugins do not cover every edge case, so each edge case found while testing many real plugins is encoded as a synthetic test. When one fails, check sub-record sizes, key formats (zero-padded INDX) and null terminators in the test data first.
