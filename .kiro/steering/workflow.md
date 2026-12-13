# Workflow

Project additions to the global workflow rules.

## One Bug or Feature at a Time

Work on one bug or one feature per task, workflow and explanation. Finish it (fix, test, docs, report) before starting the next.

- When a report contains several bugs, split them and handle each separately, with its own test, changelog entry and summary.
- Never mix two fixes in one explanation. Name which one you are talking about.
- Say so when a second issue turns up during the work, and queue it. Do not fix it in the same change unless the user asks.

## Reference Sources

Source code of other Morrowind modding tools is available at `c:\OMEN\Morrowind\sources\`:

- `sources/TES3Merge/` — NullCascade's TES3Merge (C#). Object merge utility for Morrowind.
- `sources/TES3Edit/` — TES3Edit (Delphi/Pascal). Plugin conflict viewer and editor.
- `sources/tes3cmd/` — tes3cmd (Perl). Command-line plugin manipulation tool.

Use these as reference when implementing similar functionality (merge algorithms, conflict detection, record parsing). Read them to understand how existing tools solve the same problems.

## Scripts

This repository keeps its helper scripts in `scripts/` (not `tools/`): many scripts and docs
already live there, and yampt has no OpenMW Lua folder to clash with.

Put each script in the subfolder for its purpose, never in `scripts/` itself:

- `analysis/` — read-only plugin, corpus and file analysis
- `build/` — build, test runs, formatting, version and icons
- `e2e/` — yEditor end-to-end scenarios
- `model/` — translation model build, fine-tune and packing
- `release/` — release packing, publishing, README writer
- `ui/` — UI Automation driver and its reports

Data files are not scripts: they go in `data/` (fine-tune dictionaries in `data/finetune/`).
Scripts import siblings from their own folder and other groups through `sys.path`, and find
the repo root two folders up.
