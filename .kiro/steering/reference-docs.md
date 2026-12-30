# Reference Docs

Steering files (`.kiro/steering/`) contain **rules** only — behavioral directives
for how to work. Everything else lives under `docs/dev/`, split by reader, and is
NOT auto-loaded. Consult the relevant doc before working in its area.

- `docs/dev/architecture/` — the big picture (for humans): how the apps fit together and why key decisions were made.
- `docs/dev/reference/` — precise agent reference: byte layouts, schemas, enums, tables, config formats. Consult these so you never guess or re-derive from code.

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

Test rules (layers, when to run which, test naming, GUI tests) are in `.kiro/steering/testing.md`, a steering file.
Known limitations, grandfathered style debt, and migration debt that must NOT be
re-reported in audits live in `docs/dev/reference/known-issues.md`. Actionable
work is in `TODO.md`.

A change that renames, moves or removes a table field, function, script or file named in `docs/dev/` updates that document in the same change. Remove a `known-issues.md` entry when the issue is fixed.
