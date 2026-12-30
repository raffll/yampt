# Lanes

This file applies when you work in a lane. A lane is a workflow that runs in its own worktree under `.worktrees\<lane>` in the repo root (the main checkout) on branch `lane/<lane>`. Outside a lane, ignore this file. The lane's brief and its decisions file (named in the brief) override the TODO text and earlier review findings.

## Worktree

- Create the worktree with `git worktree add .worktrees\<lane> -b lane/<lane> work-editor`. Then run `git submodule update --init external/CTranslate2` in the worktree.
- Build with the MSBuild properties in `docs/dev/architecture/project-structure.md` → Building in a worktree. Never create a link (`workflow.md` → No Links). Never run `vcpkg install`.
- Run tests from the worktree's own `x64\<Config>\` output. `run_dump_state_tests.py` uses the worktree's `yEditor.exe`.
- Edit only inside your own worktree. Never write into the main checkout (the repo root that holds `.worktrees\`). The only exceptions are `.agents\` and the git commands of the landing step.

## Per Item

1. Write a failing test first, at the lowest layer that sees the problem. Then write the fix. Then update the docs per `documentation.md`. Then remove the TODO entry.
2. Build Debug and Release in the worktree. In both configurations, run the full worktree `x64\<Config>\yampt.tests.exe` with no tag filter (use the full path of the worktree's exe, built at run time, not the main checkout's). In both, also run `run_dump_state_tests.py` from the worktree. Both runs must report 0 failed. Compare the listed and run case counts. `check_test_names.py`, `check_test_sources_listed.py`, `check_vcxproj_filters.py` and `check_changelog_format.py` must pass.
3. Commit in the lane branch. The lane task authorizes commits there. `check_staged_changes.ps1` must pass. Never set `YAMPT_ALLOW_DELETIONS`. Never use `--no-verify`.
4. Review. Do all testing before landing, on the lane branch.
   - Review only the current diff. List problems that existed before the diff separately, as pre-existing. Mark each finding as blocking or not blocking, with its location and evidence.
   - The reviewer re-runs the tests itself and does not rely on the coder's report. Report a check that did not run as not verified, never as passed. Read the failing test's message before you call a failure a regression.

## Landing

The orchestrator lands lanes. A lane never merges into work-editor, never pushes, and never removes its worktree.

- A lane's last step for an item is "ready to land". It is reached when the item's commits are on `lane/<lane>`, the Per Item tests passed on that commit, and the review approved it. Report it with `send_message` (the branch, the ready commit sha, the test counts) and end the step.
- Never rebase a lane branch. Never merge work-editor into a lane branch. A lane with more items does not wait. It continues on its own branch, and the orchestrator lands only the reported ready sha.

The orchestrator handles one landing at a time, in the main checkout (the repo root). The checkout must be clean and on work-editor.

1. Run `git merge --no-edit <ready sha>`. This is a fast-forward when work-editor has not moved. Otherwise it creates one merge commit.
2. For conflicts in `CHANGELOG.md`, `TODO.md` or docs, and for adjacent added lines in `.vcxproj` / `.vcxproj.filters`, keep both sides so that no text is lost. Then commit. For any other conflict, run `git merge --abort`, then send it back to the lane or ask the user.
3. Push origin work-editor and tell the lane.
4. Do not build or test after the merge. Verify work-editor separately, only when the user asks.

## End of Lane

The orchestrator removes the worktree after the lane's last landing. First check for links with `Get-ChildItem -Recurse -Force -Attributes ReparsePoint`. If any exist, stop and report. Then run `git worktree remove --force .worktrees\<lane>` and `git branch -d lane/<lane>`.

## Long Commands and Waiting

Every tool call costs tokens, so check a running job at most once a minute. A shell call may run up to 30 minutes. A call that reaches its timeout is killed together with its command.

- Start every build, test suite or check with `py scripts\background-runner\run_detached.py --tag <lane>_<step> -- <cmd>`. This way the job survives a killed call.
- Then wait with one call per minute. Each call runs `Start-Sleep -Seconds 60` and then checks `%TEMP%\<tag>.done.json`. When that file exists, print the result and the log tail. Repeat until the file exists. Never check more often than once a minute.
- Run short commands (git, file reads, quick scripts) directly.
- Never use a web request or `Start-Process` with a URL as a way to wait. It opens browser windows on the user's desktop. Make no network calls unless the task needs them.

## Limits

- Merge bugs need the user's insight. Never fix a merge bug or change merge behavior, even when a test, the truth table or a review shows the bug. The only exception is when the lane's decisions file records the user's approval. Otherwise report the bug (case, evidence, proposed fix) and continue.
- Known-failure entries for the merge test matrix need the user's approval, grouped per bug. Propose them with the case list and evidence, then wait.
- Test-suite lanes (matrix, test tooling) change only tests, test helpers, test projects, scripts and docs. If a test needs a production-code change, stop and ask.
- Never run end-to-end tests that drive the real window. Write them where an item needs them, and run only `run_e2e_tests.py --self-check`. The full run happens once, after all fixes, with the user's OK.
- Never touch the user's real `yEditor.ini` / `yTranslator.ini`. Never use real API keys.
- If a running yEditor or yTranslator blocks a link step, ask the user. Do not kill it.
- If a decision is not written in the TODO entry, the brief or the decisions file, ask with `send_message` severity `warning`. Never guess.
