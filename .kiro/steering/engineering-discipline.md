# Engineering Discipline

Test rules (test-before-fix, never delete tests, synthetic ESM tests, GUI tests) are in `testing.md`.

## No Fallbacks, No Generic Paths

Never add a fallback branch or a generic catch-all path. Handle every case explicitly by name, type or schema. A fallback hides a real mismatch and breaks a different case that relied on the exact behavior (a same-index schema fallback broke the NPC autocalc case; a whole-value byte merge dropped per-field merges).

- No "if the specific lookup fails, use something close" logic (same-index field, nearest size, first match, whole-value byte guess, default schema).
- No generic branch for "no rule matched". If nothing matches, the data or schema is wrong: fix it so the specific path matches.
- When a lookup can miss, make the name, type or size correct at the source (schema tables, record definitions); do not soften the lookup.
- If a case is genuinely distinct, add an explicit, named branch. If a value cannot be resolved, report it loudly (`[error]` or an explicit error marker), never substitute a guess.
- Never add a branch to production code that exists only so a test can bypass the real path. Tests reach the real path through injected data or a documented command-line option.

## No Regressions

Existing working behavior must keep working. A change may add new behavior or fix a genuine bug; it must never make something that worked stop working or silently work differently. (A consolidation refactor that folded the five list-merge mechanisms ENAM, FACT, ARMO, NPCO and NPCS into one keyed model broke all of them and was reverted. Do not reattempt it.)

- Do not change a working code path to clean up, unify or refactor when that alters behavior that has passing tests or known-correct output. Do not replace a working mechanism with a more general one unless it is proven behavior-identical first. No broad rewrites of working features for a non-functional goal.
- Prefer additive, isolated changes over editing shared working code (adding FRMR merge where CELL currently drops it regresses nothing).
- Treat existing tests and output as a contract. If you cannot show a change is behavior-preserving, do not make it, or gate it behind the smallest possible surface and keep every existing mechanism intact. When in doubt, ask.
- Before changing code that has no test, write tests that pin its current output at the lowest layer that sees it and run them green first. Refactor only afterwards.
- When new code replaces old code, delete the old code, its tests and its table or doc entries in the same change. Dead code stays only with the user's approval.
- Rebuilding instead of patching is allowed only for code written in the current task and not yet committed. A working, committed mechanism is never scrapped and rewritten; follow the rest of this section.

## Errors and Input

Mods are untrusted binary input and web providers return untrusted JSON. A swallowed parse error becomes a merge bug.

- Never swallow an exception: log it with `[error]` or propagate it. A catch covers one responsibility and sits where the error can be handled or reported, never around a whole function.
- Check the result of every call that can fail (Win32, file, parse, network).
- Validate the length and bounds of plugin and web data before use.

## Table-Driven Behavior

How a record or sub-record is decoded, merged, keyed, excluded or labeled is driven by declarative decision tables and schemas, never by inline type checks. One authoritative table per concern; code reads the table.

- No record-type or sub-type string literal comparisons in logic. Branch on a field of the behavior table.
- No ad hoc exclusions. Exclusions are a table flag, a schema entry or the user-facing ignore list. If no table can express one, add a typed field to the right table first.
- Do not duplicate a decision (a table field plus a parallel `if` chain). Adding a type or changing behavior is a table edit; extend the schema first if it cannot express it.
- Tables use enums and typed flags, not magic strings or ints.
- UI eligibility (copy, lock, remove, exclude) is `record-type policy AND row-shape capability`, both from tables, never an inline check in a menu builder.

Table inventory, field names and the two-layer eligibility mechanics: `docs/dev/reference/decision-tables.md`. Read it before touching decode, merge or eligibility. Inline checks that predate this rule are tracked in `TODO.md` "Tech Debt"; do not copy them and do not add new ones.

## Debug Logging

Keep `[debug]` diagnostics in the code, gated; never delete them to clean up before a commit, and never leave an always-on `[debug]` line.

- Every `[debug]` line goes through the shared logger's gated path (`app_logger_t::add_log(entry, true)`), which emits only when the global debug flag is on. The flag defaults to off; `--debug` turns it on in yEditor and yTranslator.
- A class that logs through a plain callback routes `[debug]` lines through the gated path or checks the debug flag first.
- Debug lines are developer-facing English: the localization and docs rules do not apply to them. GUI-test diagnostics follow the same gated rule.
