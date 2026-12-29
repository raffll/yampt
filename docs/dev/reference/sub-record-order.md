# Sub-Record Order

The order of the sub-records inside each Morrowind (TES3) record type, collected so that any code that writes a record puts every sub-record in its place. A merge that adds a sub-record an intermediate version carries must insert it at its position in this order, never append it at the end of the record. Nothing in this document changes the code; the last section lists where yampt's own tables differ.

The order below is the order OpenMW writes (see Sources), which for almost every record type is also the order the plugins in the corpus use and the Construction Set writes. OpenMW reads most records in any order, so a wrong order does not stop a file from loading, but it changes what diff tools and the editor's record view show and makes a merged record differ from a record saved by OpenMW or the Construction Set.

## Record Types Covered and Sources

| Type       | Record                       | OpenMW source (components/esm3)                                                                                                      | TES3Edit line      |
|------------|------------------------------|--------------------------------------------------------------------------------------------------------------------------------------|--------------------|
| `ACTI`     | Activator                    | loadacti.cpp `Activator::save`                                                                                                       | 2022               |
| `ALCH`     | Potion                       | loadalch.cpp `Potion::save`, effectlist.cpp `EffectList::save`                                                                       | 2226               |
| `APPA`     | Apparatus                    | loadappa.cpp `Apparatus::save`                                                                                                       | 2252               |
| `ARMO`     | Armor                        | loadarmo.cpp `Armor::save`, `PartReferenceList::save`                                                                                | 2272               |
| `BODY`     | Body part                    | loadbody.cpp `BodyPart::save`                                                                                                        | 3746               |
| `BOOK`     | Book                         | loadbook.cpp `Book::save`                                                                                                            | 2337               |
| `BSGN`     | Birthsign                    | loadbsgn.cpp `BirthSign::save`, spelllist.cpp `SpellList::save`                                                                      | 2365               |
| `CELL`     | Cell, header part            | loadcell.cpp `Cell::save`, `Cell::loadNameAndData`, `Cell::loadCell`                                                                 | 2375               |
| `CELL@ref` | Cell, placed reference group | cellref.cpp `CellRef::save`, `loadDataImpl`; loadcell.cpp `Cell::getNextRef`, `saveTempMarker`                                       | 2413 (inside CELL) |
| `CLAS`     | Class                        | loadclas.cpp `Class::save`                                                                                                           | 2475               |
| `CLOT`     | Clothing                     | loadclot.cpp `Clothing::save`, loadarmo.cpp `PartReferenceList::save`                                                                | 2498               |
| `CONT`     | Container                    | loadcont.cpp `Container::save`, `InventoryList::save`                                                                                | 2539               |
| `CREA`     | Creature                     | loadcrea.cpp `Creature::save`; spelllist.cpp `SpellList::save`; transport.cpp `Transport::save`; aipackage.cpp `AIPackageList::save` | 2596               |
| `DIAL`     | Dialogue topic               | loaddial.cpp `Dialogue::save`                                                                                                        | 2741               |
| `DOOR`     | Door                         | loaddoor.cpp `Door::save`                                                                                                            | 2785               |
| `ENCH`     | Enchantment                  | loadench.cpp `Enchantment::save`, effectlist.cpp `EffectList::save`                                                                  | 2831               |
| `FACT`     | Faction                      | loadfact.cpp `Faction::save`, `FADTstruct::save`                                                                                     | 2869               |
| `GLOB`     | Global variable              | loadglob.cpp `Global::save`, variantimp.cpp `writeESMVariantValue`                                                                   | 2941               |
| `GMST`     | Game setting                 | loadgmst.cpp `GameSetting::save`, variantimp.cpp `writeESMVariantValue`                                                              | 2951               |
| `INFO`     | Dialogue response            | loadinfo.cpp `DialInfo::save`, dialoguecondition.cpp `DialogueCondition::save`                                                       | 2752               |
| `INGR`     | Ingredient                   | loadingr.cpp `Ingredient::save`                                                                                                      | 3255               |
| `LAND`     | Landscape                    | loadland.cpp `Land::save`                                                                                                            | 3279 and 3296      |
| `LEVC`     | Leveled creature list        | loadlevlist.cpp `LevelledListBase::save`                                                                                             | 3379               |
| `LEVI`     | Leveled item list            | loadlevlist.cpp `LevelledListBase::save`                                                                                             | 3395               |
| `LIGH`     | Light                        | loadligh.cpp `Light::save`                                                                                                           | 3339               |
| `LOCK`     | Lockpick                     | loadlock.cpp `Lockpick::save`                                                                                                        | 3952               |
| `LTEX`     | Landscape texture            | loadltex.cpp `LandTexture::save`                                                                                                     | 3373               |
| `MGEF`     | Magic effect                 | loadmgef.cpp `MagicEffect::save`                                                                                                     | 3411               |
| `MISC`     | Miscellaneous item           | loadmisc.cpp `Miscellaneous::save`                                                                                                   | 3455               |
| `NPC_`     | Non-player character         | loadnpc.cpp `NPC::save`; spelllist.cpp `SpellList::save`; transport.cpp `Transport::save`; aipackage.cpp `AIPackageList::save`       | 3475               |
| `PGRD`     | Path grid                    | loadpgrd.cpp `Pathgrid::save`                                                                                                        | 3695               |
| `PROB`     | Probe                        | loadprob.cpp `Probe::save`                                                                                                           | 3972               |
| `RACE`     | Race                         | loadrace.cpp `Race::save`, `RADTstruct::save`                                                                                        | 3784               |
| `REGN`     | Region                       | loadregn.cpp `Region::save`                                                                                                          | 3878               |
| `REPA`     | Repair tool                  | loadrepa.cpp `Repair::save`                                                                                                          | 3932               |
| `SCPT`     | Script                       | loadscpt.cpp `Script::save`                                                                                                          | 4000               |
| `SKIL`     | Skill                        | loadskil.cpp `Skill::save`                                                                                                           | 4028               |
| `SNDG`     | Sound generator              | loadsndg.cpp `SoundGenerator::save`                                                                                                  | 4045               |
| `SOUN`     | Sound                        | loadsoun.cpp `Sound::save`                                                                                                           | 4063               |
| `SPEL`     | Spell                        | loadspel.cpp `Spell::save`, effectlist.cpp `EffectList::save`                                                                        | 4073               |
| `SSCR`     | Start script                 | loadsscr.cpp `StartScript::save`                                                                                                     | 4097               |
| `STAT`     | Static                       | loadstat.cpp `Static::save`                                                                                                          | 4103               |
| `TES3`     | File header                  | loadtes3.cpp `Header::save`                                                                                                          | 4108               |
| `WEAP`     | Weapon                       | loadweap.cpp `Weapon::save`                                                                                                          | 4124               |

Sources and how they rank when they disagree:

1. OpenMW `components/esm3/load*.cpp`, the `save()` functions (user decision, 2026-12-28: for sub-record order, always follow how OpenMW writes the record; it is the more stable rule). They write in a fixed order and are also the primary source for which sub-records are optional, bound or repeated. Where `save()` gives no order (alternatives it never writes together, or sub-records it does not write), the corpus census decides. `save()` differs from the corpus for `APPA`, `PGRD`, `SSCR` and for `UNAM` and `XSOL` in placed references (see the per-type disagreements); the readers accept every order, so OpenMW itself never shows the difference.
2. Corpus census. A one-off script read 63 plugin files (the three English master files and 60 plugins in the local MO2 folder: about 2.2 million placed references, 143 thousand `INFO`, 15 thousand `NPC_`, 11 thousand `CELL`) and counted, for each record type, which sub-record comes first in every pair. The script is not kept in the repository; the counts quoted in this document come from it. This is the order the Construction Set writes; it fills the gaps OpenMW leaves.
3. TES3Edit `wbDefinitionsTES3.pas`. Its record definitions are the weakest source for order: several records list sub-records in a different order than the files contain and some definitions come from Oblivion. It is used to cross-check and its disagreements are listed.
4. tes3cmd `tes3cmd`. It defines no order. `%TYPE_INFO` names the groups it keeps together when it merges (`ARMO.INDX.BNAM.CNAM`, `CLOT.INDX.BNAM.CNAM`, `CREA.DODT.DNAM`, `NPC_.DODT.DNAM`, `FACT.ANAM.INTV`, `INFO.SCVR.INTV.FLTV`, `LEVC.CNAM.INTV`, `LEVI.INAM.INTV`, `CELL.FRMR.*`, `TES3.MAST.DATA`, and the repeating lists `ALCH.ENAM`, `ENCH.ENAM`, `SPEL.ENAM`, `BSGN.NPCS`, `RACE.NPCS`, `CONT.NPCO`, `CREA.NPCO`, `CREA.NPCS`, `NPC_.NPCO`, `NPC_.NPCS`, `REGN.SNAM`, `FACT.RNAM`, `CREA.AI_W`, `CREA.AI_T`, `NPC_.AI_W`, `NPC_.AI_T`). Every one of those groups matches the groups in this document.

## Reading the Tables

Each record type has one table in file order. Columns:

- `#`: the position of the sub-record in the canonical order.
- `Sub-record`: the four-letter name. A row with several names (`AI_W / AI_T / ...`, `QSTN / QSTF / QSTR`) is one slot that the listed names share.
- `Occurrence`: `required` (always written by OpenMW `save()` and always in the corpus), `optional` (omitted when empty or default), `repeats` (the sub-record or its group occurs more than once; with `optional` when it may be absent).
- `Group`: sub-records with the same group name are bound. They are written together, in the order of the rows, and a merge, copy or removal must treat them as one unit. A group name followed by `(one of)` means at most one member is present. `-` means the sub-record stands alone.
- `Content and notes`: what the sub-record holds, and a position hint where the order needs one.

A record whose key is not `NAME` says so in its notes: `INFO` starts with `INAM`, `MGEF` and `SKIL` with `INDX`, `SCPT` with `SCHD`, `LAND` with `INTV`.

## General Rules

- Identity first. The sub-records that identify the record come first, in the order of their table. `DELE` comes after every sub-record the deleted record keeps and is the last sub-record of the record or of the reference group. OpenMW `save()` keeps only the identity sub-records (`NAME DELE`; `NAME DATA DELE` for `CELL` and `PGRD`; `INAM PNAM NNAM DELE` for `INFO`; `INTV DATA DELE` for `LAND`; `NAME INTV DATA DELE` for `LTEX`; `SCHD DELE` for `SCPT`; `FRMR NAME DELE` for a placed reference). Deletions made by the Construction Set can keep more: the corpus has deleted responses that keep `NAME` and deleted references that keep `XSCL`, `ANAM`, `INTV` and others.
- A repeating group repeats as a whole. `INDX BNAM CNAM`, `ANAM INTV`, `SCVR INTV`, `INAM INTV`, `CNAM INTV`, `DODT DNAM`, `MAST DATA` and a placed reference each stay in one piece. A new group goes after the last group of its kind; a member of a group is never inserted away from its group.
- A list keeps its file order. Entries of `NPCO`, `NPCS`, `ENAM`, `RNAM`, `SNAM`, leveled-list entries, `SCVR` conditions and AI packages are order-bearing or at least order-preserving. Only AI package types share one list in no fixed order of type.
- Optional sub-records are placed by the rank of their row in the table, not by the position of their neighbour in one version. A sub-record that is new in one version goes after the last present sub-record whose row is above it in the table and before the first present sub-record whose row is below it.
- Alternatives (`INTV` or `WHGT`, `STRV` or `INTV` or `FLTV`, `INTV` or `FLTV` after `SCVR`, `QSTN` or `QSTF` or `QSTR`) take the single slot of their row.
- Unknown sub-records are not in any table. A writer that meets one keeps it where its source version had it relative to the known sub-records around it.
- The order of records in the file (a `DIAL` followed by its `INFO` records, for example) is a different topic and is not covered here.
- Sizes in the notes are the sizes OpenMW reads and writes for Morrowind content. `NPDT` of an NPC and `WEAT` of a region also have a shorter older form, which `sub_record_schema.cpp` covers.

## Record Orders

### ACTI, Activator

| # | Sub-record | Occurrence | Group | Content and notes |
|--:|------------|------------|-------|-------------------|
| 1 | `NAME`     | required   | -     | Record ID         |
| 2 | `MODL`     | required   | -     | Model             |
| 3 | `FNAM`     | optional   | -     | Name              |
| 4 | `SCRI`     | optional   | -     | Script            |

Source: OpenMW loadacti.cpp `Activator::save`. TES3Edit `wbDefinitionsTES3.pas` line 2022.

### ALCH, Potion

| # | Sub-record | Occurrence        | Group       | Content and notes      |
|--:|------------|-------------------|-------------|------------------------|
| 1 | `NAME`     | required          | -           | Record ID              |
| 2 | `MODL`     | required          | -           | Model                  |
| 3 | `TEXT`     | optional          | -           | Icon                   |
| 4 | `SCRI`     | optional          | -           | Script                 |
| 5 | `FNAM`     | optional          | -           | Name                   |
| 6 | `ALDT`     | required          | -           | Weight, value, flags   |
| 7 | `ENAM`     | optional, repeats | effect list | Effects, 24 bytes each |

Source: OpenMW loadalch.cpp `Potion::save`, effectlist.cpp `EffectList::save`. TES3Edit `wbDefinitionsTES3.pas` line 2226.

- The `ENAM` effects form one list; nothing else is interleaved with them.

Disagreement between sources:

- TES3Edit puts `SCRI` after the effects. OpenMW and 23 corpus potions put it between `TEXT` and `FNAM`.

### APPA, Apparatus

| # | Sub-record | Occurrence | Group | Content and notes            |
|--:|------------|------------|-------|------------------------------|
| 1 | `NAME`     | required   | -     | Record ID                    |
| 2 | `MODL`     | required   | -     | Model                        |
| 3 | `FNAM`     | required   | -     | Name                         |
| 4 | `AADT`     | required   | -     | Type, quality, weight, value |
| 5 | `SCRI`     | optional   | -     | Script                       |
| 6 | `ITEX`     | required   | -     | Icon                         |

Source: OpenMW loadappa.cpp `Apparatus::save`. TES3Edit `wbDefinitionsTES3.pas` line 2252.

Disagreement between sources:

- OpenMW `save()` writes `AADT` before `SCRI`. TES3Edit and all 20 corpus apparatus with a script put `SCRI` before `AADT`; no apparatus of the master files has a script. The table above follows OpenMW (see Sources).

### ARMO, Armor

|  # | Sub-record | Occurrence        | Group      | Content and notes                               |
|---:|------------|-------------------|------------|-------------------------------------------------|
|  1 | `NAME`     | required          | -          | Record ID                                       |
|  2 | `MODL`     | required          | -          | Model                                           |
|  3 | `FNAM`     | optional          | -          | Name                                            |
|  4 | `SCRI`     | optional          | -          | Script                                          |
|  5 | `AODT`     | required          | -          | Type, weight, value, health, enchantment, armor |
|  6 | `ITEX`     | optional          | -          | Icon                                            |
|  7 | `INDX`     | optional, repeats | armor part | Body part index, first member of the part       |
|  8 | `BNAM`     | optional          | armor part | Male part model, follows its `INDX`             |
|  9 | `CNAM`     | optional          | armor part | Female part model, follows its `BNAM` or `INDX` |
| 10 | `ENAM`     | optional          | -          | Enchantment ID, after all parts                 |

Source: OpenMW loadarmo.cpp `Armor::save`, `PartReferenceList::save`. TES3Edit `wbDefinitionsTES3.pas` line 2272.

- A part is `INDX` plus an optional `BNAM` plus an optional `CNAM`. The whole part repeats; `INDX` alone is valid (corpus has `INDX INDX BNAM`). The parts stay together and in file order.
- OpenMW, TES3Edit and the corpus agree on this order, and so does the yampt composition table since M02 was fixed (see Mismatches).

### BODY, Body part

| # | Sub-record | Occurrence | Group | Content and notes               |
|--:|------------|------------|-------|---------------------------------|
| 1 | `NAME`     | required   | -     | Record ID                       |
| 2 | `MODL`     | required   | -     | Model                           |
| 3 | `FNAM`     | optional   | -     | Race                            |
| 4 | `BYDT`     | required   | -     | Part, vampire flag, flags, type |

Source: OpenMW loadbody.cpp `BodyPart::save`. TES3Edit `wbDefinitionsTES3.pas` line 3746.

### BOOK, Book

| # | Sub-record | Occurrence | Group | Content and notes                              |
|--:|------------|------------|-------|------------------------------------------------|
| 1 | `NAME`     | required   | -     | Record ID                                      |
| 2 | `MODL`     | required   | -     | Model                                          |
| 3 | `FNAM`     | optional   | -     | Name                                           |
| 4 | `BKDT`     | required   | -     | Weight, value, scroll flag, skill, enchantment |
| 5 | `SCRI`     | optional   | -     | Script                                         |
| 6 | `ITEX`     | required   | -     | Icon                                           |
| 7 | `TEXT`     | optional   | -     | Book text                                      |
| 8 | `ENAM`     | optional   | -     | Enchantment ID, last                           |

Source: OpenMW loadbook.cpp `Book::save`. TES3Edit `wbDefinitionsTES3.pas` line 2337.

- OpenMW writes an extra `SKIL` after `BKDT` for its own newer format only. Morrowind content has none.

### BSGN, Birthsign

| # | Sub-record | Occurrence        | Group      | Content and notes       |
|--:|------------|-------------------|------------|-------------------------|
| 1 | `NAME`     | required          | -          | Record ID               |
| 2 | `FNAM`     | optional          | -          | Name                    |
| 3 | `TNAM`     | optional          | -          | Texture                 |
| 4 | `DESC`     | optional          | -          | Description             |
| 5 | `NPCS`     | optional, repeats | spell list | Spell ID, 32 bytes each |

Source: OpenMW loadbsgn.cpp `BirthSign::save`, spelllist.cpp `SpellList::save`. TES3Edit `wbDefinitionsTES3.pas` line 2365.

### CELL, Cell, header part

| # | Sub-record | Occurrence | Group                | Content and notes                                                                                 |
|--:|------------|------------|----------------------|---------------------------------------------------------------------------------------------------|
| 1 | `NAME`     | required   | -                    | Record ID                                                                                         |
| 2 | `DATA`     | required   | -                    | Flags, grid X, grid Y                                                                             |
| 3 | `INTV`     | optional   | water level (one of) | Water level as int32; interior only, alternative to `WHGT`                                        |
| 4 | `WHGT`     | optional   | water level (one of) | Water level as float32; interior only, alternative to `INTV`                                      |
| 5 | `AMBI`     | optional   | -                    | Ambient, sunlight, fog colors and fog density; interior                                           |
| 6 | `RGNN`     | optional   | -                    | Region; exterior                                                                                  |
| 7 | `NAM5`     | optional   | -                    | Map color; exterior                                                                               |
| 8 | `NAM0`     | optional   | -                    | Reference counter, after every other header sub-record, directly before the first reference group |

Source: OpenMW loadcell.cpp `Cell::save`, `Cell::loadNameAndData`, `Cell::loadCell`. TES3Edit `wbDefinitionsTES3.pas` line 2375.

- The two water sub-records are alternatives. No corpus cell has both. OpenMW reads either one and always writes `WHGT`.
- No corpus cell has both `AMBI` and `RGNN`. OpenMW writes `WHGT`, then `RGNN` for a cell with the Behave like exterior flag, otherwise `AMBI`. The relative order of `AMBI` and `RGNN` is therefore not fixed by any source.
- A cell whose first reference is a moved reference ends its header at the `MVRF` that opens that reference, not at the `FRMR`.
- The header ends at the first `FRMR` or `MVRF`. The reference groups follow in the same record; see `CELL`, placed reference group.

Disagreement between sources:

- TES3Edit lists `INTV, RGNN, NAM5, WHGT, AMBI` as one flat sequence. For any cell that has only some of them it agrees with the corpus; it differs from OpenMW `save()` only for combinations no corpus cell contains (`WHGT` or `AMBI` together with `RGNN`). OpenMW `loadCell` accepts any order.

### CELL@ref, Cell, placed reference group

|  # | Sub-record | Occurrence | Group           | Content and notes                                                                                                                           |
|---:|------------|------------|-----------------|---------------------------------------------------------------------------------------------------------------------------------------------|
|  1 | `MVRF`     | optional   | moved reference | Moved reference number, 4 bytes; opens the group                                                                                            |
|  2 | `CNDT`     | optional   | moved reference | Destination grid X and Y, 8 bytes; follows `MVRF`                                                                                           |
|  3 | `FRMR`     | required   | -               | Object index, 4 bytes; the key of the group                                                                                                 |
|  4 | `NAME`     | required   | -               | Object ID                                                                                                                                   |
|  5 | `UNAM`     | optional   | -               | Reference blocked                                                                                                                           |
|  6 | `XSCL`     | optional   | -               | Scale                                                                                                                                       |
|  7 | `ANAM`     | optional   | -               | Owner ID; exclusive with `CNAM` and `INDX` in practice                                                                                      |
|  8 | `BNAM`     | optional   | -               | Global variable                                                                                                                             |
|  9 | `CNAM`     | optional   | owner faction   | Owner faction ID                                                                                                                            |
| 10 | `INDX`     | optional   | owner faction   | Faction rank; follows `CNAM`                                                                                                                |
| 11 | `XSOL`     | optional   | -               | Soul                                                                                                                                        |
| 12 | `XCHG`     | optional   | -               | Enchantment charge                                                                                                                          |
| 13 | `INTV`     | optional   | -               | Charge or uses                                                                                                                              |
| 14 | `NAM9`     | optional   | -               | Count                                                                                                                                       |
| 15 | `DODT`     | optional   | teleport        | Door destination position, 24 bytes                                                                                                         |
| 16 | `DNAM`     | optional   | teleport        | Destination cell name; follows `DODT`                                                                                                       |
| 17 | `FLTV`     | optional   | lock            | Lock level                                                                                                                                  |
| 18 | `KNAM`     | optional   | lock            | Key ID; follows `FLTV`                                                                                                                      |
| 19 | `TNAM`     | optional   | -               | Trap ID                                                                                                                                     |
| 20 | `DELE`     | optional   | deletion        | Deleted reference; takes the place of `DATA`, which a deleted reference does not have                                                       |
| 21 | `DATA`     | required   | -               | Position and rotation, 24 bytes; absent in a deleted reference                                                                              |
| 22 | `NAM0`     | optional   | -               | Marker between the persistent and the temporary references; follows the `DATA` of the last persistent reference and belongs to no reference |

Source: OpenMW cellref.cpp `CellRef::save`, `loadDataImpl`; loadcell.cpp `Cell::getNextRef`, `saveTempMarker`. TES3Edit `wbDefinitionsTES3.pas` line 2413 (inside CELL).

- The group starts at `FRMR`, or at `MVRF` when the reference is a moved one, and ends before the next `FRMR` or `MVRF`. `MVRF` and `CNDT` precede their `FRMR`; they never follow a `DATA`.
- `NAM0` inside the reference list is not a sub-record of a reference. OpenMW skips it on load and `saveTempMarker` writes it between the two reference sections only when the temporary count is not zero.
- A deleted reference is `FRMR NAME DELE` in OpenMW `save()`. Corpus deleted references can keep the sub-records the Construction Set had (`XSCL`, `ANAM`, `XCHG`, `INTV`, `NAM9`, `FLTV` come before the `DELE`) and have no `DATA`.
- Corpus order is the Construction Set order. Corpus data over 2.2 million references has no pair seen in both orders.

Disagreement between sources:

- `UNAM`: OpenMW `save()` writes it after `TNAM`, directly before `DATA`. The corpus puts it directly after `NAME` (21 references; before `XSCL`, `DODT`, `DNAM` and `DATA`). The table follows the corpus.
- `XSOL`: OpenMW `save()` writes it before `CNAM` and `INDX`. The corpus has 9 references with `CNAM INDX` before `XSOL` and none the other way. The table follows the corpus.
- TES3Edit's reference list has a different order (`XSCL, DELE, DODT, DNAM, FLTV, KNAM, TNAM, UNAM, ANAM, BNAM, XCHG, NAM9, XSOL, DATA`) and omits `CNAM`, `INDX`, `INTV`, `MVRF` and `CNDT`. It is not usable as an order source for references.
- tes3cmd treats every sub-record after an `FRMR` as a member of its group (`CELL.FRMR.*`).

### CLAS, Class

| # | Sub-record | Occurrence | Group | Content and notes                         |
|--:|------------|------------|-------|-------------------------------------------|
| 1 | `NAME`     | required   | -     | Record ID                                 |
| 2 | `FNAM`     | optional   | -     | Name                                      |
| 3 | `CLDT`     | required   | -     | Attributes, specialization, skills, flags |
| 4 | `DESC`     | optional   | -     | Description                               |

Source: OpenMW loadclas.cpp `Class::save`. TES3Edit `wbDefinitionsTES3.pas` line 2475.

- OpenMW writes `ATTR`, `MASK` and `MISK` after `CLDT` for its own newer format only.

### CLOT, Clothing

|  # | Sub-record | Occurrence        | Group         | Content and notes                               |
|---:|------------|-------------------|---------------|-------------------------------------------------|
|  1 | `NAME`     | required          | -             | Record ID                                       |
|  2 | `MODL`     | required          | -             | Model                                           |
|  3 | `FNAM`     | optional          | -             | Name                                            |
|  4 | `CTDT`     | required          | -             | Type, weight, value, enchantment                |
|  5 | `SCRI`     | optional          | -             | Script                                          |
|  6 | `ITEX`     | required          | -             | Icon                                            |
|  7 | `INDX`     | optional, repeats | clothing part | Body part index, first member of the part       |
|  8 | `BNAM`     | optional          | clothing part | Male part model, follows its `INDX`             |
|  9 | `CNAM`     | optional          | clothing part | Female part model, follows its `BNAM` or `INDX` |
| 10 | `ENAM`     | optional          | -             | Enchantment ID, after all parts                 |

Source: OpenMW loadclot.cpp `Clothing::save`, loadarmo.cpp `PartReferenceList::save`. TES3Edit `wbDefinitionsTES3.pas` line 2498.

- Parts behave as in `ARMO`.

Disagreement between sources:

- TES3Edit puts `SCRI` last. OpenMW and the corpus (107 clothing items with a script) put it between `CTDT` and `ITEX`.

### CONT, Container

| # | Sub-record | Occurrence        | Group     | Content and notes                                   |
|--:|------------|-------------------|-----------|-----------------------------------------------------|
| 1 | `NAME`     | required          | -         | Record ID                                           |
| 2 | `MODL`     | required          | -         | Model                                               |
| 3 | `FNAM`     | optional          | -         | Name                                                |
| 4 | `CNDT`     | required          | -         | Weight                                              |
| 5 | `FLAG`     | required          | -         | Flags                                               |
| 6 | `SCRI`     | optional          | -         | Script                                              |
| 7 | `NPCO`     | optional, repeats | inventory | Count (int32) and item ID (32 bytes), 36 bytes each |

Source: OpenMW loadcont.cpp `Container::save`, `InventoryList::save`. TES3Edit `wbDefinitionsTES3.pas` line 2539.

Disagreement between sources:

- TES3Edit has no `SCRI` for containers. OpenMW and 490 corpus containers put it between `FLAG` and `NPCO`.

### CREA, Creature

|  # | Sub-record                                 | Occurrence        | Group           | Content and notes                                            |
|---:|--------------------------------------------|-------------------|-----------------|--------------------------------------------------------------|
|  1 | `NAME`                                     | required          | -               | Record ID                                                    |
|  2 | `MODL`                                     | required          | -               | Model                                                        |
|  3 | `CNAM`                                     | optional          | -               | Original creature ID                                         |
|  4 | `FNAM`                                     | optional          | -               | Name                                                         |
|  5 | `SCRI`                                     | optional          | -               | Script                                                       |
|  6 | `NPDT`                                     | required          | -               | Creature data, 96 bytes                                      |
|  7 | `FLAG`                                     | required          | -               | Flags and blood type                                         |
|  8 | `XSCL`                                     | optional          | -               | Scale; present only when not 1.0                             |
|  9 | `NPCO`                                     | optional, repeats | inventory       | Count and item ID, 36 bytes each                             |
| 10 | `NPCS`                                     | optional, repeats | spell list      | Spell ID, 32 bytes each                                      |
| 11 | `AIDT`                                     | required          | -               | AI data, 12 bytes                                            |
| 12 | `DODT`                                     | optional, repeats | travel service  | Travel destination position, 24 bytes                        |
| 13 | `DNAM`                                     | optional          | travel service  | Destination cell name; follows its `DODT`                    |
| 14 | `AI_W` / `AI_T` / `AI_F` / `AI_E` / `AI_A` | optional, repeats | AI package list | Wander, travel, follow, escort, activate; any order, any mix |
| 15 | `CNDT`                                     | optional          | AI package      | Target cell name; follows an `AI_E` or `AI_F`                |

Source: OpenMW loadcrea.cpp `Creature::save`; spelllist.cpp `SpellList::save`; transport.cpp `Transport::save`; aipackage.cpp `AIPackageList::save`. TES3Edit `wbDefinitionsTES3.pas` line 2596.

- The AI package types share one list. Their relative order is the package order of the creature and is not fixed (the corpus has `AI_F` before `AI_W` and `AI_W` before `AI_F`).
- `DODT` with its optional `DNAM` forms one travel service; several services repeat as pairs. The services sit between `AIDT` and the first AI package.
- Two corpus creatures have `NPCS` before `NPCO` and two have `AIDT` before `NPCO`. Every other creature follows the table.

Disagreement between sources:

- TES3Edit places `XSCL` twice, as a byte array after `FLAG` and as a float after the AI packages. OpenMW and 380 corpus creatures put it after `FLAG` and before `NPCO`.
- TES3Edit has no `CNDT` for creatures; OpenMW writes it after `AI_E` and `AI_F`.

### DIAL, Dialogue topic

| # | Sub-record | Occurrence | Group | Content and notes  |
|--:|------------|------------|-------|--------------------|
| 1 | `NAME`     | required   | -     | Record ID          |
| 2 | `DATA`     | required   | -     | Topic type, 1 byte |

Source: OpenMW loaddial.cpp `Dialogue::save`. TES3Edit `wbDefinitionsTES3.pas` line 2741.

- The `INFO` records of a topic follow the `DIAL` record in the file as separate records. Their order is the response order and is also stored in the `PNAM` and `NNAM` links; it is not a sub-record order.

### DOOR, Door

| # | Sub-record | Occurrence | Group | Content and notes |
|--:|------------|------------|-------|-------------------|
| 1 | `NAME`     | required   | -     | Record ID         |
| 2 | `MODL`     | required   | -     | Model             |
| 3 | `FNAM`     | optional   | -     | Name              |
| 4 | `SCRI`     | optional   | -     | Script            |
| 5 | `SNAM`     | optional   | -     | Open sound ID     |
| 6 | `ANAM`     | optional   | -     | Close sound ID    |

Source: OpenMW loaddoor.cpp `Door::save`. TES3Edit `wbDefinitionsTES3.pas` line 2785.

Disagreement between sources:

- TES3Edit adds a `SCIP` script source that Morrowind content never contains.

### ENCH, Enchantment

| # | Sub-record | Occurrence        | Group       | Content and notes         |
|--:|------------|-------------------|-------------|---------------------------|
| 1 | `NAME`     | required          | -           | Record ID                 |
| 2 | `ENDT`     | required          | -           | Type, cost, charge, flags |
| 3 | `ENAM`     | optional, repeats | effect list | Effects, 24 bytes each    |

Source: OpenMW loadench.cpp `Enchantment::save`, effectlist.cpp `EffectList::save`. TES3Edit `wbDefinitionsTES3.pas` line 2831.

### FACT, Faction

| # | Sub-record | Occurrence        | Group     | Content and notes                               |
|--:|------------|-------------------|-----------|-------------------------------------------------|
| 1 | `NAME`     | required          | -         | Record ID                                       |
| 2 | `FNAM`     | optional          | -         | Name                                            |
| 3 | `RNAM`     | optional, repeats | rank list | Rank name, 32 bytes each, 10 at most            |
| 4 | `FADT`     | required          | -         | Attributes, rank data, skills, flags, 240 bytes |
| 5 | `ANAM`     | optional, repeats | reaction  | Other faction ID                                |
| 6 | `INTV`     | optional, repeats | reaction  | Reaction value (int32); follows its `ANAM`      |

Source: OpenMW loadfact.cpp `Faction::save`, `FADTstruct::save`. TES3Edit `wbDefinitionsTES3.pas` line 2869.

- A reaction is `ANAM` followed by `INTV`. The pair repeats.
- All rank names come before `FADT`; all reactions come after it.
- OpenMW writes `ATTR` and `SKIL` after `FADT` for its own newer format only.

### GLOB, Global variable

| # | Sub-record | Occurrence | Group | Content and notes                   |
|--:|------------|------------|-------|-------------------------------------|
| 1 | `NAME`     | required   | -     | Record ID                           |
| 2 | `FNAM`     | required   | -     | Type, one character (`s`, `l`, `f`) |
| 3 | `FLTV`     | required   | -     | Value, always stored as float32     |

Source: OpenMW loadglob.cpp `Global::save`, variantimp.cpp `writeESMVariantValue`. TES3Edit `wbDefinitionsTES3.pas` line 2941.

### GMST, Game setting

| # | Sub-record | Occurrence | Group          | Content and notes |
|--:|------------|------------|----------------|-------------------|
| 1 | `NAME`     | required   | -              | Record ID         |
| 2 | `STRV`     | optional   | value (one of) | String value      |
| 3 | `INTV`     | optional   | value (one of) | Integer value     |
| 4 | `FLTV`     | optional   | value (one of) | Float value       |

Source: OpenMW loadgmst.cpp `GameSetting::save`, variantimp.cpp `writeESMVariantValue`. TES3Edit `wbDefinitionsTES3.pas` line 2951.

- Exactly one of the three value sub-records follows `NAME`. 114 settings in the master files have none (empty value); the corpus has no setting with two.

### INFO, Dialogue response

|  # | Sub-record               | Occurrence        | Group                 | Content and notes                                                        |
|---:|--------------------------|-------------------|-----------------------|--------------------------------------------------------------------------|
|  1 | `INAM`                   | required          | -                     | Response ID                                                              |
|  2 | `PNAM`                   | required          | -                     | Previous response ID                                                     |
|  3 | `NNAM`                   | required          | -                     | Next response ID                                                         |
|  4 | `DATA`                   | required          | -                     | Type, disposition, rank, gender, PC rank, 12 bytes                       |
|  5 | `ONAM`                   | optional          | -                     | Speaker (actor) ID                                                       |
|  6 | `RNAM`                   | optional          | -                     | Speaker race                                                             |
|  7 | `CNAM`                   | optional          | -                     | Speaker class                                                            |
|  8 | `FNAM`                   | optional          | -                     | Speaker faction                                                          |
|  9 | `ANAM`                   | optional          | -                     | Cell                                                                     |
| 10 | `DNAM`                   | optional          | -                     | Player faction                                                           |
| 11 | `SNAM`                   | optional          | -                     | Sound file                                                               |
| 12 | `NAME`                   | optional          | -                     | Response text                                                            |
| 13 | `SCVR`                   | optional, repeats | condition             | Condition rule string, e.g. `1A` plus function and variable              |
| 14 | `INTV`                   | optional          | condition             | Integer comparison value, directly after its `SCVR`                      |
| 15 | `FLTV`                   | optional          | condition             | Float comparison value, directly after its `SCVR`; alternative to `INTV` |
| 16 | `BNAM`                   | optional          | -                     | Result script text                                                       |
| 17 | `QSTN` / `QSTF` / `QSTR` | optional          | journal flag (one of) | Journal name, finished or restart marker, 1 byte                         |

Source: OpenMW loadinfo.cpp `DialInfo::save`, dialoguecondition.cpp `DialogueCondition::save`. TES3Edit `wbDefinitionsTES3.pas` line 2752.

- A condition is `SCVR` followed by exactly one of `INTV` or `FLTV`. In the corpus every `SCVR` is followed by its value (36616 `INTV`, 40 `FLTV`). The conditions repeat as pairs and keep their file order, which is the rule order.
- At most one of `QSTN`, `QSTF`, `QSTR` is present. Every corpus response with a quest flag places it after `NAME`. No corpus response has both a quest flag and `BNAM`; OpenMW writes `BNAM` first.
- A deleted response is `INAM PNAM NNAM DELE` in OpenMW `save()`; the 4 deleted corpus responses keep their `NAME` before the `DELE`.

Disagreement between sources:

- TES3Edit lists `NAME` before `SNAM` and lists the quest markers before the conditions. OpenMW and the corpus (11853 responses with a sound) put `SNAM` before `NAME` and the quest marker last. The table follows the corpus.

### INGR, Ingredient

| # | Sub-record | Occurrence | Group | Content and notes                          |
|--:|------------|------------|-------|--------------------------------------------|
| 1 | `NAME`     | required   | -     | Record ID                                  |
| 2 | `MODL`     | required   | -     | Model                                      |
| 3 | `FNAM`     | optional   | -     | Name                                       |
| 4 | `IRDT`     | required   | -     | Weight, value, effects, skills, attributes |
| 5 | `SCRI`     | optional   | -     | Script                                     |
| 6 | `ITEX`     | required   | -     | Icon                                       |

Source: OpenMW loadingr.cpp `Ingredient::save`. TES3Edit `wbDefinitionsTES3.pas` line 3255.

- OpenMW writes `ENID`, `ENSK` and `ENAT` after `IRDT` for its own newer format only.

Disagreement between sources:

- TES3Edit puts `ITEX` before `SCRI`. OpenMW and the 78 corpus ingredients with a script put `SCRI` before `ITEX`.

### LAND, Landscape

| # | Sub-record | Occurrence | Group | Content and notes     |
|--:|------------|------------|-------|-----------------------|
| 1 | `INTV`     | required   | -     | Grid X and Y, 8 bytes |
| 2 | `DATA`     | required   | -     | Data type flags       |
| 3 | `VNML`     | optional   | -     | Vertex normals        |
| 4 | `VHGT`     | optional   | -     | Height map            |
| 5 | `WNAM`     | optional   | -     | Low-resolution map    |
| 6 | `VCLR`     | optional   | -     | Vertex colors         |
| 7 | `VTEX`     | optional   | -     | Texture indices       |

Source: OpenMW loadland.cpp `Land::save`. TES3Edit `wbDefinitionsTES3.pas` line 3279 and 3296.

- The order is fixed. Each data sub-record is present only when its flag in `DATA` is set.
- A deleted landscape is `INTV DATA DELE`.

Disagreement between sources:

- TES3Edit has no `INTV` and no `WNAM` and lists a `VTXT` layer array that Morrowind content never contains (Oblivion definition). Order of the others agrees.

### LEVC, Leveled creature list

| # | Sub-record | Occurrence        | Group      | Content and notes                          |
|--:|------------|-------------------|------------|--------------------------------------------|
| 1 | `NAME`     | required          | -          | Record ID                                  |
| 2 | `DATA`     | required          | -          | Flags                                      |
| 3 | `NNAM`     | required          | -          | Chance none                                |
| 4 | `INDX`     | required          | -          | Entry count                                |
| 5 | `CNAM`     | optional, repeats | list entry | Creature ID                                |
| 6 | `INTV`     | optional, repeats | list entry | Required level (int16); follows its `CNAM` |

Source: OpenMW loadlevlist.cpp `LevelledListBase::save`. TES3Edit `wbDefinitionsTES3.pas` line 3379.

- An entry is `CNAM` followed by `INTV`. The pair repeats; the entries keep their file order.

### LEVI, Leveled item list

| # | Sub-record | Occurrence        | Group      | Content and notes                          |
|--:|------------|-------------------|------------|--------------------------------------------|
| 1 | `NAME`     | required          | -          | Record ID                                  |
| 2 | `DATA`     | required          | -          | Flags                                      |
| 3 | `NNAM`     | required          | -          | Chance none                                |
| 4 | `INDX`     | required          | -          | Entry count                                |
| 5 | `INAM`     | optional, repeats | list entry | Item ID                                    |
| 6 | `INTV`     | optional, repeats | list entry | Required level (int16); follows its `INAM` |

Source: OpenMW loadlevlist.cpp `LevelledListBase::save`. TES3Edit `wbDefinitionsTES3.pas` line 3395.

- An entry is `INAM` followed by `INTV`. The pair repeats; the entries keep their file order.

### LIGH, Light

| # | Sub-record | Occurrence | Group | Content and notes                         |
|--:|------------|------------|-------|-------------------------------------------|
| 1 | `NAME`     | required   | -     | Record ID                                 |
| 2 | `MODL`     | required   | -     | Model                                     |
| 3 | `FNAM`     | optional   | -     | Name                                      |
| 4 | `ITEX`     | optional   | -     | Icon                                      |
| 5 | `LHDT`     | required   | -     | Weight, value, time, radius, color, flags |
| 6 | `SCRI`     | optional   | -     | Script                                    |
| 7 | `SNAM`     | optional   | -     | Sound ID                                  |

Source: OpenMW loadligh.cpp `Light::save`. TES3Edit `wbDefinitionsTES3.pas` line 3339.

Disagreement between sources:

- TES3Edit lists a `SCPT` script source that Morrowind content never contains.

### LOCK, Lockpick

| # | Sub-record | Occurrence | Group | Content and notes            |
|--:|------------|------------|-------|------------------------------|
| 1 | `NAME`     | required   | -     | Record ID                    |
| 2 | `MODL`     | required   | -     | Model                        |
| 3 | `FNAM`     | optional   | -     | Name                         |
| 4 | `LKDT`     | required   | -     | Weight, value, quality, uses |
| 5 | `SCRI`     | optional   | -     | Script                       |
| 6 | `ITEX`     | required   | -     | Icon                         |

Source: OpenMW loadlock.cpp `Lockpick::save`. TES3Edit `wbDefinitionsTES3.pas` line 3952.

Disagreement between sources:

- TES3Edit puts `ITEX` before `SCRI`. OpenMW writes `SCRI` before `ITEX`. The corpus has one lockpick with a script, and it follows OpenMW.

### LTEX, Landscape texture

| # | Sub-record | Occurrence | Group | Content and notes     |
|--:|------------|------------|-------|-----------------------|
| 1 | `NAME`     | required   | -     | Record ID             |
| 2 | `INTV`     | required   | -     | Texture index (int32) |
| 3 | `DATA`     | required   | -     | Texture file name     |

Source: OpenMW loadltex.cpp `LandTexture::save`. TES3Edit `wbDefinitionsTES3.pas` line 3373.

- A deleted texture is `NAME INTV DATA DELE`.

### MGEF, Magic effect

|  # | Sub-record | Occurrence | Group | Content and notes                                 |
|---:|------------|------------|-------|---------------------------------------------------|
|  1 | `INDX`     | required   | -     | Effect index (int32), the key; there is no `NAME` |
|  2 | `MEDT`     | required   | -     | School, cost, flags, color, speed, size           |
|  3 | `ITEX`     | optional   | -     | Icon                                              |
|  4 | `PTEX`     | optional   | -     | Particle texture                                  |
|  5 | `BSND`     | optional   | -     | Bolt sound ID                                     |
|  6 | `CSND`     | optional   | -     | Cast sound ID                                     |
|  7 | `HSND`     | optional   | -     | Hit sound ID                                      |
|  8 | `ASND`     | optional   | -     | Area sound ID                                     |
|  9 | `CVFX`     | optional   | -     | Cast visual effect ID                             |
| 10 | `BVFX`     | optional   | -     | Bolt visual effect ID                             |
| 11 | `HVFX`     | optional   | -     | Hit visual effect ID                              |
| 12 | `AVFX`     | optional   | -     | Area visual effect ID                             |
| 13 | `DESC`     | optional   | -     | Description                                       |

Source: OpenMW loadmgef.cpp `MagicEffect::save`. TES3Edit `wbDefinitionsTES3.pas` line 3411.

Disagreement between sources:

- TES3Edit lists the four visual effects before the four sounds. OpenMW and the 16 corpus effects that have both put the sounds first. The table follows the corpus.

### MISC, Miscellaneous item

| # | Sub-record | Occurrence | Group | Content and notes      |
|--:|------------|------------|-------|------------------------|
| 1 | `NAME`     | required   | -     | Record ID              |
| 2 | `MODL`     | required   | -     | Model                  |
| 3 | `FNAM`     | optional   | -     | Name                   |
| 4 | `MCDT`     | required   | -     | Weight, value, unknown |
| 5 | `SCRI`     | optional   | -     | Script                 |
| 6 | `ITEX`     | required   | -     | Icon                   |

Source: OpenMW loadmisc.cpp `Miscellaneous::save`. TES3Edit `wbDefinitionsTES3.pas` line 3455.

Disagreement between sources:

- TES3Edit adds an `ENAM`; Morrowind content never contains one.

### NPC_, Non-player character

|  # | Sub-record                                 | Occurrence        | Group           | Content and notes                                            |
|---:|--------------------------------------------|-------------------|-----------------|--------------------------------------------------------------|
|  1 | `NAME`                                     | required          | -               | Record ID                                                    |
|  2 | `MODL`                                     | optional          | -               | Model                                                        |
|  3 | `FNAM`                                     | optional          | -               | Name                                                         |
|  4 | `RNAM`                                     | required          | -               | Race ID                                                      |
|  5 | `CNAM`                                     | required          | -               | Class ID                                                     |
|  6 | `ANAM`                                     | required          | -               | Faction ID                                                   |
|  7 | `BNAM`                                     | required          | -               | Head model ID                                                |
|  8 | `KNAM`                                     | required          | -               | Hair model ID                                                |
|  9 | `SCRI`                                     | optional          | -               | Script                                                       |
| 10 | `NPDT`                                     | required          | -               | NPC data, 52 bytes, or 12 bytes for autocalculated stats     |
| 11 | `FLAG`                                     | required          | -               | Flags and blood type                                         |
| 12 | `NPCO`                                     | optional, repeats | inventory       | Count and item ID, 36 bytes each                             |
| 13 | `NPCS`                                     | optional, repeats | spell list      | Spell ID, 32 bytes each                                      |
| 14 | `AIDT`                                     | required          | -               | AI data, 12 bytes                                            |
| 15 | `DODT`                                     | optional, repeats | travel service  | Travel destination position, 24 bytes                        |
| 16 | `DNAM`                                     | optional          | travel service  | Destination cell name; follows its `DODT`                    |
| 17 | `AI_W` / `AI_T` / `AI_F` / `AI_E` / `AI_A` | optional, repeats | AI package list | Wander, travel, follow, escort, activate; any order, any mix |
| 18 | `CNDT`                                     | optional          | AI package      | Target cell name; follows an `AI_E` or `AI_F`                |

Source: OpenMW loadnpc.cpp `NPC::save`; spelllist.cpp `SpellList::save`; transport.cpp `Transport::save`; aipackage.cpp `AIPackageList::save`. TES3Edit `wbDefinitionsTES3.pas` line 3475.

- The AI package types share one list and keep the order of the package list (the corpus has `AI_W AI_F`, `AI_F AI_W` and `AI_T AI_W AI_T AI_W`).
- `DODT` with its optional `DNAM` forms one travel service; several services repeat as pairs (corpus has four in a row). The services sit between `AIDT` and the first AI package.
- OpenMW writes `ATTR` and `SKIL` after `NPDT` for its own newer format only.
- One corpus NPC has `AIDT` before `NPCO`. Every other NPC follows the table.

Disagreement between sources:

- TES3Edit places `CNDT` between `AI_E` and `AI_A` and `XSCL` last. The corpus never has `XSCL` on an NPC, and `CNDT` follows its `AI_E` or `AI_F`.

### PGRD, Path grid

| # | Sub-record | Occurrence | Group | Content and notes                                |
|--:|------------|------------|-------|--------------------------------------------------|
| 1 | `NAME`     | required   | -     | Cell name                                        |
| 2 | `DATA`     | required   | -     | Grid X and Y, granularity, point count, 12 bytes |
| 3 | `PGRP`     | optional   | -     | Points, 16 bytes each                            |
| 4 | `PGRC`     | optional   | -     | Connections, 4 bytes each                        |

Source: OpenMW loadpgrd.cpp `Pathgrid::save`. TES3Edit `wbDefinitionsTES3.pas` line 3695.

- `PGRP` is absent when the grid has no points; `PGRC` is absent when it has no connections.

Disagreement between sources:

- OpenMW `save()` writes `NAME` before `DATA`. TES3Edit, all 6199 corpus path grids and all 1386 path grids of the master files put `DATA` before `NAME`. The table follows OpenMW (see Sources). OpenMW's loader accepts either order.

### PROB, Probe

| # | Sub-record | Occurrence | Group | Content and notes            |
|--:|------------|------------|-------|------------------------------|
| 1 | `NAME`     | required   | -     | Record ID                    |
| 2 | `MODL`     | required   | -     | Model                        |
| 3 | `FNAM`     | optional   | -     | Name                         |
| 4 | `PBDT`     | required   | -     | Weight, value, quality, uses |
| 5 | `SCRI`     | optional   | -     | Script                       |
| 6 | `ITEX`     | required   | -     | Icon                         |

Source: OpenMW loadprob.cpp `Probe::save`. TES3Edit `wbDefinitionsTES3.pas` line 3972.

Disagreement between sources:

- TES3Edit puts `ITEX` before `SCRI`. OpenMW writes `SCRI` before `ITEX`. The corpus has one probe with a script, and it follows OpenMW.

### RACE, Race

| # | Sub-record | Occurrence        | Group      | Content and notes                                             |
|--:|------------|-------------------|------------|---------------------------------------------------------------|
| 1 | `NAME`     | required          | -          | Record ID                                                     |
| 2 | `FNAM`     | optional          | -          | Name                                                          |
| 3 | `RADT`     | required          | -          | Skill bonuses, attributes, heights, weights, flags, 140 bytes |
| 4 | `NPCS`     | optional, repeats | spell list | Power or ability spell ID, 32 bytes each                      |
| 5 | `DESC`     | optional          | -          | Description                                                   |

Source: OpenMW loadrace.cpp `Race::save`, `RADTstruct::save`. TES3Edit `wbDefinitionsTES3.pas` line 3784.

- The spell list comes before `DESC`. OpenMW writes `SKIL` and `ATTR` after `RADT` for its own newer format only.

Disagreement between sources:

- TES3Edit defines a Fallout/Oblivion style race (`VNAM`, `DNAM`, `HNAM`, `ENAM`) and cannot be used for this record.

### REGN, Region

| # | Sub-record | Occurrence        | Group      | Content and notes                             |
|--:|------------|-------------------|------------|-----------------------------------------------|
| 1 | `NAME`     | required          | -          | Record ID                                     |
| 2 | `FNAM`     | optional          | -          | Name                                          |
| 3 | `WEAT`     | required          | -          | Weather chances, 8 or 10 bytes                |
| 4 | `BNAM`     | optional          | -          | Sleep creature list ID                        |
| 5 | `CNAM`     | required          | -          | Map color, 4 bytes                            |
| 6 | `SNAM`     | optional, repeats | sound list | Sound ID (32 bytes) and chance, 33 bytes each |

Source: OpenMW loadregn.cpp `Region::save`. TES3Edit `wbDefinitionsTES3.pas` line 3878.

### REPA, Repair tool

| # | Sub-record | Occurrence | Group | Content and notes            |
|--:|------------|------------|-------|------------------------------|
| 1 | `NAME`     | required   | -     | Record ID                    |
| 2 | `MODL`     | required   | -     | Model                        |
| 3 | `FNAM`     | optional   | -     | Name                         |
| 4 | `RIDT`     | required   | -     | Weight, value, uses, quality |
| 5 | `SCRI`     | optional   | -     | Script                       |
| 6 | `ITEX`     | required   | -     | Icon                         |

Source: OpenMW loadrepa.cpp `Repair::save`. TES3Edit `wbDefinitionsTES3.pas` line 3932.

Disagreement between sources:

- TES3Edit puts `ITEX` before `SCRI`. OpenMW writes `SCRI` before `ITEX`. The corpus has two repair tools with a script, and both follow OpenMW.

### SCPT, Script

| # | Sub-record | Occurrence | Group | Content and notes                                              |
|--:|------------|------------|-------|----------------------------------------------------------------|
| 1 | `SCHD`     | required   | -     | Name, variable counts, data size, 52 bytes; there is no `NAME` |
| 2 | `SCVR`     | optional   | -     | Local variable names, absent when the script has none          |
| 3 | `SCDT`     | required   | -     | Compiled bytecode                                              |
| 4 | `SCTX`     | optional   | -     | Script source text                                             |

Source: OpenMW loadscpt.cpp `Script::save`. TES3Edit `wbDefinitionsTES3.pas` line 4000.

- A deleted script is `SCHD DELE`.

### SKIL, Skill

| # | Sub-record | Occurrence | Group | Content and notes                                |
|--:|------------|------------|-------|--------------------------------------------------|
| 1 | `INDX`     | required   | -     | Skill index (int32), the key; there is no `NAME` |
| 2 | `SKDT`     | required   | -     | Attribute, specialization, use values, 24 bytes  |
| 3 | `DESC`     | optional   | -     | Description                                      |

Source: OpenMW loadskil.cpp `Skill::save`. TES3Edit `wbDefinitionsTES3.pas` line 4028.

### SNDG, Sound generator

| # | Sub-record | Occurrence | Group | Content and notes  |
|--:|------------|------------|-------|--------------------|
| 1 | `NAME`     | required   | -     | Record ID          |
| 2 | `DATA`     | required   | -     | Sound type (int32) |
| 3 | `CNAM`     | optional   | -     | Creature ID        |
| 4 | `SNAM`     | optional   | -     | Sound ID           |

Source: OpenMW loadsndg.cpp `SoundGenerator::save`. TES3Edit `wbDefinitionsTES3.pas` line 4045.

Disagreement between sources:

- TES3Edit lists `SNAM` before `CNAM`. OpenMW and the 707 corpus generators that have both put `CNAM` first.

### SOUN, Sound

| # | Sub-record | Occurrence | Group | Content and notes                             |
|--:|------------|------------|-------|-----------------------------------------------|
| 1 | `NAME`     | required   | -     | Record ID                                     |
| 2 | `FNAM`     | optional   | -     | Sound file                                    |
| 3 | `DATA`     | required   | -     | Volume, minimum range, maximum range, 3 bytes |

Source: OpenMW loadsoun.cpp `Sound::save`. TES3Edit `wbDefinitionsTES3.pas` line 4063.

### SPEL, Spell

| # | Sub-record | Occurrence        | Group       | Content and notes      |
|--:|------------|-------------------|-------------|------------------------|
| 1 | `NAME`     | required          | -           | Record ID              |
| 2 | `FNAM`     | optional          | -           | Name                   |
| 3 | `SPDT`     | required          | -           | Type, cost, flags      |
| 4 | `ENAM`     | optional, repeats | effect list | Effects, 24 bytes each |

Source: OpenMW loadspel.cpp `Spell::save`, effectlist.cpp `EffectList::save`. TES3Edit `wbDefinitionsTES3.pas` line 4073.

- TES3Edit lists `ENAM` as an opaque byte array; the order agrees.

### SSCR, Start script

| # | Sub-record | Occurrence | Group | Content and notes    |
|--:|------------|------------|-------|----------------------|
| 1 | `NAME`     | required   | -     | Record ID            |
| 2 | `DATA`     | required   | -     | Script name (string) |

Source: OpenMW loadsscr.cpp `StartScript::save`. TES3Edit `wbDefinitionsTES3.pas` line 4097.

- A deleted start script is `NAME DELE` in OpenMW `save()`.

Disagreement between sources:

- OpenMW `save()` writes `NAME` before `DATA`. TES3Edit, all 8 corpus start scripts and all 4 start scripts of the master files put `DATA` before `NAME`. The table follows OpenMW (see Sources). OpenMW's loader accepts either order.

### STAT, Static

| # | Sub-record | Occurrence | Group | Content and notes |
|--:|------------|------------|-------|-------------------|
| 1 | `NAME`     | required   | -     | Record ID         |
| 2 | `MODL`     | required   | -     | Model             |

Source: OpenMW loadstat.cpp `Static::save`. TES3Edit `wbDefinitionsTES3.pas` line 4103.

### TES3, File header

| # | Sub-record | Occurrence        | Group  | Content and notes                                                                       |
|--:|------------|-------------------|--------|-----------------------------------------------------------------------------------------|
| 1 | `HEDR`     | required          | -      | Version, file type, author (32 bytes), description (256 bytes), record count, 300 bytes |
| 2 | `MAST`     | optional, repeats | master | Master file name                                                                        |
| 3 | `DATA`     | optional, repeats | master | Master file size (int64); follows its `MAST`                                            |

Source: OpenMW loadtes3.cpp `Header::save`. TES3Edit `wbDefinitionsTES3.pas` line 4108.

- Each master is `MAST` followed by `DATA`. The pairs keep the master order, which is the load order of the masters and decides the high byte of every object index.
- OpenMW writes a leading `FORM` for its own newer format only.

### WEAP, Weapon

| # | Sub-record | Occurrence | Group | Content and notes                                                  |
|--:|------------|------------|-------|--------------------------------------------------------------------|
| 1 | `NAME`     | required   | -     | Record ID                                                          |
| 2 | `MODL`     | required   | -     | Model                                                              |
| 3 | `FNAM`     | optional   | -     | Name                                                               |
| 4 | `WPDT`     | required   | -     | Type, weight, value, health, speed, reach, damage, flags, 32 bytes |
| 5 | `SCRI`     | optional   | -     | Script                                                             |
| 6 | `ITEX`     | required   | -     | Icon                                                               |
| 7 | `ENAM`     | optional   | -     | Enchantment ID                                                     |

Source: OpenMW loadweap.cpp `Weapon::save`. TES3Edit `wbDefinitionsTES3.pas` line 4124.

Disagreement between sources:

- TES3Edit puts `SCRI` last. OpenMW and the 126 corpus weapons with a script put it between `WPDT` and `ITEX`.

## Mismatches With yampt

Compared with the only per-type order table in yampt, `record_composition` in `yampt.core/source/decoder/sub_record_schema.cpp` (`build_compositions`), and with `docs/dev/reference/record-schemas.md`, which repeats it. No other table in `yampt.core` fixes a sub-record position: `record_behavior.cpp` rules carry flags, keys and groups, not positions, and the merge writes sub-records by manipulating the version sequences. The table is used for the order of rows in the record view (`view_tree_model_t::sort_rows_by_canonical_order`, which skips `CELL`) and by the merge matrix test builder (`merge_matrix_record_builder.cpp`, which writes the synthetic records in composition order). M01 to M08 are settled: M02 to M06 are fixed in the composition table and M01, M07 and M08 in this document, which now follows OpenMW; the rows stay for their ids, and the paragraph after the table gives the evidence.

| Id  | Type           | yampt table                                                                                                                             | Canonical order                                                                                                       | Evidence                                                                                                                                                                                                                                       |
|-----|----------------|-----------------------------------------------------------------------------------------------------------------------------------------|-----------------------------------------------------------------------------------------------------------------------|------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------|
| M01 | `APPA`         | NAME MODL FNAM AADT SCRI ITEX                                                                                                           | NAME MODL FNAM SCRI AADT ITEX                                                                                         | 20 corpus records have `SCRI` before `AADT`, none the other way; TES3Edit agrees; OpenMW `save()` differs                                                                                                                                      |
| M02 | `ARMO`         | NAME MODL FNAM AODT SCRI ITEX ENAM INDX BNAM CNAM                                                                                       | NAME MODL FNAM SCRI AODT ITEX INDX BNAM CNAM ENAM                                                                     | `SCRI` before `AODT` in 103 corpus armors (0 reverse); parts before `ENAM` in 602 (0 reverse); OpenMW and TES3Edit agree                                                                                                                       |
| M03 | `BOOK`         | ... ITEX ENAM TEXT                                                                                                                      | ... ITEX TEXT ENAM                                                                                                    | `TEXT` before `ENAM` in 459 corpus books (0 reverse); OpenMW and TES3Edit agree                                                                                                                                                                |
| M04 | `CLOT`         | ... ITEX ENAM INDX BNAM CNAM                                                                                                            | ... ITEX INDX BNAM CNAM ENAM                                                                                          | parts before `ENAM` in 199 corpus clothing items (0 reverse); OpenMW and TES3Edit agree                                                                                                                                                        |
| M05 | `DOOR`         | NAME FNAM MODL SCRI SNAM ANAM                                                                                                           | NAME MODL FNAM SCRI SNAM ANAM                                                                                         | `MODL` before `FNAM` in 1121 corpus doors (0 reverse); OpenMW and TES3Edit agree                                                                                                                                                               |
| M06 | `RACE`         | NAME FNAM RADT DESC NPCS                                                                                                                | NAME FNAM RADT NPCS DESC                                                                                              | `NPCS` before `DESC` in all 40 corpus races (0 reverse); OpenMW agrees                                                                                                                                                                         |
| M07 | `SSCR`         | NAME DATA                                                                                                                               | DATA NAME                                                                                                             | all 8 corpus start scripts and TES3Edit have `DATA` first; OpenMW `save()` writes `NAME` first                                                                                                                                                 |
| M08 | `PGRD`         | NAME DATA PGRP PGRC                                                                                                                     | DATA NAME PGRP PGRC                                                                                                   | all 6199 corpus path grids and TES3Edit have `DATA` first; OpenMW `save()` writes `NAME` first                                                                                                                                                 |
| M09 | `CREA`, `NPC_` | no `CNDT`; `AI_W AI_T AI_F AI_E AI_A` listed as five separate lists in that fixed order; `DODT` and `DNAM` listed as two separate lists | `CNDT` follows `AI_E` and `AI_F`; AI package types share one list in package order; `DODT DNAM` is one repeating pair | corpus NPCs with `AI_W AI_F CNDT`, `AI_T AI_W AI_T AI_W`; OpenMW `AIPackageList::save`, `Transport::save`; `record-schemas.md` lists `CNDT`, the composition table does not                                                                    |
| M10 | `INFO`         | `SCVR` list, then `INTV` and `FLTV` as single sub-records                                                                               | `{SCVR (INTV or FLTV)}` repeats as a bound pair                                                                       | every corpus `SCVR` (36656) is followed by exactly one `INTV` or `FLTV`; the table marks `INTV` and `FLTV` single although one occurs per condition                                                                                            |
| M11 | `CELL@ref`     | `MVRF` and `CNDT` after `DATA`                                                                                                          | `MVRF CNDT` before `FRMR`                                                                                             | OpenMW `Cell::getNextRef`; the table has them last, so a record built in table order puts a moved marker after the reference it should move                                                                                                    |
| M12 | `CELL@ref`     | `XSOL` before `CNAM INDX`                                                                                                               | `CNAM INDX` before `XSOL`                                                                                             | 9 corpus references have `CNAM INDX XSOL`, none the other way; OpenMW `save()` writes `XSOL` first, like the table                                                                                                                             |
| M13 | `CELL@ref`     | no mid-list `NAM0` row                                                                                                                  | `NAM0` after the `DATA` of the last persistent reference                                                              | OpenMW `saveTempMarker`; 8271 corpus references are followed by `NAM0`                                                                                                                                                                         |
| M14 | `TES3`         | no composition entry (`record_composition("TES3")` is empty)                                                                            | `HEDR {MAST DATA}`                                                                                                    | schemas for `TES3.HEDR` and `TES3.DATA` exist, the composition table has no row for the header record                                                                                                                                          |
| M15 | all types      | no groups; a kind (single, multi, repeatable) per sub-record only                                                                       | bound groups as listed in the General Rules                                                                           | bound groups (`INDX BNAM CNAM`, `ANAM INTV`, `INAM INTV`, `CNAM INTV`, `SCVR INTV`, `MAST DATA`) are not expressed in the table (`DELE` has no row in any composition by design: `record-schemas.md` says yampt handles it outside the schema) |

Fixed (2026-12-28): M02 `ARMO`, M03 `BOOK`, M04 `CLOT`, M05 `DOOR` and M06 `RACE`. The composition table now has the canonical order above for them. A census of Morrowind.esm, Tribunal.esm and Bloodmoon.esm agrees with OpenMW `save()` for each: `ARMO` `SCRI` before `AODT` in 31 records and parts before `ENAM` in 130 (0 the other way); `BOOK` `TEXT` before `ENAM` in 134 (0); `CLOT` parts before `ENAM` in 61 (0); `DOOR` `MODL` before `FNAM` in 321 (0); `RACE` `NPCS` before `DESC` in all 10. The armor merge places the parts at their slot when the sub-record that followed them in the winner is gone, instead of stopping with an error. M01 `APPA`, M07 `SSCR` and M08 `PGRD` are closed the other way: the composition table already has the OpenMW order, and the canonical order above now follows it (no master apparatus has a script; the master start scripts and path grids have `DATA` first, OpenMW writes `NAME` first).

Fixed (2026-12-29): M09 `CREA` and `NPC_`. The composition table lists `CNDT` after `AI_A`, and its `slot_with` field puts `AI_T`, `AI_F`, `AI_E`, `AI_A` and `CNDT` in the `AI_W` slot and `DNAM` in the `DODT` slot, so the merge and the copy place an added package or destination in the shared slot instead of the slot of its own type. M10 to M15 are left as they are (user decision): no test shows wrong output for them.
Not table mismatches, but related findings for the merge-bug report (reported, not fixed):

- Write path. `sub_record_merge_t::apply_intermediate` (`yampt.core/source/scanner/sub_record_merge.cpp`) adds a sub-record that only an intermediate version has with `output.push_back(intermediate[i])`, which appends it at the end of the record. No table gives the position. This is the append-at-the-end behavior this document was written for. The one place that inserts at a position is `apply_anam_override` (same file), which puts a placed reference's `ANAM` where the winner's `ANAM` was and appends it when the winner has none.
- `record-schemas.md` repeats the order of the composition table (the lines for `ARMO`, `BOOK`, `CLOT`, `DOOR`, `RACE`, `SSCR`, `PGRD` and the placed-reference line of `CELL`). Its heading says "read order per OpenMW", but OpenMW's readers accept any order; for `ARMO`, `BOOK`, `CLOT`, `DOOR` and `RACE` the rows differ from the OpenMW `save()` order as well. Its line for `CREA` and `NPC_` lists `CNDT`; the composition table has it since M09 was fixed.
- Types the corpus and OpenMW know that yampt does not handle in the composition table: only `TES3` (M14). The save-game record types that tes3cmd names (`CREC`, `NPCC`, `KLST`, `SPLM`) are not content records and are out of scope.
