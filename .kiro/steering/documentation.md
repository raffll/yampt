# Documentation

## Remove, Don't Mark Done

In any document (TODO.md, planning docs, lists, steering, docs), never leave an entry marked done, completed, resolved, fixed or struck through, and never keep an entry for something that no longer exists. Delete it. A document reflects the current state, not a history. The CHANGELOG is the sole exception: a versioned history that keeps its past entries.

## Update Docs With Every User-Visible Change

Every change that adds, alters or removes anything a user can see or do (features, behavior, menu labels, dialog text, tooltips, tabs, settings effects, workflow) ships with its documentation in the same task. Do not ask whether to update docs and do not defer it. Never land such a code change without its docs, and never document something not yet implemented.

Update every relevant document, and only those (a yEditor-only change does not touch the yTranslator manual). "Update documents" means all of them:

- `CHANGELOG.md`: a tagged entry (see below).
- `README.md` and `docs/user/README.bbcode`: when the change is feature-level. The BBCode mirrors the README in structure, content and emphasis; update both together.
- `docs/user/yTranslator-Manual.md`, `docs/user/yEditor-Manual.md`, `docs/user/yampt-CLI-Manual.md`: the manual of the affected app.
- The matching `-PL.md` manual, whenever its English manual changes: same sections, same order, same facts. Menu names, button labels, tab names, setting names and statuses stay in English exactly as the application shows them (there is no Polish interface).

Internal-only changes (refactors, build system, tests, scripts, private helpers, decoder labels with no user-facing surface) do not go in the CHANGELOG, README or manuals.

When a user-visible text (menu label, dialog title, tooltip, button text, tab name) changes, update both the source string and every doc that mentions it. If docs describe a label, verify the code matches.

Unreleased features listed under the CHANGELOG `[XXX]` section may already be documented in the README, manuals and BBCode; that is intentional, not drift.

## Changelog

Tags:
- `[NEW]`: a capability that did not exist before.
- `[CHANGE]`: an existing feature behaves differently (workflow, logic, defaults, restrictions, renames); the user must adapt.
- `[FIX]`: something was broken and now works as originally intended; the user does not adapt.
- `[REMOVE]`: a feature or option is gone entirely.

Decision test: "that wasn't working right" is `[FIX]`; "that works differently now" is `[CHANGE]`. Renames are `[CHANGE]`. Never use `[FIX]` for a deliberate behavioral change, and never `[CHANGE]` for a bug. If a fix also changes visible behavior, use `[FIX]` and describe the correct behavior.

Order: sections within a version are `### yTranslator`, `### yEditor`, `### Both Apps`. Within a section, entries are sorted `[NEW]`, `[CHANGE]`, `[FIX]`, `[REMOVE]`; insert a new entry after the last entry of its tag.

Exclude: settings pages (describe the capability the setting controls instead), unit tests, scripts, build system changes, and fixes for regressions introduced in the same release (neither the break nor the fix appears). The README describes what the application does for end users, not internal tooling.

## Manual Style

Manuals (`docs/user/*.md`) are explanatory prose for a user who has never seen the application.

- Full sentences, not terse fragments. Explain what happens when the user acts, and the purpose and effect, not the implementation.
- Never mention internal technology, class names, file formats or architecture (Qt, JSON configs, CTranslate2 NLLB-600M); describe what it does for the user.
- Bullet lists are for enumerating menu items, shortcuts or settings pages, and each item still gets a complete explanation. No bold sub-headers unless they add real navigational value.
- State a fact once, in the most relevant section. Neutral, direct tone: no marketing, no exclamation marks, no "simply" or "just".
