# Engineering Discipline
Test rules are in `testing.md`. They cover test-before-fix, never deleting tests, synthetic ESM tests and GUI tests.
## No Fallbacks, No Generic Paths
Never add a fallback branch or a generic catch-all path. Handle every case explicitly by name, type or schema. A fallback hides a real mismatch. It also breaks another case that relied on the exact behavior. Two examples: a same-index schema fallback broke the NPC autocalc case, and a whole-value byte merge dropped per-field merges.
- Do not write "if the specific lookup fails, use something close" logic. Examples: same-index field, nearest size, first match, whole-value byte guess, default schema.
- Do not add a generic branch for "no rule matched". If nothing matches, the data or schema is wrong. Fix it so the specific path matches.
- When a lookup can miss, make the name, type or size correct at the source (schema tables, record definitions). Do not soften the lookup.
- If a case is genuinely distinct, add an explicit, named branch. If a value cannot be resolved, report it loudly with `[error]` or an explicit error marker. Never substitute a guess.
- Never add a branch to production code only so a test can bypass the real path. Tests reach the real path through injected data or a documented command-line option.
## No Regressions
Existing working behavior must keep working. A change may add new behavior or fix a genuine bug. It must never make something that worked stop working or silently work differently. A consolidation refactor folded the five list-merge mechanisms ENAM, FACT, ARMO, NPCO and NPCS into one keyed model. It broke all five and was reverted. Do not try it again.
- Do not change a working code path to clean up, unify or refactor it if that alters behavior with passing tests or known-correct output. Do not replace a working mechanism with a more general one unless you first prove the two behave identically. Do not broadly rewrite working features for a non-functional goal.
- Prefer additive, isolated changes over edits to shared working code. For example, adding FRMR merge where CELL currently drops it regresses nothing.
- Treat existing tests and output as a contract. If you cannot show that a change preserves behavior, do not make it. Or limit it to the smallest possible surface and keep every existing mechanism intact. When in doubt, ask.
- Before you change code that has no test, write tests that pin its current output. Write them at the lowest layer that sees the code, and run them green first. Refactor only after that.
- When new code replaces old code, delete the old code, its tests and its table or doc entries in the same change. Keep dead code only with the user's approval.
- Rebuild instead of patching only code that you wrote in the current task and have not committed. Never scrap and rewrite a working, committed mechanism. Follow the rest of this section.
## Errors and Input
Mods are untrusted binary input. Web providers return untrusted JSON. A swallowed parse error becomes a merge bug.
- Never swallow an exception. Log it with `[error]` or propagate it. A catch covers one responsibility. Place it where the error can be handled or reported, never around a whole function.
- Check the result of every call that can fail (Win32, file, parse, network).
- Validate the length and bounds of plugin and web data before you use it.
## Table-Driven Behavior
Declarative decision tables and schemas drive how a record or sub-record is decoded, merged, keyed, excluded or labeled. Inline type checks never drive it. Keep one authoritative table per concern. Code reads the table.
- Do not compare record-type or sub-type string literals in logic. Branch on a field of the behavior table.
- Do not add ad hoc exclusions. An exclusion is a table flag, a schema entry or the user-facing ignore list. If no table can express an exclusion, add a typed field to the right table first.
- Do not duplicate a decision, such as a table field plus a parallel `if` chain. Adding a type or changing behavior is a table edit. If the schema cannot express it, extend the schema first.
- Tables use enums and typed flags, not magic strings or ints.
- UI eligibility (copy, lock, remove, exclude) is `record-type policy AND row-shape capability`. Both come from tables. Never use an inline check in a menu builder.
`docs/dev/reference/decision-tables.md` lists the tables, their field names and the two-layer eligibility mechanics. Read it before you touch decode, merge or eligibility. Inline checks that predate this rule are tracked in `TODO.md` "Tech Debt". Do not copy them. Do not add new ones.
## Debug Logging
Keep `[debug]` diagnostics in the code, gated. Never delete them to clean up before a commit. Never leave an always-on `[debug]` line.
- Send every `[debug]` line through the shared logger's gated path (`app_logger_t::add_log(entry, true)`). That path emits only when the global debug flag is on. The flag defaults to off. `--debug` turns it on in yEditor and yTranslator.
- A class that logs through a plain callback must route `[debug]` lines through the gated path or check the debug flag first.
- Debug lines are developer-facing English. The localization and docs rules do not apply to them. GUI-test diagnostics follow the same gated rule.
