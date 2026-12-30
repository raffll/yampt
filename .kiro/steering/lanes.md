# Lanes

Applies when working in a lane: a workflow that runs in its own worktree under `C:\OMEN\Morrowind\yampt\.worktrees\<lane>` on branch `lane/<lane>`. Outside a lane, ignore this file. The lane's brief and its decisions file (named in the brief) override the TODO text and earlier review findings.

## Worktree

- Create: `git -C C:\OMEN\Morrowind\yampt worktree add C:\OMEN\Morrowind\yampt\.worktrees\<lane> -b lane/<lane> work-editor`, then `git submodule update --init external/CTranslate2` in the worktree.
- Build with the MSBuild properties in `docs/dev/architecture/project-structure.md` → Building in a worktree. Never create a link (`workflow.md` → No Links) and never run `vcpkg install`.
- Run tests from the worktree's own `x64\<Config>\` output; `run_dump_state_tests.py` uses the worktree's `yEditor.exe`.
- Edit only inside your own worktree. Never write into the main checkout `C:\OMEN\Morrowind\yampt\` outside `.agents\` and the git commands of the landing step.

## Per Item

1. Failing test first at the lowest layer that sees it, then the fix, then docs per `documentation.md`, then remove the TODO entry.
2. Debug and Release builds in the worktree; in both, the full worktree `x64\<Config>\yampt.tests.exe` with no tag filter (absolute path) and `run_dump_state_tests.py` run from the worktree, 0 failed; compare the listed and run case counts. `check_test_names.py`, `check_test_sources_listed.py`, `check_vcxproj_filters.py`, `check_changelog_format.py` pass.
3. Commit in the lane branch. The lane task authorizes commits there. `check_staged_changes.ps1` must pass; never set `YAMPT_ALLOW_DELETIONS`, never `--no-verify`.
4. Review. All testing happens before landing, on the lane branch.
   - Review only the current diff. List problems that existed before it separately as pre-existing. Mark each finding blocking or not blocking, with location and evidence.
   - The reviewer re-runs the tests itself and does not rely on the coder's report. A check that did not run is reported as not verified, never as passed. Read the failing test's message before calling a failure a regression.

## Landing

The orchestrator lands lanes; a lane never merges into work-editor, pushes, or removes its worktree.

- A lane's last step for an item is "ready to land": the item's commits are on `lane/<lane>`, the Per Item tests passed on that commit, and the review approved it. Report it with `send_message` (the branch, the ready commit sha, the test counts) and end the step.
- Never rebase a lane branch and never merge work-editor into it. A lane with more items does not wait: it continues on its own branch, and the orchestrator lands only the reported ready sha.

The orchestrator, one landing at a time, in the main checkout `C:\OMEN\Morrowind\yampt` (clean, on work-editor):

1. `git merge --no-edit <ready sha>` (a fast-forward when work-editor has not moved, otherwise one merge commit).
2. Conflicts in `CHANGELOG.md`, `TODO.md` or docs, and adjacent added lines in `.vcxproj` / `.vcxproj.filters`: keep both sides, no text lost, then commit. Any other conflict: `git merge --abort` and send it back to the lane or ask the user.
3. Push origin work-editor and tell the lane.
4. No build or test after the merge; work-editor is verified separately, only when the user asks.

## End of Lane

The orchestrator removes the worktree after the lane's last landing: check for links (`Get-ChildItem -Recurse -Force -Attributes ReparsePoint`; if any, stop and report), then `git worktree remove --force .worktrees\<lane>` and `git branch -d lane/<lane>`.

## Long Commands and Waiting

Every tool call costs tokens: check a running job at most once a minute. A shell call may run up to 30 minutes; a call that reaches its timeout is killed together with its command.

- Start every build, test suite or check with `py C:\OMEN\Morrowind\yampt\scripts\background-runner\run_detached.py --tag <lane>_<step> -- <cmd>`, so it survives a killed call.
- Then wait with one call per minute: each call runs `Start-Sleep -Seconds 60` and then checks `%TEMP%\<tag>.done.json` (print the result and the log tail when it exists). Repeat until it exists; never check more often than once a minute.
- Short commands (git, file reads, quick scripts) run directly.
- Never use a web request or `Start-Process` with a URL as a way to wait: it opens browser windows on the user's desktop. No network calls unless the task needs them.

## Limits

- Merge bugs need the user's insight: never fix a merge bug or change merge behavior, even when a test, the truth table or a review shows it, unless the lane's decisions file records the user's approval. Report it (case, evidence, proposed fix) and continue.
- Known-failure entries for the merge test matrix need the user's approval, grouped per bug: propose them with the case list and evidence, then wait.
- Test-suite lanes (matrix, test tooling) change only tests, test helpers, test projects, scripts and docs. If a test needs a production-code change, stop and ask.
- Never run end-to-end tests that drive the real window. Write them where an item needs them and run only `run_e2e_tests.py --self-check`; the full run happens once after all fixes, with the user's OK.
- Never touch the user's real `yEditor.ini` / `yTranslator.ini`; never use real API keys.
- If a running yEditor or yTranslator blocks a link step, ask instead of killing it.
- A decision not written in the TODO entry, the brief or the decisions file: ask with `send_message` severity `warning`; never guess.
