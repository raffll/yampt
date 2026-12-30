# Reference Docs

Steering files (`.kiro/steering/`) contain **rules** only. A rule tells you how to work.
Everything else lives under `docs/dev/`, split by reader. Steering does not auto-load these docs.
Before you work in an area, read the doc for that area.

- `docs/dev/architecture/` — the big picture, written for humans. It shows how the apps fit together and why the team made key decisions.
- `docs/dev/reference/` — precise reference for agents: byte layouts, schemas, enums, tables and config formats. Read these docs. Never guess, and never re-derive these facts from code.

## Architecture

| When working on... | Read first |
|---|---|
| Project layout, build, project dependencies, include rules, file placement | `docs/dev/architecture/project-structure.md` |
| Merge precedence, dictionary design decisions, converter invariants, revert/merge-removal behavior | `docs/dev/architecture/design-decisions.md` |

## Reference

| When working on... | Read first |
|---|---|
| ESM/ESP binary format, sub-records, record layouts | `docs/dev/reference/esm-format.md` |
| Per-record sub-record field inventory / schemas | `docs/dev/reference/record-schemas.md` |
| Order of sub-records inside every record type: bound groups, optional and repeating sub-records, mismatches with yampt's tables | `docs/dev/reference/sub-record-order.md` |
| Decode/merge/eligibility decision tables — which file owns which concern, field & accessor names | `docs/dev/reference/decision-tables.md` |
| 3-way merge truth table (every version combination, presence/absence) | `docs/dev/reference/merge-truth-table.md` |
| FRMR / placed-object references, RefNum identity, cell-ref merge | `docs/dev/reference/frmr-references.md` |
| Entry statuses and how they drive convert/create/make-base | `docs/dev/reference/statuses.md` |
| Supported languages, codepages, translation models | `docs/dev/reference/languages.md` |
| Web translation providers (JSON configs, template vars, system prompt) | `docs/dev/reference/translation-providers.md` |
| Building CTranslate2, downloading/fine-tuning models | `docs/dev/reference/translation-engine-build.md` |
| Known limitations, accepted/grandfathered debt, migration debt (do not re-report) | `docs/dev/reference/known-issues.md` |
| Real-world test corpus (MO2 install, 1148 plugins, 876-plugin profile), its catalog, and the test/automation scripts | `docs/dev/reference/test-corpus.md` |
| Test runner details (app integration, pipeline output layout, discovery) | `docs/dev/reference/test-details.md` |
| Current status and known behavior of every translation provider and local model, updated by the live test runner | `docs/dev/reference/translation-provider-status.md` |

The test rules are in the steering file `.kiro/steering/testing.md`. They cover layers, when to run which layer, test naming and GUI tests.
`docs/dev/reference/known-issues.md` lists known limitations, grandfathered style debt and migration debt.
Do NOT re-report these in audits.
Actionable work is in `TODO.md`.

A change can rename, move or remove a table field, function, script or file that a `docs/dev/` document names. Update that document in the same change. Remove a `known-issues.md` entry when the issue is fixed.
