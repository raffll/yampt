# Workflow

Working conventions for this project.

## Explaining Code Changes

When explaining a change to actual source code, show a short before/after snippet — at most about 5 lines per side — of just the lines that actually changed, not the whole function or file. Label the two blocks "Before" and "After". Keep the surrounding prose brief; the snippet carries the explanation.

This applies only to real source-code edits. It does not apply to prose, documentation, spec/design documents, steering files, config, or data — describe those in prose as usual.

Skip the snippet even for code when it does not apply: a brand-new file or large new block (there is no "before"), a pure deletion, or a rename/move with no content change. In those cases describe the change in one line instead.

## Committing

### Only Commit When Asked

Never create a commit unless the user explicitly asks. Staging (`git add`) for inspection is fine; committing is not, until requested.

### Respect the Requested Scope

When the user says "commit all", stage and commit the entire working tree in a single commit. Do not try to split it into multiple commits, do not hand-craft partial patches, and do not reorganize staging. Do exactly what was asked.

When the user asks for separate commits by concern, split them — otherwise default to one commit for everything currently changed.

### No Patch Surgery

Never split a single file's changes across commits with `git apply`, hand-written patch hunks, or interactive line staging unless the user explicitly requests that granularity. It is fragile and error-prone. Prefer whole-file staging.

### Submodules

`git add -A` stages submodule directories as gitlinks (mode `160000`). The "adding embedded git repository" advisory is harmless when `.gitmodules` already defines the submodule — verify with `git ls-files --stage <path>` showing mode `160000`, then proceed.

### Commit Message Style

- Short imperative subject line, under 70 characters.
- When one commit spans multiple concerns (because the user asked to commit everything at once), use a brief bulleted body listing each concern.
- Do not skip hooks (`--no-verify`) unless asked.
- Do not amend already-pushed commits. Prefer new commits.
- Never modify git config.

### Line Endings

CRLF/LF warnings from git on Windows (`autocrlf` normalization) are informational, not errors. Do not treat them as failures.

## Never Restore Removed Content

The current on-disk state of a document is always authoritative. If content was present when I read a file earlier but is absent when I read it again, treat it as intentionally removed by the user or another process.

### Rule

- Never re-add, restore, or reinsert content that I saw in an earlier read but that is no longer present in the current version of the document.
- Do not treat a disappearance as an accident to be corrected. Assume it was deliberate.
- This applies to every file type: TODO lists, source code, docs, config, steering files — anything.
- If a removal seems to conflict with the task at hand, ask the user before acting. Never silently restore.

### Why

Files can change between my turns for reasons outside the conversation. Restoring content I remember from a stale read overwrites the user's intent and reintroduces things they meant to delete.

## One Bug or Feature at a Time

Work on one bug or one feature per task, workflow and explanation. Finish it (fix, test, docs, report) before starting the next.

- When a report contains several bugs, split them and handle each separately, with its own test, changelog entry and summary.
- Never mix two fixes in one explanation. Name which one you are talking about.
- Say so when a second issue turns up during the work, and queue it. Do not fix it in the same change unless the user asks.

## No Links

Never create file system links of any kind: no junctions, symbolic links or hard links (`mklink`, `mklink /J`, `mklink /H`, `New-Item -ItemType Junction|SymbolicLink|HardLink`, `os.symlink`, `ln -s`). This applies to every agent, workflow step and script, in the repository, in worktrees and anywhere else.

A link makes a delete follow it into the real folder: removing a worktree that linked `vcpkg_installed` to the main checkout deleted the main checkout's vcpkg packages. If a tool or build step seems to need a link (for example a worktree without `vcpkg_installed`), stop and report the underlying problem instead of working around it with a link.

Before removing a worktree or deleting any folder, check it for links (`Get-ChildItem -Recurse -Force -Attributes ReparsePoint`). If one is found, do not delete; report it.

## File Safety
Files were lost when a script wrote an empty result, rewrote files it should not have touched, or a commit went out without anyone reading the staged diff. These rules apply to every agent, workflow step and script.
- Never write a file from a variable or command output that is empty, and write nothing when the read of the source failed. Check both before the write.
- A bulk replace across files prints each file's old and new line count, writes only the files that changed, and refuses a result that is empty or more than 10 percent shorter than its input, unless the task says so.
- Run every command with `C:\P\yampt` as the working folder. Build paths in scripts and bulk replaces as absolute paths from the repo root, never relative ones. Report any file created outside the repo.
- A script that rewrites tracked files has a `__main__` guard. Import checks never run generators; check syntax with `py -m py_compile`.
- Stage an untracked file that holds work (a new steering file) with `git add -N` or `git add` as soon as its task is approved, so `git diff` shows a later loss.
- A commit step prints `git diff --cached --numstat -M` and `git status --short`, reads every rename that changed content, and stops with a warning when a file is added with 0 lines, a tracked file shrinks to 0, a `.md` file loses many lines the commit message does not explain, or a rename changed content. `scripts/source-code-checks/check_staged_changes.ps1` runs these checks, and the hook `.kiro/hooks/check-staged-changes.json` runs it before `git commit`. Only the user sets `YAMPT_ALLOW_DELETIONS=1` to override it; an agent never does.
- A coder's notes list every changed file with its line count before and after.
- A reviewer compares `git diff --stat` with the task's file list and flags every file outside it.

## Reference Sources

Source code of other Morrowind modding tools is available at `c:\OMEN\Morrowind\sources\`:

- `sources/TES3Merge/` — NullCascade's TES3Merge (C#). Object merge utility for Morrowind.
- `sources/TES3Edit/` — TES3Edit (Delphi/Pascal). Plugin conflict viewer and editor.
- `sources/tes3cmd/` — tes3cmd (Perl). Command-line plugin manipulation tool.

Use these as reference when implementing similar functionality (merge algorithms, conflict detection, record parsing). Read them to understand how existing tools solve the same problems.

## Scripts
Write helper and automation scripts in Python, not PowerShell. Python scripts are portable, easier to read, and can write their own result files instead of relying on console output. Use PowerShell only for one-line shell commands (git, MSBuild invocation, process control) where a script would be overkill. Run Python with the `py` launcher.

Every reusable script goes in the repository's `scripts/` folder (in the subfolder for its purpose), never in `%TEMP%` or ad hoc locations. If you write a script you are likely to run again (build-and-test runs, UI driving, corpus cataloging, data inspection), save it under `scripts/<folder>/` with a usage docstring at the top. Only throwaway one-shot launchers may live in `%TEMP%`, and they should just call a script in `scripts/`.


This repository keeps its helper scripts in `scripts/` (not `tools/`): many scripts and docs
already live there, and yampt has no OpenMW Lua folder to clash with.

Put each script in the subfolder for its purpose, never in `scripts/` itself. Every folder has
exactly one purpose that its name states. No catch-all folders: a script that fits no folder gets
a new folder named for its purpose.

- `app-icons/` — icon generation, called from the project pre-build steps
- `background-runner/` — detached process runner
- `external-build/` — external library builds (CTranslate2)
- `plugin-inspection/` — read-only plugin, corpus and file analysis
- `readme-generator/` — README generation
- `release-packaging/` — version, release packing and publishing
- `sample-plugins/` — test fixture plugin generators
- `saved-plugin-checks/` — checks and comparisons of produced plugins
- `source-code-checks/` — formatting and include checks on the C++ source
- `test-runners/` — test runners (dump-state, integration, debug rebuild and test)
- `translation-model/` — translation model fine-tune and packing
- `yeditor-e2e-tests/` — yEditor end-to-end scenarios, UI Automation driver and its reports, MO2 sandbox, build snapshot

Data files are not scripts: they go in `data/` (fine-tune dictionaries in `data/finetune/`).
Scripts import siblings from their own folder and other folders through `sys.path`, and find
the repo root with `dirname` three times from `__file__` (`scripts/<folder>/<file>`).

### Script naming

C++ file names follow `code-style.md` (File Names: snake_case). Script names follow the same
underscore rule, plus the rules below.

- Folders under `scripts/`: lowercase words joined by hyphens (`plugin-inspection`). One purpose
  per folder, stated by the name. No catch-all folders: a script that fits no folder gets a new folder.
- Script files: lowercase words joined by underscores, for Python and PowerShell alike. No hyphens
  (`format_all_sources.ps1`, not a hyphenated name).
- A script that is run is named verb then object and says what it does: `find_x`, `check_x`,
  `run_x_tests`, `make_x`, `summarize_x`. A library imported by other scripts is named for what it
  is: `x_reader`, `x_driver`, `x_actions` (`plugin_reader.py`, `ui_driver.py`, `yeditor_actions.py`).
- Names are specific. No vague names such as `run_all` or `test`, and no unexplained
  abbreviations. Domain terms (esp, eet, mo2, frmr, npc) are fine.
- Renaming a script updates every import, call, docstring Usage line and doc reference in the same
  change. Verify with `git grep` for the old base name.
