# Guard Patch Requirements

Status: the feature is hidden (`plugin_session_t::guard_patch_enabled = false`) until the merge follows these requirements. Saved guard marks (`merge/patch_plugins` in yEditor.ini) are kept untouched while it is hidden.

## Purpose

A guard plugin (for example Patch for Purists) settles conflicts between the plugins before it, for example by restoring a value that Tribunal or Bloodmoon changed. The merged patch follows the guard where it settles something, and keeps everything else.

## Definitions

Per merge unit (a field, a flag bit, a list entry):

- `M`: the master value (first version).
- `P`: the value the plugins before the guard merge to under the normal 3-way rules.
- `G`: the guard's value.

## Rules

1. The guard disagrees with what is behind it (`G != P`): the result is `G`, whether `G` equals `M` (a restore) or not.
2. The guard agrees (`G == P`): the result is `P`. The plugins before the guard are not ignored.
3. Plugins after the guard, in load order: a value different from `M` is a change and wins. A value equal to `M` is not a change and does not undo the guard, so the result so far stays.
4. Records the guard does not define merge normally.
5. Lists and flags (NPCO, leveled lists, flag bits) follow the same rules per entry or per bit.

## Examples

SPEL `shockball`:

```
                                            Cost  Area  Mag Min  Mag Max
Morrowind.esm (M)                           14    10    2        40
Patch for Purists.esm (guard)               7     5     2        20
R3 - Spells & Potions.esp                   14    10    1        20
Merged Patch.esp (old behavior)             14    10    1        20
Merged Patch.esp (required)                 7     5     1        20
```

- Cost and Area: R3 equals `M`, so by rule 3 it is not a change, and the guard's 7 and 5 stay.
- Mag Min: R3's 1 differs from `M`, so it is a change and wins.
- Mag Max: Patch for Purists and R3 agree on 20.

CONT `Com_Chest_11_k01`:

```
                                            Items
Morrowind.esm (M)                           5
Bloodmoon.esm                               1 (drops 4)
Patch for Purists.esm (guard)               5 (restores them)
Merged Patch.esp (required)                 no record (the guard's 5 items win)
```

`P` is Bloodmoon's 1 item, `G` is 5, so by rule 1 the result is 5, which equals the guard. Nothing after the guard changes it, so no merged record is written.

## What the old code did wrong

- For records the guard defines, `auto_merge_t::build_record_groups` dropped every version before the guard, which breaks rule 2.
- `auto_merge_t::apply_patch_priority` only checked whether the last plugin's whole record equals the master, instead of applying rule 3 per field.

## View

Planned with the feature: in the record view, grey marks the units where the guard disagrees with what is behind it (rule 1), and purple marks the guard values that win.

## Open questions

1. With two guard plugins, does the second treat the first guard's result as its `P`?
2. A plugin after the guard with a value equal to neither `M` nor `G` wins by rule 3. Is that right?
3. Do deleting or adding a whole record, or a whole list entry, follow the same rules?
