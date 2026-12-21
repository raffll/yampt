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

`deepl.json` chooses the host from the key: a key ending in `:fx` (DeepL API Free) goes to `api-free.deepl.com`, any other key goes to `api.deepl.com`.
## Merge Test Matrix (`sub_record_merge_t::merge, truth table matrix, *`)
Unit tests in `yampt.tests/source/tests.merge_matrix.cpp` with helpers in `yampt.tests/source/merge_matrix/`. For every record type, the generator lists the units from the decode tables (each sub-record, with one unit per schema size), builds a record version per slot with `sub_record_merge_t::merge` inputs, and runs every pattern of 2, 3 and 4 versions with absence (5, 15 and 52 patterns). Each result is checked against the general rule of `merge-truth-table.md`: scan from the winner down, the first version that differs from Base is the result (I1 to I3), `changed` is true exactly when the merged record differs from the winner (I4), and sub-record order follows the winner (I10). Two-version groups must return the winner unchanged.
- A failing case prints one line: `[matrix] WEAP WPDT size=32 row=4.6 pattern=B,v,w,B invariant=I3 expected=w got=v`. `row` is the truth-table row (`extra` when the table has none), `-` in the pattern is an absent sub-record.
- At most 200 lines are printed; set `YAMPT_MATRIX_ALL=1` to print all of them. The ENAM entries of ALCH, ENCH and SPEL are ignored by the I10 order check because the ENAM phase rewrites them as a group at the record end, and a test pins that ENAM is the last sub-record of those types. The summary line reads `[matrix] total=... failed=... known=... stale=... unexpected=...`.
- A failure is accepted only when `merge_matrix_known_failures.cpp` lists it (record type, sub-type, payload size, row, pattern, invariant, and the `TODO.md` item that tracks the bug; one entry per failing case, no wildcards). Every entry needs the user's approval. A listed failure that passes is stale and fails the test: remove the entry.
- Phase 1 covers DOOR, MISC, WEAP, ALCH and NPC_. Phase 2 covers the other generic-path types: ACTI, APPA, BODY, BOOK, BSGN, CLAS, CONT, CREA, ENCH, GLOB, GMST, INGR, LIGH, LOCK, LTEX, MGEF, PROB, RACE, REPA, SKIL, SNDG, SOUN, SPEL, SSCR and STAT. LAND, PGRD and SCPT are merge-excluded and only assert the flag. Keyed lists (NPCO, NPCS) are bystanders. Run one type with `x64\Debug\yampt.tests.exe "sub_record_merge_t::merge\, truth table matrix\, WEAP"` (the comma needs the backslash).
- A sub-record whose rule is `skip_merge` (LTEX INTV) is checked as winner-only: the result must equal the winner value in every pattern (reported as I2). A schema without a fixed size but with one fixed-width field (GLOB FNAM, one byte) gets a payload of that width, because the merge reads the field at its real width.
- Phase 3 is in `tests.merge_matrix_phase3.cpp`, one `TEST_CASE` per level, each running all 30 generic-path types. A case at these levels prints `level=<level> detail=<field, bit or layout>` in its failure line, and a known-failure entry names the same level and detail. Levels:
  - `field`: every value field of every schema (value patterns of 2 to 4 versions); only that field differs between versions. A min/max pair from the paired rules (WEAP WPDT damage, CREA NPDT attacks) is one unit, because the pair rule moves both together.
  - `byte_splice`: every multi-byte field, each version changing a different byte of it (the old `merge_bug` fixture); the field must come whole from one version.
  - `bit`: every named flag bit and `bool_bit` of every schema, both base values, two-value patterns (2, 4 and 8 patterns). The NPC autocalc bit, which follows the NPDT size, is left out.
  - `header_bit`: all 32 bits of the record header flags (including blocked, `0x2000`).
  - `independent_sub_record`, `independent_field`, `independent_bit`, `independent_header_bit` (I6, I8): all units of one record (or one sub-record) at once, each with a different pattern, rotated through every pattern; each unit must resolve as it does alone. ENAM effect lists, variable-size NPDT and the size-linked FLAG are left out, because their own mechanisms decide them.
  - `trailing_null` (I5): every text sub-record, 3 and 4 versions, with an extra trailing null on the base, the winner, the intermediates or growing per version; the text must resolve as without the nulls, and `changed` must be true only when the text differs from the winner.
  - `empty_value` (I9): every text sub-record with the extra symbol `e` (a sub-record whose payload is one null byte; a size-0 sub-record is not valid TES3 and the reader reads it as one byte), against absence and values.
  - `size_change`: NPC_ NPDT where the versions mix 12- and 52-byte payloads (the old `mismatch_npc` fixture).
  - Every case at these levels also checks I4 and I7 (feeding the merged record back as the winner returns `changed == false`).
- `tests.merge_matrix_fixtures.cpp` pins the remaining cases of the old fixture folder `C:\OMEN\Morrowind\tests` with specific values: WEAP WPDT Value and Speed from two plugins, NPC_ NPDT 52 Strength and Health from two plugins, the WPDT Health byte splice, a 12-byte NPDT intermediate over an unchanged 52-byte winner, and the BOOK blocked flag.
## Retired Model End-to-End Test (`run_translator_retired_model_test.py`)

Drives the real Release `yTranslator.exe` window with pywinauto. Run on request, like the other end-to-end scripts, never in the pre-commit set.

```
py scripts\yeditor-e2e-tests\run_translator_retired_model_test.py [--config Release] [--keep]
```

- Copies the build output to a temporary folder and replaces its `providers` folder with one local test provider whose models endpoint is a throwaway HTTP server on `127.0.0.1`. The temporary `yTranslator.ini` holds the literal key `test-key` and a saved model the provider does not offer. The user's `yTranslator.ini`, real keys and the network are never used.
- Checks that the saved model is listed first, selected and warned about at startup and after Refresh, and that picking another model hides the warning and saves the picked model.
- Exit code 0 when every check passes. `--keep` leaves the temporary folder. Close any running yTranslator started from that folder first; only one UI-driven app may run at a time.

## Test Discovery

The Catch2 adapter's `FilenameFilter` in `yampt.runsettings` matches `yampt.tests`. The `.runsettings` file uses `--reporter xml` for discovery, which handles test names of any length.

## Synthetic ESM Tests

Hand-crafted binary records test exactly the case they include. Real plugins do not cover every edge case, so each edge case found while testing many real plugins is encoded as a synthetic test. When one fails, check sub-record sizes, key formats (zero-padded INDX) and null terminators in the test data first.
