---
name: audit
description: Audit the yampt codebase for bugs, GUI behavior issues, steering-rule violations, dead code, architecture violations, documentation drift, steering contradictions, and better-solution opportunities. Use when the user asks to audit, review, or find issues in the codebase.
---

# Codebase Audit

Audit the yampt codebase. Find issues from any of these categories:

1. **Code bugs** — logic errors, off-by-one, null dereference, race conditions, undefined behavior
2. **GUI behavior** — visible UI glitches, wrong widget state, missing feedback, broken interactions, features running when disabled
3. **Steering drift** — code that violates a steering rule (file placement, comment presence, missing tooltips, missing tr() wrapping, etc.). NOTE: the size limits (1000-line file, 50-line function, 3 nesting levels, 2 arguments) AND the minimum-name-length rule (names ≥ 5 chars) are grandfathered for existing code — do NOT flag an existing file/function/name merely for exceeding a limit or being too short. Flag such an issue only when the current change newly introduces a non-compliant unit/name or grows an already-non-compliant unit further.
4. **Dead code** — unused functions, unreachable branches, stale includes, orphaned files
5. **Architecture violations** — wrong project dependency direction, Qt in yampt.core, missing vcxproj.filters sync, split classes, wrong folder placement
6. **Documentation drift** — README/CHANGELOG/manual text that contradicts current code behavior, or missing entries for shipped features
7. **Steering contradictions** — two steering rules that conflict, or a steering rule that no longer matches reality
8. **Better solutions** — a place where the current implementation is a workaround, shortcut, or overly complex compared to what the architecture supports
9. **Knowledge-base drift** — a `docs/dev/` file that no longer matches the code: a resolved entry still listed in `reference/known-issues.md`, an outdated project-structure/dependency/architecture description, drifted ESM-format/schema/merge notes, or a design-decision that the code no longer honors

## Step 0 — Audit the Steering Rules and This Skill First

Before auditing any code, audit the Kiro configuration itself. Read every file in
`.kiro/steering/`, every file in `docs/dev/`, every hook in `.kiro/hooks/`, and
every skill in `.kiro/skills/` (including this one, `.kiro/skills/audit/SKILL.md`),
then check for:

- **Internal contradictions** — two rules that conflict, a rule that contradicts a doc, or a rule that contradicts itself.
- **Stale references** — a steering rule, doc, or hook pointing at a file, path, class, command, or doc that no longer exists or was renamed (e.g. a `docs/dev/` pointer that moved, a hook invoking a missing script).
- **Duplication** — the same content stated in two steering files, in both a steering file and a doc, or across two docs.
- **Rule vs reference separation** — steering files must contain only behavioral rules; domain knowledge, formats, and architecture belong in `docs/dev/`. Flag domain content that leaked into steering, or rules buried in docs.
- **Content that no longer matches reality** — a steering directive, doc, or hook describing structure or behavior that has since changed.
- **Hook correctness** — each `.kiro/hooks/*.json` is valid (trigger, matcher, action), its command/script exists, and it does not conflict with another hook or a steering rule.
- **Skill correctness** — each skill's frontmatter (`name`, `description`), referenced paths, and instructions are valid. For this audit skill specifically, confirm the categories, paths, and the `reference/known-issues.md` reference below are all still accurate.

Report any Step 0 findings as category **Steering contradictions** using the same
format below, before the code findings. If the steering rules, docs, hooks, and
this skill are all clean, say "Kiro config (steering, docs, hooks, skill): clean"
and proceed to Step 1.

## Step 1 — Verify the Docs Against the Code

Step 0 checks the config's internal consistency. Step 1 checks the `docs/dev/`
knowledge base against the actual code (this step reads source, Step 0 does not).
For each doc, confirm it still matches reality:

- **`reference/known-issues.md`** — re-check each accepted/migration-debt entry against the code. A violation that has since been fixed must be reported as **resolved** so it can be removed from the list (do NOT silently keep treating it as known). An entry that is still present stays suppressed as usual.
- **`architecture/project-structure.md`** — project list, dependency graph, folder layout, include rules, and build commands still match the solution (`.vcxproj`, `.sln`, folder tree).
- **`reference/esm-format.md`, `reference/record-schemas.md`, `reference/merge-truth-table.md`, `reference/decision-tables.md`** — record/sub-record layouts, schema rows, merge behavior, and the decision-table inventory still match the decoder/merger code.
- **`architecture/design-decisions.md`, `reference/frmr-references.md`** — each decision still reflects what the code does; flag any the code no longer honors.
- **`reference/statuses.md`, `reference/languages.md`, `reference/translation-providers.md`, `reference/translation-engine-build.md`** — statuses, language list, provider config schema, and build/model steps still match the code and config files.

Report Step 1 findings as category **Knowledge-base drift**, before the code
findings. Resolved known-issues entries are the one case where you SHOULD report
something from `reference/known-issues.md` — flag them as resolved. If every
doc matches the code, say "Knowledge base: matches code" and proceed to the code
audit.

## Step 2 — Targeted Checks

These are patterns earlier audits missed. Check each one explicitly during the
code audit and report findings under the category given.

- **Unnecessary merges** (Code bugs) — the merged patch must carry only what differs from the winner. Flag new or changed merge code that reorders, re-encodes, sorts or normalizes data, so a merged result that should equal the winner no longer does (examples: armor parts sorted by slot, strings that differ only in trailing nulls).
- **Hidden fallbacks** (Steering drift) — functions that return a default, a neighbour, a header end, the first match or an empty value when a lookup misses, instead of reporting an error. `engineering-discipline.md` forbids them.
- **Unreachable UI paths** (GUI behavior) — signals that are never emitted, menu actions that no menu offers, and menus or dialogs that are constructed but never shown.
- **Provider configs** (Documentation drift) — model IDs and endpoints in `providers/*.json` checked against each provider's current official model and deprecation pages (web lookup). Flag retired or nonexistent models and endpoints that reject a key type.
- **Tests that test nothing real** (Steering drift) — tests that exercise a test-only helper instead of production code, `[.real]` tests that load files or models that no longer exist, and test `.cpp` files that are not listed in their `.vcxproj` (so they never compile).
- **Tooling health** (Steering contradictions) — hooks in `.kiro/hooks/` actually fire for the sessions that need them, the tools they and the steering need (clang-format, MSBuild, py) are on PATH, and every script in `scripts/source-code-checks/` that the pre-commit check runs exists and passes on the current tree.
- **CHANGELOG rules** (Documentation drift) — beyond format: `[XXX]` entries that fix a regression introduced in the same unreleased release (the documentation rule excludes them), and entries under the wrong tag (`[FIX]` for a deliberate behavior change, `[CHANGE]` for a bug).

## Instructions

- Read the relevant source files before claiming anything.
- Report every issue you find — there is no cap. Do not stop at a fixed count or artificially trim the list.
- Present findings as a numbered list in the chat response.
- Always wait for explicit approval before implementing any fix. Never fix issues without asking first.
- Format (repeat for each issue):

**Category:** (from list above)
**Location:** file path + line range
**Problem:** one-paragraph description of what's wrong
**Evidence:** the code/text snippet proving it
**Proposed fix:** concrete description of the change (don't implement yet)

- Do NOT implement the fix. Wait for my approval.
- Do NOT report issues already listed in `docs/dev/reference/known-issues.md` — except in Step 1, where a listed issue the code has since fixed is reported as resolved.
- Do NOT report issues in test files unless they violate the "don't delete tests" rule or fall under "Tests that test nothing real" in Step 2.
- Prioritize: GUI behavior > bugs > architecture violations > steering drift > dead code > docs > better solutions > contradictions.
- If you found nothing after a thorough scan, say "No issues found" — do not invent problems.

## Summary by Urgency Tier

At the end of the chat response, summarize all findings as a list grouped into urgency tiers:

- **Critical** — data loss, crashes, security, silently wrong output.
- **High** — broken behavior, architecture violations, GUI defects users will hit.
- **Medium** — steering drift, dead code, maintainability issues.
- **Low** — docs drift, better-solution opportunities, cosmetic.

Under each tier, list its issues as one line each: `#N — <category> — <one-line description>`. Omit a tier that has no issues.

## Save the Report to a Dated File

After presenting the findings and the tiered summary in chat, also write the full
report to `.kiro/audits/audit-<YYYY-MM-DD>.md` (create the `.kiro/audits/`
directory if needed). Use the current date. If a file for today already exists,
append a time-stamped section rather than overwriting it.

The file contains the same content as the chat response: every finding in the
per-issue format above, followed by the urgency-tier summary. This is the only
file the audit may create — do not write any other output files.
