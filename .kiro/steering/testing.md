# Testing

Use the lowest layer that can see the behavior. This file is the single home for test rules. Other steering files and docs link here and do not restate them. Runner details and the pipeline output layout: `docs/dev/reference/test-details.md`.

## Layers

| Layer | Tests | Where | Data |
|---|---|---|---|
| Unit `[u]` | Logic in memory | `yampt.tests` | Inline bytes, no files |
| Component `[i]` | Classes with files: scan, merge, models | `yampt.tests` | Synthetic, in the temp folder |
| App integration | Real `yEditor.exe` via `--dump-state`: settings, load, merge and view together | `scripts\test-runners\run_dump_state_tests.py` | Synthetic, a test ini, the temp folder |
| App integration `[app]` | Real `yTranslator.exe` via `--dump-state --steps`: dictionaries, editing, filters, search and highlights together | Catch2 cases in `yampt.tests` that start the built app as a subprocess | Synthetic, a test ini, the temp folder |
| Pipeline integration | CLI dictionary pipeline | `scripts\test-runners\run_cli_pipeline_tests.ps1` | Real game files, translation engine |
| End to end | Real window and menus, driven by the UI driver: widget wiring and what the user sees | `scripts\yeditor-e2e-tests` (`ui_driver.py`) | Synthetic plugins, dictionaries and a temporary test ini. Runnable at any time. Staging only: run it on demand after merge, with the user's OK |
| Manual QA | What no test sees: the game, the look | `docs\dev\QA-*.md` | Real data |

## Rules

1. Start a bug fix with a failing test at the lowest layer that can see the bug.
2. Unit, component and app integration tests use only synthetic data. They never use real game files or the user's `yEditor.ini` / `yTranslator.ini`. Component and app integration tests keep their files in temp folders. Unit tests never touch files. All tests clean up and do not depend on test order.
3. Check specific values. Compare whole output only for before/after checks during a refactor, and do not commit those files. Pipeline integration (real-data runs) is the exception: it checks only that output exists and basic sanity.
4. Never commit real game or mod plugin content as a fixture. Committed fixtures are hand-built synthetic records.
5. When behavior depends on a count, limit or range, test several values inside the range and the boundaries. Do not test only the boundary.

## When

- Before a commit: Debug build, unit, component and app integration (`yampt.tests.exe` with its `[app]` cases, and `run_dump_state_tests.py`).
- Before a push: the same in Release.
- For pipeline or UI changes, and before a release: pipeline integration and manual QA.
- End to end is a staging test, not a dev test. Write the end-to-end test for every user-visible change in the same task. Agents never run it. They run only `run_e2e_tests.py --self-check`, and no done check requires a window-driving run. Run the whole suite (`scripts\test-runners\run_e2e_tests.py`) on demand after the work is merged, and only with the user's explicit OK. It opens real app windows on the user's desktop. Ask first, or present a plan (scripts, build, duration) and wait for acceptance.

## Running Tests

```
x64\<Config>\yampt.tests.exe
python scripts\test-runners\run_dump_state_tests.py [--config Release]
py scripts\test-runners\run_e2e_tests.py [--app yeditor|ytranslator] [--config Release]
```
`<Config>` is `Debug` or `Release`. The first command runs the unit, component and `[app]` tests (Catch2). The `[app]` cases start `yTranslator.exe` from the same folder, so build the solution first. The second command runs the yEditor app integration tests. The third command runs the end-to-end suite on the real windows (`docs/dev/reference/test-details.md`). It is never in the pre-commit set.

## Test Before Fix

Write the failing test FIRST, at the lowest layer that can see the bug. The test must fail against the broken behavior and pass after the fix. Most "GUI" bugs are computation bugs (a duplicate or omitted row, a wrong filtered set, a wrong status). Give them a failing logic test against the extracted seam. Give a failing end-to-end test that drives the real window only to an irreducibly visual bug (a view that fails to refresh, a rendering fault, a broken signal connection).

## Don't Delete Tests

- Never delete, skip or weaken a failing test to make a suite pass. Diagnose the root cause. Fix the test data or the code under test.
- Never remove a test file or test entry from a vcxproj (logic or GUI) to fix a build or linker error. Add the missing source, moc or include.
- If a test approach turns out to be fragile, report it and propose an alternative. Do not silently remove it.
- Deliberate retirement needs explicit user approval. It applies only to a test that should never have existed under this policy: a test that exercises Qt rather than our code, or plain computation that belongs in the logic suite. Move a computation test to the logic suite and keep its assertions. Net coverage must not drop. Never delete to hide a problem.
- Synthetic ESM tests (hand-built records) are the correct way to test the converter. When one fails, fix its data to match the real binary format. Do not dismiss it.
- Never edit an expected value to match what the code produced. A mismatch is a code bug or a test-data bug. Decide which and say which. Expected values are literals or come from `docs/dev/reference/merge-truth-table.md`. They never come from the code under test.
- Never hide a flaky test with a retry or a sleep. Find the shared state, ordering or timing cause.

## Testable Design

- Write a test for every function, at the lowest layer that can see it.
- Make every algorithm callable from a unit test without heavy dependencies (no file I/O, no UI, no loaded plugins). Put pure logic in free or namespace functions that take data and return results. Keep class methods that need infrastructure as thin wrappers (`code-style.md` → Function Design).
- Keep the logic suite free of UI. Verify widget wiring and rendering with end-to-end tests on the real window, only where a real risk exists.

## Unit and Component Test Rules

- Unit tests (`[u]`) are purely in-memory. They never create, write or read files.
- Component tests (`[i]`) may use temporary files and clean up after each test. Build temp paths with `test_temp::dir()` from `yampt.tests/source/test_temp.hpp` (a per-process folder under `%TEMP%`). Never call `temp_directory_path()` directly.
- Unit tests verify logic only: data structure operations, string handling, parsing from in-memory strings, algorithm correctness.
- Write no comments in test code: no spec references, requirement IDs or explanatory prose. The test name is the documentation.

## Unit Test Naming Convention

Format: `"owner::member, description"`. Examples: `"dict_merger_t::add_record, inserts entry"`, `"string_utils::trim_cr, no CR present"`, `"app_logger_t::add_log, sets error flag"`.

- Every name contains `::`. The owner is a class (`_t` suffix) or a namespace, fully qualified. After `::` comes the method or function under test. Never use a bare class name or a bare function name.
- The description after the comma is a short lowercase phrase. There is no length limit. Keep names concise.
- Every test carries a layer tag: `[u]`, `[i]` or `[pbt]`. Use `[.real]` for a hidden test that uses real game files and runs only on request. Add feature tags such as `[eet_import]` or `[gui]` next to the layer tag. Names are unique.
- `scripts/source-code-checks/check_test_names.py` checks all of this, including that the owner and the member exist in production code. `--self-check` tests the checker. The pre-commit check runs it whenever test sources are staged.
- `scripts/source-code-checks/check_test_sources_listed.py` checks that `yampt.tests.vcxproj` compiles every `.cpp` under `yampt.tests/source`, so a test file that is not listed cannot silently stop running. `check_vcxproj_filters.py` checks that every project's `.vcxproj.filters` lists the same files as its `.vcxproj`. `check_changelog_format.py` checks the format of `CHANGELOG.md`. `check_file_length.py`, `check_function_length.py`, `check_nesting_depth.py`, `check_argument_count.py` and `check_name_length.py` check the numeric limits of `code-style.md` on the added and changed lines of staged C++ files (`scripts/test-runners/run_source_check_tests.py` tests them). Each has a `--self-check`. The pre-commit check runs each one when a file it reads is staged.

## App Integration Tests

`run_dump_state_tests.py` builds synthetic plugins and a test ini in a temp folder. It runs the real `yEditor.exe --dump-state`, asserts specific JSON values and exit codes, and cleans up. Build yEditor first. Options, `--self-check` and how to add a case: `docs/dev/reference/test-details.md`.

The yTranslator cases are Catch2 test cases tagged `[app]` in `yampt.tests`. Each case writes synthetic dictionaries, a test ini and a steps file in a temp folder. It starts the real `yTranslator.exe --dump-state out.json --steps steps.json --settings <ini>` through `app_process` (`yampt.tests/source/app_process.hpp`). It checks the exit code and specific JSON values. A missing `yTranslator.exe` fails the test with a message. The test is never skipped. Every run also checks that the ini and the dictionaries are byte-identical afterwards. yEditor's Python runner stays until its own migration. Details: `docs/dev/reference/test-details.md`.

## Pipeline Integration Tests

Run `scripts\test-runners\run_cli_pipeline_tests.ps1` from the repo root. Make-base tests require the translation engine. Do not assert on `missing_count` or `heuristic_matches`. Real game files give unstable exact values, so the tests verify only that output is produced and basic sanity (total > 0, cells non-empty). Tests that depend on earlier output read from `tests/`. Output layout: `docs/dev/reference/test-details.md`.

## GUI Tests

No widget tests.

- Test everything computable as a logic test: filtering, merge, propagation, validation, status mapping, eligibility rules, byte limits, diffing, row building, and presentation decisions and values (that a control is greyed, that a settings row height is 24). If a computable behavior seems to need a widget, extract it into a non-widget seam. Make the widget a thin, behavior-preserving caller (`engineering-discipline.md` → No Regressions).
- Check widget wiring and rendering (a model change must refresh the live view, a handler must run, colors, geometry) with an end-to-end test on the real window, only where a real risk exists.
- Never test that widgets work (a button fires its slot, a checkbox toggles). That tests Qt.
- `gui-conventions.md` owns the GUI conventions (24px rows, tooltips, padding).
