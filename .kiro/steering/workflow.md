# Workflow
Working conventions for this project.
## Explaining Code Changes
When you explain a change to real source code, show a short before/after snippet. Show at most about 5 lines per side. Show only the lines that changed, not the whole function or file. Label the two blocks "Before" and "After". Keep the prose around them brief. The snippet carries the explanation.
This applies only to real source-code edits. It does not apply to prose, documentation, spec/design documents, steering files, config or data. Describe those changes in prose as usual.
Skip the snippet for these code changes too:
- A brand-new file or a large new block (there is no "before").
- A pure deletion.
- A rename or move with no content change.

Describe these in one line instead.
## Committing
### Only Commit When Asked
Never create a commit unless the user explicitly asks. Staging (`git add`) for inspection is fine. Do not commit until the user asks.
### Respect the Requested Scope
When the user says "commit all", stage the entire working tree and commit it in a single commit. Do not split it into several commits. Do not hand-craft partial patches. Do not reorganize staging. Do exactly what was asked.
When the user asks for separate commits by concern, split them. Otherwise, default to one commit for everything currently changed.
### No Patch Surgery
Never split one file's changes across commits. This covers `git apply`, hand-written patch hunks and interactive line staging. The exception is when the user explicitly asks for that granularity. Splitting is fragile and error-prone. Stage whole files.
### Submodules
`git add -A` stages submodule directories as gitlinks (mode `160000`). Git may print the advisory "adding embedded git repository". It is harmless when `.gitmodules` already defines the submodule. Check with `git ls-files --stage <path>`. If it shows mode `160000`, go on.
### Commit Message Style
- Write a short imperative subject line, under 70 characters.
- When one commit covers several concerns (because the user asked to commit everything at once), add a brief bulleted body. List each concern.
- Do not skip hooks (`--no-verify`) unless the user asks.
- Do not amend commits that are already pushed. Prefer new commits.
- Never modify git config.
### Line Endings
On Windows, git prints CRLF/LF warnings (`autocrlf` normalization). They are informational, not errors. Do not treat them as failures.
## Never Restore Removed Content
The current on-disk state of a document is always authoritative. Suppose content was in a file when you first read it, and it is gone when you read it again. Treat it as removed on purpose by the user or another process.
### Rule
- Never re-add, restore or reinsert content that you saw in an earlier read but that is missing from the current version of the document.
- Do not treat a disappearance as an accident to correct. Assume it was deliberate.
- This applies to every file type: TODO lists, source code, docs, config, steering files, anything.
- If a removal seems to conflict with your task, ask the user before you act. Never restore it silently.
### Why
Files can change between your turns for reasons outside the conversation. If you restore content from a stale read, you overwrite the user's intent. You also bring back things the user meant to delete.
## One Bug or Feature at a Time
Work on one bug or one feature per task, workflow and explanation. Finish it (fix, test, docs, report) before you start the next.
- When a report contains several bugs, split them. Handle each one separately, with its own test, changelog entry and summary.
- Never mix two fixes in one explanation. Name which one you are talking about.
- When a second issue turns up during the work, say so and queue it. Do not fix it in the same change unless the user asks.
## No Links
Never create file system links of any kind. That means no junctions, symbolic links or hard links (`mklink`, `mklink /J`, `mklink /H`, `New-Item -ItemType Junction|SymbolicLink|HardLink`, `os.symlink`, `ln -s`). This applies to every agent, workflow step and script. It applies in the repository, in worktrees and anywhere else.
A delete follows a link into the real folder. For example, removing a worktree that linked `vcpkg_installed` to the main checkout deleted the main checkout's vcpkg packages. A tool or build step may seem to need a link (for example, a worktree without `vcpkg_installed`). In that case, stop and report the underlying problem. Do not work around it with a link.
A worktree builds against the main checkout's packages and CTranslate2 build with `/p:VcpkgInstalledDir`, `/p:VcpkgManifestInstall=false` and `/p:CTranslate2BuildDir`. It never uses a link. The command is in `docs/dev/architecture/project-structure.md` → Building in a worktree.
Before you remove a worktree or delete any folder, check it for links (`Get-ChildItem -Recurse -Force -Attributes ReparsePoint`). If you find one, do not delete. Report it.
## File Safety
Files were lost in three ways. A script wrote an empty result. A script rewrote files it should not have touched. A commit went out without anyone reading the staged diff. These rules apply to every agent, workflow step and script.
- Never write a file from a variable or command output that is empty. Write nothing when the read of the source failed. Check both before you write.
- A bulk replace across files prints each file's old and new line count. It writes only the files that changed. It refuses a result that is empty or more than 10 percent shorter than its input, unless the task says otherwise.
- Run every command with the repo root as the working folder. In scripts and bulk replaces, build paths as absolute paths from the repo root (found at run time with `git rev-parse --show-toplevel`), never relative ones. Report any file created outside the repo.
- A script that rewrites tracked files has a `__main__` guard. Import checks never run generators. Check syntax with `py -m py_compile`.
- Stage an untracked file that holds work (a new steering file) with `git add -N` or `git add` as soon as its task is approved. Then `git diff` shows a later loss.
- A commit step prints `git diff --cached --numstat -M` and `git status --short`. It reads every rename that changed content. It stops with a warning in any of these cases:
  - A file is added with 0 lines.
  - A tracked file shrinks to 0.
  - A `.md` file loses many lines that the commit message does not explain.
  - A rename changed content.

  `scripts/source-code-checks/check_staged_changes.ps1` runs these checks. The hook `.kiro/hooks/check-staged-changes.json` runs it before `git commit`. Only the user sets `YAMPT_ALLOW_DELETIONS=1` to override it. An agent never does.
- Mass deletion is valid only for removing large blocks of known-failure or failed-scenario entries. The user sets `YAMPT_ALLOW_DELETIONS=1` for that commit only. For any other file that loses lines, there is no override. Stop and report.
- A coder's notes list every changed file with its line count before and after.
- A reviewer compares `git diff --stat` with the task's file list. The reviewer flags every file outside the list.
## Reference Sources
Source code of other Morrowind modding tools is in the local Morrowind `sources` folder, outside the repo (ask the user where it is):
- `sources/TES3Merge/` — NullCascade's TES3Merge (C#). Object merge utility for Morrowind.
- `sources/TES3Edit/` — TES3Edit (Delphi/Pascal). Plugin conflict viewer and editor.
- `sources/tes3cmd/` — tes3cmd (Perl). Command-line plugin manipulation tool.
Use these as reference when you implement similar functionality (merge algorithms, conflict detection, record parsing). Read them to see how existing tools solve the same problems.
## Scripts
Write helper and automation scripts in Python, not PowerShell. Python scripts are portable and easier to read. They can write their own result files instead of relying on console output. Use PowerShell only for one-line shell commands (git, MSBuild invocation, process control) where a script would be overkill. Run Python with the `py` launcher.
Every reusable script goes in the repository's `scripts/` folder, in the subfolder for its purpose. Never put one in `%TEMP%` or ad hoc locations. Suppose you write a script you are likely to run again (build-and-test runs, UI driving, corpus cataloging, data inspection). Save it under `scripts/<folder>/` with a usage docstring at the top. Only throwaway one-shot launchers may live in `%TEMP%`. They should just call a script in `scripts/`.
Never put a script in `scripts/` itself. Every folder has exactly one purpose, and its name states it (`ls scripts` lists them). No catch-all folders. A script that fits no folder gets a new folder named for its purpose. Data files are not scripts. They go in `data/` (fine-tune dictionaries in `data/finetune/`). Scripts import siblings from their own folder. They import from other folders through `sys.path`. They find the repo root with `dirname` three times from `__file__` (`scripts/<folder>/<file>`).
### Script naming
- Name folders under `scripts/` with lowercase words joined by hyphens. Each folder has one purpose (`plugin-inspection`).
- Name script files with lowercase words joined by underscores, for Python and PowerShell alike. Use no hyphens (`format_all_sources.ps1`). C++ file names follow `code-style.md`.
- Name a script that is run with a verb, then an object. The name says what the script does (`find_x`, `check_x`, `run_x_tests`, `make_x`, `summarize_x`). Name a library that other scripts import for what it is (`plugin_reader.py`, `ui_driver.py`, `yeditor_actions.py`).
- Make names specific. Do not use `run_all` or `test`. Do not use unexplained abbreviations. Domain terms (esp, eet, mo2, frmr, npc) are fine.
- When you rename a script, update every import, call, docstring Usage line and doc reference in the same change. Verify with `git grep` for the old base name.
