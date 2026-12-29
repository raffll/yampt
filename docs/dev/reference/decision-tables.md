# Decision Tables

Concrete map of the authoritative decision tables that drive record/sub-record
behavior. The *rule* ("behavior is table-driven, never inline type checks") lives
in `.kiro/steering/engineering-discipline.md`; this doc is the knowledge of which
table owns which concern and what each exposes. Consult it before adding a record
type or changing how one decodes, merges, or is gated in the UI.

## Authoritative Tables

- **`record_behavior.cpp` / `record_behavior_t`** (in `yampt.core/source/utility/`) — per record type, the single source of truth for how a record merges, decodes, and what the UI permits. Fields (all with defaults, set via designated initializers): `decode_mode_t` (generic, cell, leveled, faction, container, armor, info, dial), `copy_strategy_t`, `merge_strategy_t` (generic, armor_parts), `enam_effect_list` (the record's ENAM sub-records are one effect list that resolves by the 3-way rules as a single value, `sub_record_merge_t::select_effect_list`), `single_choice_sub_types` (sub-records of which the engine keeps one, QSTN, QSTF and QSTR on INFO: the marker or its absence resolves by the 3-way rules as a single value, `sub_record_merge_t::merge_single_choice_phase`), `condition_list_sub_types` (the sub-records of a dialogue condition list, SCVR with INTV and FLTV on INFO, which resolve by the 3-way rules as a single value, `condition_list_merge::select_condition_list`, with `condition_list_text_sub_type` naming the sub-type whose trailing nulls are not a difference; the `skip_merge` rules for the same sub-types keep the per-sub-record merge away from them), `merge_excluded`, `leveled_item_sub_type`, `keyed_list_sub_types`, `record_id_sub_type`, `read_only_reason_t` (editable, landscape_data), `allows_copy` / `allows_lock` / `allows_exclude`, the `sub_record_rule_t` list (with `element_wise_merge` / `skip_merge` / `carry_over` (with `carry_group`) / `skip_*` flags), the wildcard rule, and `paired_merge_rule_t` pairs. Accessors: `decode_mode_for`, `merge_strategy_for`, `is_enam_effect_list`, `has_condition_list`, `is_condition_list_sub_type`, `is_condition_list_text_sub_type`, `is_merge_excluded`, `leveled_item_sub_type_for`, `is_keyed_list_sub_type`, `record_id_sub_type_for`, `read_only_reason_for`, `record_allows_copy` / `record_allows_lock` / `record_allows_exclude`. Rows use designated initializers — a rule change is one named field on one `.record_type = "..."`-anchored row.
- **`sub_record_schema.cpp` / `field_def_t` + `sub_record_schema_t`** — per (record type, sub-type, size): the field layout used to decode and to merge field-by-field or bit-by-bit. `find_schema` / `find_largest_schema` / `find_cell_data_schema` are the only lookups.
- **`conflict_sub_record_filter.cpp` / `filter_rule_t`** (in `yampt.editor/source/model/`) — the filtering table: which sub-records the Advanced Filters dialog can hide from conflict display (`CELL:NAM0`, `LTEX:INTV`), the `filter_state_t` checkbox flag that shows each one, and whether the record view omits the row while hidden (`hidden_row_t`). `scope_for(filter_state)` turns the table into the ignored and omitted key sets. Conflict detection (`record_behavior.cpp`) and the merged patch never read this table.
- **`record_composition` / `record_sub_record_t`** — per record type: which sub-records exist and their kind (single / multi / repeatable) and, by position, their order in the record view. The canonical order of every record type, and where this table differs from it, is in `sub-record-order.md`.
- Name/index lookups (`effect_name_by_index`, `skill_name_by_index`, `global_type_name`, and similar) are tables too — extend the table, never inline a switch at the call site.

## Two-Layer Eligibility (copy / lock / remove / exclude)

Whether the record view / context menu offers copy, lock, remove, or exclude for a clicked row is decided by **composing two tables**, never by inline record/row-shape checks:

1. **Record-type policy** — `record_allows_copy` / `record_allows_lock` / `record_allows_exclude` on `record_behavior_t`. This says whether a record TYPE permits the operation at all (e.g. LAND sets `allows_copy = false`, `allows_lock = false`). Default is allowed.
2. **Row-kind capability** — `view_context_menu_t::caps_for(row_kind_t)` returns `{ can_copy, can_remove, can_lock }` for the SHAPE of the clicked row (sub_record / schema_record / group / field_of_schema / field_of_group / other). This says whether the operation is structurally possible for that row shape.

An action is enabled only when **both** agree: `record_allows_X(rec_type) && caps_for(kind).can_X`. A disabled action stays in the menu greyed out with a tooltip reason; the pure decision is `menu_eligibility::copy_disabled_reason` / `lock_disabled_reason` (`controller/menu_eligibility.hpp`), which also covers no active plugin, record already in the active plugin and not the merged patch. The menu builders (`build_lock_menu`, `build_merge_remove_menu`, `build_copy_to_merge_menu` / `build_source_copy_menu`, `add_exclude_record_action`, and the nav-menu whole-record lock/copy) read these accessors — they do NOT re-derive eligibility from `rec_type` literals or from `context.kind` switches. The lock SCOPE for a row still comes from `build_lock_for` (structural, by `row_kind_t`), and copy/remove PAYLOAD extraction (`resolve_schema_field` etc.) stays per-kind code — only the yes/no eligibility is table-driven.

One record-level gate sits on top of both layers for every copy action: when any version of a CELL in any loaded plugin has a placed reference whose master number OpenMW cannot resolve (`plugin_scan_t::record_broken_reason`, see frmr-references.md), all copy actions on that record are refused: whole record, single reference, group, sub-record, field and bit, in the record view and in the navigation tree. `view_context_menu_t::grey_out_ineligible_copy` greys each action out with the tooltip "Cannot copy: <reason>" (the reason comes from `merge_controller_t::copy_refusal`), and the `merge_controller_t` copy functions and `plugin_scan_t::copy_record_to_active` do nothing and log the reason when called anyway. It depends on the loaded plugins and the record, not on the record type or row shape, so it is not a table field.

To change what a record type permits, edit its `allows_*` fields. To change what a row shape permits, edit `caps_for`. Never gate an operation with a new `rec_type == "..."` or bare `context.kind ==` check in a menu builder.

## Typed, Not Stringly

Use enums and typed flags (`decode_mode_t`, `sub_rule_flag_t`, `field_type_t`), not magic strings or ints, to express behavior in a table.

## Why

Scattered type checks are the top source of regressions here: a new record type silently falls through the generic path, an exclusion added in one place is missed in another, and two copies of the same decision drift apart. A single typed table makes the behavior auditable in one file, keeps decode and merge in agreement, and makes adding a type a localized, reviewable change.
