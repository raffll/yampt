# 3-Way Merge Truth Table

This is the authoritative behavior spec for yampt's record/field merge. It enumerates every version combination for 2, 3, and 4 ESPs. It applies uniformly to every mergeable unit: a whole sub-record value, a schema field, a single flag bit (sub-record FLAG fields AND the 16-byte record-header FLAGS), a leveled-list occurrence, a keyed-list entry, and an FRMR owner.

## Terms

- **Base (B)** — the first/lowest-priority version (the master the others were built from). Always `versions.front()`.
- **Winner (W)** — the last/highest-priority version. Always `versions.back()`.
- **Intermediate (I, I1, I2)** — versions between base and winner, in load order (I1 lower priority than I2).
- **Priority** — later in the version list = higher priority. On an irreconcilable disagreement, the higher-priority version wins.

## The Single Rule

Start from Base. Every version that **changed a unit relative to Base** overlays its value onto the result. If two or more versions changed the same unit to **different** values, the **highest-priority (latest) changer wins**. A version that left a unit equal to Base is not a changer for that unit and contributes nothing there.

Equivalent predicate (per unit), used as `intermediate_claims_bit` / `intermediate_claims_span`:

```
a version V claims the unit  ⟺  V changed it vs Base  AND  no higher-priority version also changed it
result = highest-priority claimer's value, else Base
```

Key consequence: **W == B does NOT mean "keep Base".** If an intermediate changed the unit and the winner did not, the intermediate's value stands. Reverting to Base in that case is the bug this spec exists to prevent.

Deletion is a change like any other (see "Removal" at the end, and the "Removal From Master Is Intentional" decision in `../architecture/design-decisions.md`).

---

## 2 ESPs — [B, W]

No intermediates. The winner is the only possible changer.

| # | B | W | Result | Reason |
|---|---|---|--------|--------|
| 2.1 | x | x | x | nobody changed → Base |
| 2.2 | x | y | **y** | W changed → W wins |

`changed` (record differs from Base) is true only in 2.2.

A base + one plugin that edits a unit yields the plugin's value (2.2), not Base. The plugin's record already is that result, so the merge writes no record for this case (see "Where this is implemented").

---

## 3 ESPs — [B, I, W]

I is lower priority than W.

| # | B | I | W | Result | Reason |
|---|---|---|---|--------|--------|
| 3.1 | x | x | x | x | nobody changed → Base |
| 3.2 | x | x | y | **y** | only W changed → W |
| 3.3 | x | y | x | **y** | only I changed → I (W==B is NOT "keep Base") |
| 3.4 | x | y | y | **y** | I and W agree on the change → y |
| 3.5 | x | y | z | **z** | I and W disagree → higher priority (W) wins |

Only 3.1 is unchanged. 3.3 is the classic "intermediate change survives an unchanged winner" case.

---

## 4 ESPs — [B, I1, I2, W]

Priority: W > I2 > I1 > B. I1 and I2 are intermediates, I2 higher priority than I1.

| # | B | I1 | I2 | W | Result | Reason |
|---|---|----|----|---|--------|--------|
| 4.1 | x | x | x | x | x | nobody changed → Base |
| 4.2 | x | x | x | y | **y** | only W changed → W |
| 4.3 | x | x | y | x | **y** | only I2 changed → I2 |
| 4.4 | x | y | x | x | **y** | only I1 changed → I1 |
| 4.5 | x | y | y | x | **y** | I1 & I2 agree, W unchanged → y |
| 4.6 | x | y | z | x | **z** | I1 & I2 disagree, W unchanged → higher priority (I2) wins |
| 4.7 | x | x | y | z | **z** | I2 & W changed, disagree → W wins |
| 4.8 | x | y | x | z | **z** | I1 & W changed, disagree → W wins |
| 4.9 | x | y | z | w | **w** | three-way disagreement → W (highest) wins |
| 4.10 | x | y | y | y | **y** | everyone who changed agrees → y |
| 4.11 | x | y | z | z | **z** | I1 changed to y, I2 & W changed to z → W wins (z) |
| 4.12 | x | y | y | z | **z** | I1 & I2 changed to y, W changed to z → W wins (z) |
| 4.13 | x | x | y | y | **y** | I2 & W agree on the change → y |
| 4.14 | x | y | x | y | **y** | I1 & W agree on the change, I2 unchanged → y |
| 4.15 | x | y | z | y | **y** | I1 changed to y, I2 to z, W changed to y → W wins (y) |

General N-version rule (any number of intermediates): scan versions from highest priority (W) down to Base; the first one whose value differs from Base is the result; if none differ, the result is Base.

---

## Per-bit application (flags)

Flag fields (sub-record FLAG and the record-header FLAGS dword at header offset 12) apply the table **independently per bit**. Two plugins toggling different bits both take effect; two toggling the same bit resolve by priority. In the record header only Persistent (`0x400`) and Blocked (`0x2000`) are such independent bits. Deleted (`0x20`) and Ignored (`0x1000`) belong to the presence of the whole record, like a DELE sub-record: they come from the latest plugin that changes the record (any sub-record or header bit), and from the winner when no plugin changes it. Every other header bit keeps the winner's value. OpenMW reads the header flags as one dword per record (`ESMReader::getRecHeader`) and keeps the latest loaded record, so a bit an earlier plugin set has no effect in the game unless the merged patch writes it. Example, header Persistent bit only:

- [B=Yes, W=No] → No (2.2)
- [B=Yes, I=No, W=Yes] → No (3.3: I cleared it, W left it as Base, I's clear stands)
- [B=No, I=Yes, W=No] → Yes (3.3 mirror)

## Per-occurrence / per-entry application

- **Leveled lists:** each (item id, occurrence) position and its PC level resolve by the table; item counts and levels are per-changer-wins, not summed.
- **Keyed lists (NPCO/NPCS/FACT reactions):** each entry keyed by its id resolves by the table; union of additions, deletions honored. NPCO entries are keyed by item id plus occurrence index (the second stack of one item is its own key), so duplicate stacks keep their own counts and resolve per occurrence. REGN sounds (SNAM) are a keyed list too, keyed by the sound name: a sound one plugin removes is gone, a sound one plugin adds is added with its own chance, and a chance resolves per sound.
- **AI packages and travel destinations (NPC_ and CREA) are each ONE list.** The AI packages (AI_W, AI_T, AI_F, AI_E, AI_A, each AI_E or AI_F with its CNDT cell) are in priority order and have no stable key, and each travel destination (DODT) owns the DNAM cell that follows it (OpenMW `AIPackageList::save`, `Transport::save`). Each list is the value: the last version whose list differs from Base wins with its complete list, nothing is combined across plugins, and a result equal to the winner's list is not written.
- **FRMR owner (ANAM):** resolved by the table only when the winner did not change ANAM vs Base; otherwise winner wins.

## Removal is a change

A version that removes a unit present in Base is a changer whose value is "absent". It participates in the table exactly like a value change: an intermediate removal with an unchanged winner stands (3.3 shape); a winner that keeps the unit while an intermediate removes it → winner wins. Absence in a plugin that never had the unit is NOT a removal (FRMR/reference exception aside — see `frmr-references.md`).

---

## Empty / Absent Rules

"Empty" has two distinct meanings that must not be conflated: **absent in the merge** (the unit is not present in that version's record) versus **absent in conflict detection** (a column that is skipped from comparison). They use different mechanisms.

### Sentinel

Absence is represented by the sentinel `non_existent_value` (`"\x00_NE"`, defined in `record_conflict.hpp`), never by an empty string. An empty string is a real value (a zero-length sub-record) and is distinct from absent.

### Merge semantics — presence/absence resolves like any other change

A sub-record/field is either **present (P)** or **absent (∅)** in each version. Presence is itself a mergeable unit resolved by the same rule: relative to Base, a version that flipped presence is a changer; highest-priority changer wins. `v`, `w` denote distinct present values.

Two outcomes are possible in the merged patch: the unit is **written** (with some value) or **omitted**.

#### 2 ESPs — [B, W]

| # | B | W | Result | Reason |
|---|---|---|--------|--------|
| P2.1 | ∅ | ∅ | omit | never existed |
| P2.2 | ∅ | P(v) | **v** | W added → added |
| P2.3 | P(v) | ∅ | **omit** | W removed → removal wins |
| P2.4 | P(v) | P(v) | v | present, unchanged |
| P2.5 | P(v) | P(w) | **w** | W changed value → W wins |

#### 3 ESPs — [B, I, W]

| # | B | I | W | Result | Reason |
|---|---|---|---|--------|--------|
| P3.1 | ∅ | ∅ | ∅ | omit | never existed |
| P3.2 | ∅ | P(v) | ∅ | **v** | I added, W==Base(absent) → addition stands |
| P3.3 | ∅ | ∅ | P(v) | **v** | W added → added |
| P3.4 | ∅ | P(v) | P(v) | **v** | I & W added same → v |
| P3.5 | ∅ | P(v) | P(w) | **w** | both added, differ → W wins |
| P3.6 | P(v) | ∅ | P(v) | **omit** | I removed, W==Base → removal stands |
| P3.7 | P(v) | P(v) | ∅ | **omit** | W removed → removal wins |
| P3.8 | P(v) | ∅ | ∅ | **omit** | I & W removed → omit |
| P3.9 | P(v) | ∅ | P(w) | **w** | I removed, W changed value → W wins |
| P3.10 | P(v) | P(w) | ∅ | **omit** | I changed value, W removed → W (removal) wins |
| P3.11 | P(v) | P(w) | P(v) | **w** | I changed value, W==Base → I's value stands |

#### 4 ESPs — [B, I1, I2, W]  (priority W > I2 > I1 > B)

| # | B | I1 | I2 | W | Result | Reason |
|---|---|----|----|---|--------|--------|
| P4.1 | ∅ | ∅ | ∅ | ∅ | omit | never existed |
| P4.2 | ∅ | P(v) | ∅ | ∅ | **v** | only I1 added → v |
| P4.3 | ∅ | ∅ | P(v) | ∅ | **v** | only I2 added → v |
| P4.4 | ∅ | ∅ | ∅ | P(v) | **v** | only W added → v |
| P4.5 | ∅ | P(v) | P(w) | ∅ | **w** | two adds differ, W absent → highest (I2) wins |
| P4.6 | ∅ | P(v) | ∅ | P(w) | **w** | I1 & W add, differ → W wins |
| P4.7 | P(v) | ∅ | ∅ | ∅ | **omit** | all removed → omit |
| P4.8 | P(v) | ∅ | P(v) | P(v) | **omit** | I1 removed, others==Base → removal (highest changer I1) stands |
| P4.9 | P(v) | P(v) | ∅ | P(v) | **omit** | I2 removed, W==Base → removal stands |
| P4.10 | P(v) | ∅ | ∅ | P(w) | **w** | removals below, W changed value → W wins |
| P4.11 | P(v) | P(w) | ∅ | ∅ | **omit** | I1 changed value, I2 & W removed → W (removal) wins |

General rule (any arity): scan versions highest-priority → Base; the first version whose **presence-or-value** differs from Base is the result (its value if present, omit if it removed); if none differ, keep Base.

#### Notes

- A version absent for a unit that Base also lacks (and this version doesn't introduce) is not a changer — it contributes nothing.
- Removal by an intermediate with an unchanged winner is kept (P3.6, P4.8/P4.9), per the "Removal From Master Is Intentional" decision in `../architecture/design-decisions.md`. The merged patch omits the unit.
- **FRMR/reference exception:** for placed references, mere absence is NOT a removal — only an explicit `DELE` (or the moved-ref mechanism) removes. See `frmr-references.md`. This overrides the removal rows above for FRMR only.
- Repeatable/keyed units (leveled entries, NPCO/NPCS/FACT) apply these presence tables per key, not per record; union of keys with per-key resolution. For a leveled entry, the first version from the winner down whose list of levels for that item differs from Base decides whether the item stays and how many times it is listed, so a later change or re-add beats an earlier removal (P3.9, P4.10).
- **Effect lists (ENAM in SPEL, ENCH, ALCH) are ONE unit, not per slot.** The whole list (every ENAM sub-record, in order) is the value: a version whose list differs from Base in any way (an effect added, removed, reordered or edited) is a changer, the last changer wins with its complete list, and nothing is combined across plugins. So Base A,B,C with an intermediate A,C and an unchanged winner gives A,C, and a later plugin that edits one effect replaces the intermediate's removal with its own whole list. A result equal to the winner's list is not written. See "Effect Lists Merge as One Unit" in `../architecture/design-decisions.md`.
- **Dialogue condition lists (SCVR with its INTV/FLTV values in INFO) are ONE unit, not per condition.** The whole list (every SCVR, INTV and FLTV sub-record, in order) is the value, resolved exactly like an effect list: a version whose list differs from Base in any way is a changer, the last changer wins with its complete list, and nothing is combined across plugins. An intermediate that changes the conditions under an unchanged winner therefore stands (3.3 shape), and a winner that changes them wins. A result equal to the winner's list is not written. See "Dialogue Condition Lists Merge as One Unit" in `../architecture/design-decisions.md`.
- **Fields that form one value merge as ONE unit.** A schema field with a nonzero `merge_unit` (`field_def_t`) belongs to a unit with the other fields of the same number in that sub-record; the 3-way rules apply to the whole unit, so an intermediate's unit stands only when the winner and the result left every field of it at Base. Units: INGR IRDT effect slot (effect, skill, attribute), CLAS CLDT major skills and minor skills (one set each), RACE RADT skill and bonus pair, the color in MGEF MEDT, LIGH LHDT, REGN CNAM and CELL NAM5, FACT FADT rank requirements (one rank each), and all REGN WEAT chances (they sum to 100).
- **An NPC's look (RNAM race, BNAM head, KNAM hair and the Female bit 0x1 of FLAG in NPC_) is ONE unit.** The last version whose race, head, hair or Female bit differs from Base gives all four, so a head never comes with another plugin's race or gender. The other FLAG bits still merge per bit. The behavior table lists the unit as `coupled_unit` of NPC_.
- **The cost of a spell or enchantment, and the value of a potion, come with the effect list.** The field at offset 4 of SPEL SPDT, ENCH ENDT and ALCH ALDT (`effect_cost_field` in the behavior table) is taken from the version that gave the effect list (the last version whose list differs from Base). When no version changes the effects, the cost merges as an ordinary field.
- **The quest marker of a dialogue response (QSTN, QSTF or QSTR in INFO) is ONE choice.** The engine keeps only one of them (OpenMW `DialInfo::load`: the last one read wins), so the marker, or no marker, is the value: the last version whose marker differs from Base wins with its marker, or with none when it removed the marker. A marker from an earlier plugin is never written next to the winner's. The behavior table lists the three names as `single_choice_sub_types` of INFO.

### Conflict-detection semantics — `skip_non_existent`

Separately from the merge, conflict **status/coloring** can ignore absent columns. When a sub-record rule (or the record's wildcard rule) carries `skip_non_existent`, `compute_conflict` writes `non_existent_value` for absent/deleted columns and uses `compute_conflict_all_skip_empty` / `compute_conflict_this_skip_empty`, which drop those columns before comparing:

- All absent, or exactly one present → `only_one` (no conflict shown).
- All present values equal → `no_conflict`.
- Present values differ → `conflict` / `override_benign` per the normal rule, computed over present columns only.

This only affects how the conflict is displayed; it does not change the merge result, which always follows the merge table above (including treating absence as add/remove). A record type without `skip_non_existent` compares absent columns as the literal sentinel, so an add/remove shows as a difference.

## Deleted Records

A version of a record that is its id sub-record plus a `DELE` sub-record is a deleted record. A deleted record is one presence unit: the version is either a normal record or a deleted record, and the whole record content is the value that the table compares. The table's single rule applies unchanged with "deleted" as one more value. A group lists only the plugins that contain the record, so a plugin that lacks the record changes nothing (absence is not deletion).

- An intermediate deletes and the winner equals Base: the deletion stands, and the merged patch writes a deleted record (id sub-record plus `DELE`).
- The winner deletes: the winner wins, nothing is written.
- An intermediate deletes and the winner changes the record: the later change wins, nothing is written.
- A later plugin changes a record again after an intermediate deleted it: the record is merged from all versions that are not deleted, so a field change made before the deletion is kept. The deletion is one presence change that the later changer's presence overrides; it does not undo the earlier field change, because the later changer most likely equals Base in that field (decided 2026-12-28).
- Plugin 1 changes a field and a later plugin 2 deletes while the winner equals Base: the deleted record is written.
- A record added by a plugin and deleted by a later one is deleted (nothing is written when the deleter is the winner). The first plugin that contains the record is the Base of the group.
- A deleted version's fields are never merged with other versions' fields. A deleted version that carries extra sub-records is a value of its own, and the result is always exactly one version's record.
- CELL references keep their own rule (`frmr-references.md`).

The test matrix covers these rules with the level `deleted_record`: every sequence of 2 to 4 versions whose first version is a normal record and whose later versions are the Base value, two different changed values, a bare deleted record or a deleted record with an extra sub-record. Each case names its rule in the detail text.
## Where this is implemented

- Predicate: `intermediate_claims_bit` / `intermediate_claims_span` in `sub_record_merge.cpp`.
- Header FLAGS: `record_header_flags::merge_flags` in `decoder/record_header_flags.cpp`.
- Deleted records: `sub_record_merge_t::merge` with `scanner/record_deletion.cpp`. When a version is deleted, the latest version that differs from Base decides: a deleted one is the result as it is, otherwise the record is merged from the versions that are not deleted. A `DELE` after the first `FRMR` belongs to a CELL reference and does not delete the cell. `leveled_list_merge_t::merge` uses the same rule.
- The 2-version case needs no merge for a non-leveled record: with no intermediate the winner is the only possible changer, so the winner's record is the result. `auto_merge_t::should_skip_group` skips non-leveled groups of two versions, and `sub_record_merge_t::merge_generic` returns the winner's record unchanged for fewer than three versions. Leveled lists are not skipped when a version differs from Base; `leveled_list_merge_t` resolves them.

## CELL: Absent Sub-Records Mean Not Set
- OpenMW keeps the water height (INTV or WHGT, one value), AMBI, RGNN and NAM5 from earlier plugins when a later CELL omits them (Store<ESM::Cell>::load, Cell::loadCell). DATA is always replaced. NAM0 is not merged.
- Before the table applies, each version of a CELL gets the sub-records its absent carry-over groups would have in game, copied from the version before it. An absent sub-record is therefore not a deletion and not a change, and a plugin that only omits them contributes nothing.
- INTV and WHGT are one group: if the winner has either, an intermediate's other kind is not added.
- The groups are the rows flagged carry_over in the CELL sub-record rules.
