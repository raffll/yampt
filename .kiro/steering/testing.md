# Testing

Use the lowest layer that can see the behavior. This file is the single home for test rules: layers, when to run what, test-before-fix, never deleting tests, GUI test mechanics, test naming and how to run tests. Other steering and docs files link here instead of restating them.

## Layers

| Layer | Tests | Where | Data |
|---|---|---|---|
| Unit `[u]` | Logic in memory | `yampt.tests` | Inline bytes, no files |
| Component `[i]` | Classes with files: scan, merge, models | `yampt.tests`, `yampt.gui.tests` | Synthetic, in the temp folder |
| App integration | Real `yEditor.exe` via `--dump-state`: settings, load, merge and view together | `scripts\test-runners\run_dump_state_tests.py` | Synthetic, a test ini, the temp folder |
| Pipeline integration | CLI dictionary pipeline | `scripts\test-runners\run_cli_pipeline_tests.ps1` | Real game files, translation engine |
| End to end | Real window and menus, driven by the UI driver | `scripts\yeditor-e2e-tests` (`ui_driver.py`) | Real data or a sandbox, read-only |
| Manual QA | What no test sees: the game, the look | `docs\dev\QA-*.md` | Real data |

## Rules

1. A bug fix starts with a failing test at the lowest layer that can see the bug.
2. Unit, component and app integration tests use only synthetic data, never real game files or the user's `yEditor.ini` / `yTranslator.ini`. Component and app integration tests keep their files in temp folders. Unit tests never touch files. All of them clean up and do not depend on test order.
3. Check specific values. Comparing whole output is only for before/after checks during a refactor, and those files are not committed. The one exception is pipeline integration (real-data runs), which checks only that output exists and basic sanity (see "Pipeline Integration Tests").

## When

- Before a commit: Debug build, unit, component and app integration.
- Before a push: the same in Release.
- Pipeline or UI changes, and before a release: pipeline integration, end to end, manual QA.

## Running Tests

```
x64\<Config>\yampt.tests.exe
x64\<Config>\yampt.gui.tests.exe
python scripts\test-runners\run_dump_state_tests.py [--config Release]
```
Catch2 header-only, self-contained. `<Config>` is `Debug` or `Release`. The first two commands run the unit and component tests, the Python script runs the app integration tests (see "App Integration Tests"). Pipeline integration is run with the script in "Pipeline Integration Tests".

## Test Before Fix

When fixing a bug, always write a failing test FIRST, at the lowest layer that can see the bug, before applying the fix. The test must fail against the current (broken) behavior, then pass after the fix is applied.

This ensures the bug is reproducible and the fix is verified.

This discipline applies to GUI bugs too, but mind where the test belongs. Most "GUI" bugs are really computation bugs — a duplicate or omitted row, a wrong filtered set, a wrong status — and get a FAILING LOGIC test first against the extracted seam, per the "When To Write a GUI Test" section below. Only an irreducibly visual bug (a view that fails to refresh after a model change, a rendering/geometry fault) gets a FAILING GUI test first in `yampt.gui.tests`. Either way: red before the fix, green after, same as any logic bug.

## Don't Delete Tests

Never delete a failing test without explicit user approval. If a test fails, diagnose the root cause and fix either the test data or the code under test. Do not remove the test to make the suite pass.

Never skip or weaken a test to make it pass. If a test fails, diagnose and fix the root cause.

Never remove a test file or test entry from a vcxproj to fix build or linker errors. If a test doesn't compile or link, fix the underlying issue (add missing source files, fix includes, resolve MOC dependencies). Removing tests from the build is never an acceptable fix.

Every clause here applies equally to GUI tests. In particular, the "never remove a test file or test entry from a vcxproj" clause covers the `yampt.gui.tests` vcxproj just as it covers the logic-suite vcxproj: a GUI test that fails to link is fixed by adding the missing source, moc, or include — never by dropping the test from the GUI project. See the "GUI (Widget) Tests" section below.

If a test approach turns out to be fragile or unreliable, report the finding and propose an alternative — do not silently remove or skip the test.

**Deliberate retirement is different from dodging.** The rules above forbid removing a test to make a failure or a build error go away. They do NOT forbid deliberately retiring a test that should never have existed under the testing policy: a test that really exercises Qt rather than our own behavior, or a test whose subject is plain computation that belongs in the logic suite (per "When To Write a GUI Test"). Such a test may be deleted — or, when it covers real behavior, relocated to the logic suite — with explicit user approval, provided net coverage does not drop: a computation test moved to logic keeps its assertions; a Qt-only test that asserts nothing about our code carries no coverage to preserve. The distinction is intent: never delete to hide a problem; deliberately retire only to remove a test that the policy says should not be a GUI test in the first place.

### Synthetic ESM Tests Are Valid

Synthetic ESM tests (hand-crafted binary records) are the correct approach for testing the converter. They test exactly the case we included — no more, no less. Real ESM files also don't cover all edge cases — we have to figure out edge cases ourselves by testing a lot of real plugins and then encoding each discovery as a synthetic test. When a synthetic test fails, fix the test data to match the actual binary format (check sub-record sizes, key formats like zero-padded INDX, null terminators). Do not dismiss synthetic tests as unreliable.

## Testable Design

- A test for every function, at the lowest layer that can see it.
- Every algorithm must be callable from a unit test without instantiating heavy dependencies (no file I/O, no UI, no loaded plugins). Extract pure logic into public static methods on a dedicated class that accept data via parameters and return results. Class methods that need infrastructure (loading files, accessing plugin arrays) are thin wrappers that collect data and delegate to the testable class. (The design rule itself is in `code-style.md` → "Function Design".)
  - This "no UI" constraint scopes the LOGIC tests. Widget wiring and presentation are not logic and are not tested here — they are verified by GUI tests, which deliberately instantiate real widgets offscreen (see "GUI (Widget) Tests" below). This clarifies the boundary; it does not relax the rule above — the logic suite stays UI-free.

## Unit and Component Test Rules

- Unit tests (`[u]` tag) are purely in-memory. They must never create, write, or read files on disk.
- Component tests (`[i]` tag) may read/write temporary files in a temp folder. Clean up after each test.
- Tests that write temp files build their paths with `test_temp::dir()` from `yampt.tests/source/test_temp.hpp`, which gives each test process its own folder (`%TEMP%\yampt-tests-<pid>\`), never `temp_directory_path()` directly.
- Unit tests verify logic only: data structure operations, string manipulation, parsing from in-memory strings, algorithm correctness.
- No comments in test code. No spec references, requirement IDs, property descriptions, or explanatory prose. The test name is the documentation.
- Never skip or weaken a test to make it pass (see "Don't Delete Tests").

## Unit Test Naming Convention

Format: `"class_t::method, description"` or `"namespace::function, description"`

Examples:
- `"chapter_t::insert, new and duplicate keys"`
- `"domain_types::is_fnam, true IDs"`
- `"dict_merger_t::add_record, inserts entry"`
- `"script_parser_t::convert_script, dial keywords"`
- `"file_list_t::classify, edge cases"`
- `"string_utils::trim_cr, no CR present"`
- `"record_conflict::compute_conflict_all, override detected"`
- `"merge_patch_store_t::add, inserts record"`
- `"app_logger_t::add_log, sets error flag"`

Rules:
- Every test name must contain `::` — format is always `owner::member, description`
- First part is the fully-qualified owner using `::` separators — class (`_t` suffix) or namespace
- After `::` comes the method or function name being tested
- Never use just the class name before the comma without `::` — pick the primary method the test exercises
- Never use a bare function name without a class or namespace prefix
- Description after the comma is a short lowercase phrase
- Total test name has no hard length limit — the `.runsettings` uses `--reporter xml` for discovery which handles any length. Keep names concise for readability but don't truncate for tooling.

## App Integration Tests

`scripts/test-runners/run_dump_state_tests.py` (Python, no extra packages) builds synthetic plugins in a temp folder, writes a test `yEditor.ini` (and a `Merged Patch.esp.locks` file where a case needs one), runs the real `x64\<Config>\yEditor.exe --dump-state` and asserts specific values in the JSON (row labels, column values, found flags, the `context` block) and the exit codes. It prints PASS/FAIL per case, exits non-zero on any failure and removes its temp folder. Build yEditor first.

```powershell
python scripts\test-runners\run_dump_state_tests.py [--config Debug|Release] [--case NAME] [--keep] [--self-check]
```

`--self-check` also runs each case with its key expectations deliberately wrong; every case must fail then. Add a case with the `@case` decorator and route at least one expectation through `ctx.exp(...)` so the self-check can break it.

## Pipeline Integration Tests

The pipeline integration tests live in `scripts/test-runners/run_cli_pipeline_tests.ps1` (PowerShell). Run from repo root:

```powershell
.\scripts\test-runners\run_cli_pipeline_tests.ps1
```

Rules:
- All make-base tests require the translation engine. No inactive-heuristic tests.
- Do not assert on `missing_count` or `heuristic_matches` — the logs capture this information. Tests only verify that output is produced and basic sanity (total > 0, cells non-empty). This is a stated exception to "Check specific values" in Rules: these tests run on real game files, where exact values are not stable.
- Tests that depend on previous output (merge, make-with-base) read from `tests/`.

### Output Structure

Output goes to `tests/` relative to the working directory:

```
tests/
├── en/
│   ├── Morrowind_en.json
│   ├── Tribunal_en.json
│   ├── Bloodmoon_en.json
│   └── Morrowind_en_with_base.json
├── pl/
│   ├── Morrowind_en_pl.json
│   ├── Tribunal_en_pl.json
│   ├── Bloodmoon_en_pl.json
│   └── Merged_en_pl.json
├── de/
│   ├── Morrowind_en_de.json
│   └── ...
├── fr/
│   ├── Morrowind_en_fr.json
│   └── ...
└── converted/
    └── *.esp / *.omwaddon
```

## GUI (Widget) Tests

This section is the single authoritative home for how GUI tests work. Other steering files point here for the mechanics rather than restating them.

### When To Write a GUI Test

Default, always, to a logic test. A GUI test is the slowest, heaviest, most brittle category — it drags in `QApplication`, moc, and offscreen rendering — so it is a last resort, written ONLY when the behavior genuinely cannot be observed without constructing a widget. Before reaching for one, first try to make the behavior observable without a widget by extracting the computation into a non-widget seam.

**A GUI test is justified ONLY for the irreducibly visual — two cases:**

- **Signal/slot wiring with no observable seam** — a model change must refresh the live view, or a user action must drive a connected slot, and there is genuinely nothing non-visual to assert (e.g. a stale row that only a constructed, event-driven widget reveals). The computation being correct is not enough; the wire itself is under test and cannot be seen except through the widget.
- **True rendering / visual output** — colors, layout geometry, paint output, pixel-level results. These have no non-visual seam by definition.

Everything else is a logic test. If a behavior is computable it belongs in the `yampt.tests` logic suite, UI-free — including:

- all computation: filtering, merge, propagation, validation, status/intent mapping, eligibility rules (which operation is allowed for which row), byte-limit checks, text diffing, row-building from decoded records;
- presentation *decisions* and *values*, which are computable facts, not visuals: the DECISION that a control should be greyed, a convention VALUE such as a 24px settings-table row height, or the VALUE a `load`/`save` round-trip would persist.

If reaching a computable behavior seems to "need" a widget, that is only because the logic was not extracted. Extract it — a non-Q_OBJECT free function, namespace function, or POD-returning static per `code-style.md` Function Design — make the widget a thin caller of that seam, and test the seam logic-side. Seam extraction is a permitted production change but must be behavior-preserving (No Regressions, in `engineering-discipline.md`): the widget must call the extracted logic and behave identically.

**We do NOT test that widgets work.** Never write a GUI test to confirm a button fires its slot, a checkbox toggles, or a signal reaches a connected slot — Qt guarantees that; asserting it tests Qt, not our code. A GUI test that merely re-checks a computation already covered logic-side is REDUNDANT — never add it.

**The one question:** can I observe this WITHOUT constructing a widget? If yes — even if it takes extracting a seam — it is a logic test. Only if the answer is genuinely no (irreducible live-view wiring, or actual rendering) does it earn a GUI test. When a feature has both a computation and a wire (propagation computes which siblings change AND the table must refresh their rows), split it: the computation is a logic test, and only the irreducible row-refresh wiring may be a GUI test.

Test-Before-Fix applies either way: a wiring/rendering bug gets a FAILING GUI test first; a computation bug gets a FAILING logic test first.

### Mechanics (Authoritative, Stated Once)

- GUI tests run in a separate executable, `yampt.gui.tests`, with its own `vcxproj` in `yampt.sln`. They do NOT fold into the logic executable `yampt.tests` — folding them in would force the logic suite under a GUI `QApplication` and link `Qt6Widgets`, changing tests that currently pass.
- Catch2 is the test runner and the assertion framework. Qt Test (`QTest::...`) is used ONLY as the widget/event driver inside Catch2 `TEST_CASE`s.
- The process constructs exactly one `QApplication` for the whole session, under the `offscreen` QPA platform. `QT_QPA_PLATFORM=offscreen` is set BEFORE `QApplication` is constructed (via `qputenv` in the GUI test `main`), because Qt reads it during construction.
- `Q_OBJECT` widget classes under test are MOC'd in the GUI project following the existing moc `CustomBuild` pattern (one `moc_*.cpp` per header, each compiled to a distinct `ObjectFileName`).
- CI-safe by construction: offscreen, no real display, no visible windows, and the tests never block on a modal `exec()`.

### Discovery

The Catch2 adapter's `FilenameFilter` in `yampt.runsettings` matches both `yampt.tests` and `yampt.gui.tests`, so both executables are discovered.

### Conventions Are Owned Elsewhere

The GUI conventions themselves (24px settings-table rows, tooltips, enable-vs-hide, panel padding) are defined in `gui-conventions.md`, which remains their single source of truth. Do not restate them here. Convention values such as the 24px settings-table row height (a settings `QTableWidget`'s `verticalHeader()->defaultSectionSize() == 24`) are tested at logic level: under "When To Write a GUI Test" the DECISION or VALUE behind a convention (that a row height equals 24, that a control is greyed) is a computable fact tested logic-side; a GUI test is reserved for the irreducibly visual. This section owns only the test mechanics; `gui-conventions.md` owns the conventions themselves.
