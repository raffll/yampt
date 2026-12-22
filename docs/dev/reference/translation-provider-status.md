# Translation Provider Status

Current behavior and status of every web translation provider and every local model, from the live translation test suite (`docs/dev/reference/test-details.md` -> Live Translation Test Suite). This file is permanent and tracked.

After each live run (not `--dry-run`, not `--list`) `scripts/test-runners/run_translation_provider_tests.py` replaces only the row of the target it ran and leaves every other row and the Known behavior text as they are. A target with no row gets one. A run that is skipped (no key, no model) sends nothing and updates only the Key and Models columns. The runner writes no key, no error body that holds a key and no local path. `--self-check` fails when an enumerated target has no row or a provider has no Known behavior section below.

Columns: Key variable is the environment variable the suite reads (`none` when the provider needs no key); Key is whether the main checkout's `.env` holds a value for it; Last live run is the date of the last run that sent requests; Result is `PASSED`, `FAILED`, `SKIPPED`, `NOT RUN` (never run live) or `PASSED WITH ISSUES` (set only by the user: the run failed checks that the user accepted as the provider's known limitation, listed under Known behavior; the runner never writes it).

| Target               | Key variable      | Key        | Models                                               | Last live run | Result             | Behavior summary                                                                                                                                                             |
|----------------------|-------------------|------------|------------------------------------------------------|---------------|--------------------|------------------------------------------------------------------------------------------------------------------------------------------------------------------------------|
| provider chatgpt     | YAMPT_KEY_CHATGPT | present    | gpt-6-luna, gpt-6.2-sol, gpt-6.3-astra               | 2026-12-22    | FAILED             | 19 of 25 assertions failed, on every model and all 10 Morrowind strings; request failed: Host requires authentication (HTTP 401, key rejected)                               |
| provider claude      | YAMPT_KEY_CLAUDE  | missing    | claude-haiku-5-5, claude-sonnet-5-5, claude-opus-5-5 | never         | NOT RUN            | first run 2026-12-22 skipped: YAMPT_KEY_CLAUDE not set                                                                                                                       |
| provider deepl       | YAMPT_KEY_DEEPL   | present    | none                                                 | 2026-12-22    | PASSED WITH ISSUES | 15 of 17 checks pass; failed: morrowind strings (passed=15, failed=2); placeholder lost: @comberry brandy#; placeholder lost: @Tribunal Temple# (DeepL limitation)           |
| provider google      | YAMPT_KEY_GOOGLE  | missing    | none                                                 | never         | NOT RUN            | first run 2026-12-22 skipped: YAMPT_KEY_GOOGLE not set                                                                                                                       |
| provider google_free | none              | not needed | none                                                 | 2026-12-22    | FAILED             | failed: translate, morrowind strings (passed=1, failed=13); request failed: Google Free is rate-limited or blocked from this network, for example a VPN (failed on two runs) |

## Known behavior

### chatgpt

Last run (2026-12-22): every request, including the 3 models gpt-6-luna, gpt-6.2-sol and gpt-6.3-astra and the 10 Morrowind strings, failed with HTTP 401 `Host requires authentication`. The key in `.env` was rejected. Re-run after the key is replaced. A billing error would be a different message and means the user tops up credit.

### claude

Not run live yet. The run of 2026-12-22 was skipped because `YAMPT_KEY_CLAUDE` is not in `.env`. Models listed: claude-haiku-5-5, claude-sonnet-5-5, claude-opus-5-5.

### deepl

Ran on 2026-12-22. 15 of 17 checks passed. 2 of the 10 Morrowind strings lost their `@...#` markers in the German reply (`@comberry brandy#`, `@Tribunal Temple#`). DeepL may drop `@...#` markers; this is a DeepL limitation (user decision, also in `known-issues.md` -> Known Limitations). The rest of the strings keep their markers and the `%PCName` placeholders. The user accepted this run as PASSED WITH ISSUES (2026-12-22): the marker loss is DeepL's limitation, not a yampt failure. Do not run the DeepL live test again until the user asks.

### google

Not run live yet. The run of 2026-12-22 was skipped because `YAMPT_KEY_GOOGLE` is not in `.env`.

### google_free

Needs no key. Failed on two runs on 2026-12-22 with `Google Free is rate-limited or blocked from this network`: 13 of 14 assertions failed. Probably the VPN or a rate limit of the service. Re-run with the VPN off before drawing any conclusion about the provider.

### local models

No local model is installed in `x64\Debug\models`, so no model row exists yet. A model folder gets its row on its first live run.
