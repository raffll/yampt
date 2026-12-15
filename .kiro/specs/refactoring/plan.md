# Refactoring plan

Status: draft for review. Nothing here is implemented.

Source: the Refactoring section of TODO.md and `.kiro/docs/architecture/c4-diagrams.md`. Every step is internal: no
user-visible change, so nothing goes in the CHANGELOG, README or manuals (documentation.md). Each step is one commit
series that leaves the build green.

## Rules for every step

1. Behavior stays the same. A step that finds a real bug stops, records it in TODO.md and asks before fixing it.
2. Tests first: before moving code, add tests that pin the current behavior of the code being moved, run them green,
   then move.
3. Gate before commit: Debug and Release build with 0 errors, `yampt.tests` and `yampt.gui.tests` pass in both, and for
   yEditor steps the `--dump-state` output of a fixed set of records is identical before and after (see "Dump baseline").
4. One step at a time, each reviewed before the next starts.

## Dump baseline (yEditor)

Before step 2, write a script that builds synthetic plugins (the kinds the tests already use: NPC flags, armor parts,
cells with references, exclusions, locks) and runs `yEditor --dump-state` with a fixed `--settings` file. Store the
JSON as the baseline. Every yEditor step reruns it and compares. yTranslator has no dump yet (see step 5).

## Order and why

| # | Step | App | Size | Why this position |
|---|---|---|---|---|
| 1 | Glossary updates in one place | yTranslator | Small | The duplicated update already caused a regression; smallest change with a real payoff |
| 2 | yEditor settings read once | yEditor | Medium | Keeps the app and `--dump-state` from drifting; needed by step 3 |
| 3 | Split merge_controller_t | yEditor | Medium | The merged patch location work lands in the save target part; do it before that TODO |
| 4 | Decide what leaves plugin_scan_t | core | Decision, then medium | Large blast radius; inventory first, move only what step 3 needs |
| 5 | main_window_t presenters | yTranslator | Large | Biggest change; wait for the yTranslator state dump so there is a before/after check |

## Step 1. Glossary updates in one place (yTranslator)

Current state (read from the code):
- Single-entry updates: `commit_orchestrator::execute` (commit of typed text), `shortcuts_controller_t::apply_row_result`
  (copy original, set status, reset), and the table edit handler in `main_window_setup.cpp` (line ~708). Each calls
  `glossary_t::update_term` itself.
- Full rebuild: `main_window_t::rebuild_annotations` calls `glossary_t::rebuild`; it runs on document switch, from
  `sidebar_controller_t` (6 places) and from `dict_operations_controller_t`.
- Not yet checked: whether propagated rows in `commit_orchestrator` (same text in other entries) and
  Import Against Source Plugin update the glossary. Check this first; if they do not, it is a bug and is recorded, not
  fixed in this step.

Options:
- A. The dictionary document reports every entry change (type, key, old text, new text, status) to one listener, and
  the glossary listener is the only code that calls `update_term`. Callers cannot forget it.
- B. One function, for example `entry_change::apply(document, change, glossary)`, that every caller uses.

Recommendation: A, because a new edit path gets the update without knowing about the glossary.

Tests to add first: for each path above (commit, copy original, F9, F10, set untranslated, table edit, propagation,
document switch), one test that checks the glossary terms afterwards.

## Step 2. yEditor settings read once

Current state: `settings_store_t` is read directly by `plugin_workspace_view_t` (16 reads), `view_context_menu_t` (9),
`merge_controller_t` (7), `editor_window_t` (6) and the settings dialog. Merge exclusions are pushed into the navigation
tree and the record view separately (`apply_merge_excludes`).

Plan:
- Add an `editor_settings_t` value: codepage, merge exclusion rules, fixes, output folders, view options
  (hide duplicates, strikeout, placeholders), conflict display scope.
- The workspace builds it from `settings_store_t` at start, after the settings dialog and after a context menu writes a
  rule, then hands it to the navigation model, the record model and the merge controller in one call.
- The context menu and settings pages keep writing `settings_store_t`; only reading moves.
- `state_dump` uses the same builder, so there is one path.

Tests to add first: building `editor_settings_t` from a test ini; that the navigation and record models get the same
exclusions after a rule change.

## Step 3. Split merge_controller_t (yEditor, 1,090 lines)

Current responsibilities: merge config and run, locks (load, save, reapply, capture, toggle, sync, path), save target
(output folder, output path, master list, copy sources, save as new or loaded), copy and remove actions, active plugin,
regenerate question.

Plan, in this order:
- `merge_locks_t`: `load`, `save`, `reapply`, `capture_locked_content`, `toggle`, `path`. Pure enough to test with a
  `plugin_scan_t` and a temp file.
- `save_target_t`: `output_directory`, `output_path`, `master_list`, copy sources, `save`. The merged patch location
  rules (TODO.md, last section) are then implemented here.
- `merge_controller_t` keeps: create merged patch, copy and remove actions, active plugin, and calls the two classes.

Tests to add first: locks round trip (save, load, reapply on a changed merge); the current save target for each row of
the "Current behavior" table in TODO.md.

## Step 4. What leaves plugin_scan_t (core, 962 lines)

Current responsibilities: loaded plugins and their master lists, conflict entries and conflict computation, the active
plugin store, locks, FRMR identity resolution, ignored conflict sub-records.

Plan: write an inventory of every caller of the active store and lock methods first. Candidates to move: the active
store and the locks into one "active plugin" object. Only move what step 3 needs; everything else stays. This step
starts with a decision, reviewed before any code moves.

## Step 5. main_window_t presenters (yTranslator, about 2,200 lines)

Precondition: the yTranslator state dump (TODO.md, Testability) exists, so each move can be checked by comparing
snapshots of all panels before and after.

Plan, one presenter per commit series:
- Record panels: editor, annotations, validation, history, book preview, highlights (extends
  `record_display_controller_t`).
- Table and filters: table, search, type and status filters, counts.
- Sidebar: already mostly in `sidebar_controller_t`; move the remaining wiring.
- Auto Translate tab and translation requests.
`main_window_t` ends up building the presenters and connecting them.

## Open questions

1. Step 1: option A (document reports changes) or B (one function every caller uses)?
2. Should step 5 wait for the yTranslator state dump, or start earlier with tests only?
3. Is the order above right, or should something move up (for example step 3, to unblock the merged patch location
   work sooner)?
