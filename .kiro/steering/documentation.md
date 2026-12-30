# Documentation

## Remove, Don't Mark Done

In any document, never leave an entry marked done, completed, resolved, fixed or struck through. This covers TODO.md, planning docs, lists, steering and docs. Never keep an entry for something that no longer exists. Delete it. A document reflects the current state, not a history. The CHANGELOG is the only exception. It is a versioned history, and it keeps its past entries.

## Update Docs With Every User-Visible Change

Ship the documentation in the same task as every change that adds, alters or removes anything a user can see or do. This covers features, behavior, menu labels, dialog text, tooltips, tabs, settings effects and workflow. Do not ask whether to update docs. Do not defer it. Never land such a code change without its docs. Never document something that is not yet implemented.

Update every relevant document, and only those. A yEditor-only change does not touch the yTranslator manual. "Update documents" means all of these:

- `CHANGELOG.md`: a tagged entry (see below).
- `README.md` and `docs/user/README.bbcode`: update them when the change is feature-level. The BBCode mirrors the README in structure, content and emphasis. Update both together.
- `docs/user/yTranslator-Manual.md`, `docs/user/yEditor-Manual.md`, `docs/user/yampt-CLI-Manual.md`: the manual of the affected app.
- The matching `-PL.md` manual: update it whenever its English manual changes. Keep the same sections, the same order and the same facts. Menu names, button labels, tab names, setting names and statuses stay in English exactly as the application shows them. There is no Polish interface.

Do not put internal-only changes in the CHANGELOG, README or manuals. Internal-only changes are refactors, build system, tests, scripts, private helpers, and decoder labels with no user-facing surface.

When a user-visible text changes, update the source string and every doc that mentions it. User-visible texts are menu labels, dialog titles, tooltips, button text and tab names. If docs describe a label, verify that the code matches.

The CHANGELOG `[XXX]` section lists unreleased features. The README, manuals and BBCode may already document them. This is intentional, not drift.

## Changelog

Tags:
- `[NEW]`: a capability that did not exist before.
- `[CHANGE]`: an existing feature behaves differently, and the user must adapt. Examples are workflow, logic, defaults, restrictions and renames.
- `[FIX]`: something was broken and now works as originally intended. The user does not adapt.
- `[REMOVE]`: a feature or option is gone entirely.

Decision test: "that wasn't working right" is `[FIX]`. "That works differently now" is `[CHANGE]`. Renames are `[CHANGE]`. Never use `[FIX]` for a deliberate behavioral change. Never use `[CHANGE]` for a bug. If a fix also changes visible behavior, use `[FIX]` and describe the correct behavior.

Order: the sections within a version are `### yTranslator`, `### yEditor`, `### Both Apps`. Within a section, sort entries as `[NEW]`, `[CHANGE]`, `[FIX]`, `[REMOVE]`. Insert a new entry after the last entry of its tag.

Exclude these from the CHANGELOG:
- Settings pages. Describe the capability the setting controls instead.
- Unit tests, scripts and build system changes.
- Fixes for regressions introduced in the same release. Neither the break nor the fix appears.

The README describes what the application does for end users, not internal tooling.

## Manual Style

Manuals (`docs/user/*.md`) are explanatory prose for a user who has never seen the application.

- Write full sentences, not terse fragments. Explain what happens when the user acts. Explain the purpose and the effect, not the implementation.
- Never mention internal technology, class names, file formats or architecture (Qt, JSON configs, CTranslate2 NLLB-600M). Describe what it does for the user.
- Use bullet lists to enumerate menu items, shortcuts or settings pages. Give each item a complete explanation. Use no bold sub-headers unless they add real navigational value.
- State a fact once, in the most relevant section. Use a neutral, direct tone: no marketing, no exclamation marks, no "simply" or "just".
