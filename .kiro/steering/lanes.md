# Lanes

Applies when working in a lane: a workflow that runs in its own worktree under `C:\OMEN\Morrowind\yampt\.worktrees\<lane>` on branch `lane/<lane>`. Outside a lane, ignore this file. The lane's brief and its decisions file (named in the brief) override the TODO text and earlier review findings.

## Worktree

- Create: `git -C C:\OMEN\Morrowind\yampt worktree add C:\OMEN\Morrowind\yampt\.worktrees\<lane> -b lane/<lane> work-editor`, then `git submodule update --init external/CTranslate2` in the worktree.
- Build with the MSBuild properties in `docs/dev/architecture/project-structure.md` → Building in a worktree. Never create a link (`workflow.md` → No Links) and never run `vcpkg install`.
- Run tests from the worktree's own `x64\<Config>\` output; `run_dump_state_tests.py` uses the worktree's `yEditor.exe`.
- Edit only inside your own worktree. Never write into the main checkout `C:\OMEN\Morrowind\yampt\` outside `.agents\` and the git commands of the landing step.

## Per Item

1. Failing test first at the lowest layer that sees it, then the fix, then docs per `documentation.md`, then remove the TODO entry.
2. Debug build; the full `yampt.tests.exe` with no tag filter and `run_dump_state_tests.py`, 0 failed; compare the listed and run case counts. `check_test_names.py` passes.
3. Commit in the lane branch. The lane task authorizes commits there. `check_staged_changes.ps1` must pass; never set `YAMPT_ALLOW_DELETIONS`, never `--no-verify`.

## Landing

Only one lane lands at a time, so a fast-forward never fails and the suites run once per landing.

- Take the lock before the rebase: `New-Item -ItemType File -Path C:\OMEN\Morrowind\yampt\.agents\tasks\landing.lock -Value "<lane> <ISO time>"`. It fails when the file exists: another lane is landing. Wait (poll `Test-Path` with one `Start-Sleep -Seconds 60` per call) and retry. Never delete or overwrite another lane's lock; if it is older than 3 hours, ask with `send_message` severity `warning`.
- Release the lock after the push, and also when you stop the landing for a conflict, a failure or a question: `Remove-Item -LiteralPath C:\OMEN\Morrowind\yampt\.agents\tasks\landing.lock` (only when it holds your lane name).

1. `git -C <worktree> rebase work-editor`.
2. Conflicts in `CHANGELOG.md`, `TODO.md` or docs (`docs/**/*.md`, README, manuals) where both sides add separate entries or sections: keep both, no text lost (CHANGELOG entries in tag order within the right section), and mention it in the landing note. Any other conflict: stop and report with `send_message` severity `warning`.
3. After the rebase, rebuild Debug and rerun the suites. Before the lane's final landing, also build Release and run the suites in Release.
4. `git -C C:\OMEN\Morrowind\yampt merge --ff-only lane/<lane>`, then `git -C C:\OMEN\Morrowind\yampt push origin work-editor`, then release the lock. If the fast-forward still fails, someone moved work-editor without the lock: release the lock and report with `send_message` severity `warning`.

## End of Lane

Check the worktree for links (`Get-ChildItem -Recurse -Force -Attributes ReparsePoint`). If any is found, stop and report; do not delete. Otherwise `git -C C:\OMEN\Morrowind\yampt worktree remove --force .worktrees\<lane>` and `git -C C:\OMEN\Morrowind\yampt branch -d lane/<lane>`.

## Long Commands and Waiting

- Console calls over about 15 seconds are cut off. Run long commands with `py C:\OMEN\Morrowind\yampt\scripts\background-runner\run_detached.py --tag <lane>_<step> -- <cmd>` and read `%TEMP%\<tag>.log` and `%TEMP%\<tag>.done.json`.
- To wait, poll `.done.json` with short commands (`Test-Path`, or one `Start-Sleep -Seconds 10` per call).
- Never use a web request or `Start-Process` with a URL as a way to wait: it opens browser windows on the user's desktop. No network calls unless the task needs them.

## Limits

- Merge bugs need the user's insight: never fix a merge bug or change merge behavior, even when a test, the truth table or a review shows it, unless the lane's decisions file records the user's approval. Report it (case, evidence, proposed fix) and continue.
- Known-failure entries for the merge test matrix need the user's approval, grouped per bug: propose them with the case list and evidence, then wait.
- Test-suite lanes (matrix, test tooling) change only tests, test helpers, test projects, scripts and docs. If a test needs a production-code change, stop and ask.
- Never run end-to-end tests that drive the real window. Write them where an item needs them and run only `run_e2e_tests.py --self-check`; the full run happens once after all fixes, with the user's OK.
- Never touch the user's real `yEditor.ini` / `yTranslator.ini`; never use real API keys.
- If a running yEditor or yTranslator blocks a link step, ask instead of killing it.
- A decision not written in the TODO entry, the brief or the decisions file: ask with `send_message` severity `warning`; never guess.
