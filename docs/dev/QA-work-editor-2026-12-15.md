# QA test cases — branch work-editor (2026-12-15)

Manual checks for the fixes on `work-editor` since `dba0bb9`. Automated suites already pass in Debug and Release
(`yampt.tests` 1689 cases, `yampt.gui.tests` 3 cases). These cases cover what the suites cannot see: the UI and real
plugins in the game.

Build under test: `x64\Release` from commit `6db161e` or later.

Result column: Pass / Fail / Blocked, with a note for anything not Pass.

---

## A. yTranslator — dialogue topic hyperlinks and glossary terms (`93213dc`)

Setup: open a dictionary that contains dialogue topics (DIAL) and dialogue responses (INFO) that mention those topics.
Pick one topic, below called T, whose translation is not Translated yet.

| ID | Steps | Expected | Result |
|---|---|---|---|
| A1 | Type a translation for T and commit it (status becomes In Progress). Open a response that mentions T. | T is not underlined as a hyperlink. | |
| A2 | Set T to Translated (F10). Open the same response, without saving or restarting. | T is underlined at once. | |
| A3 | Set T back to In Progress (F9). Open the response again. | The underline is gone at once. | |
| A4 | Set T to Translated, then use Copy Original on T. | The underline is gone (status is no longer Translated). | |
| A5 | Set T to Translated, then use Set Untranslated on T. | The underline is gone. | |
| A6 | Set T to Translated, then change its status by editing the row in the table. | The underline follows the new status. | |
| A7 | Select several topics and set them Translated in one action. | All of them are underlined at once. | |
| A8 | Pick an item name (FNAM) and set its translation to Translated. Open an entry that contains that name and look at the Annotations tab. | The term appears in Annotations. Setting it back to In Progress removes it. | |
| A9 | Set an item name to Translated with a translation equal to the original. | The term does not appear in Annotations. | |
| A10 | Make changes from A2–A8, save, restart yTranslator, reopen the dictionary. | Hyperlinks and Annotations match the saved statuses. | |

---

## B. yEditor — bug fixes follow merge exclusions (`642bdbc`)

Setup: a load order with an interior cell that has fog density 0 (fog fix), a known summon creature such as
`clannfear_summon` without the persistent flag (summon fix), and an exterior cell renamed by one plugin and given an
empty name by a later one (cell name fix; a later plugin that restores the original name is merged normally and needs no fix). Fixes are on in Settings > Fixes.

| ID | Steps | Expected | Result |
|---|---|---|---|
| B1 | No exclusions. Create Merged Patch. | The interior cell, the summon creature and the exterior cell are in the merged patch with the fix applied. Log shows "fog fix", "summon fix", "cell name fix" lines. | |
| B2 | Add rule Record Type `CELL`. Create Merged Patch. | No CELL record in the merged patch: no fog fix, no cell name fix. The summon fix is still there. | |
| B3 | Replace with rule Record Type `CREA`. Create Merged Patch. | No summon fix; cells are fixed as in B1. | |
| B4 | Replace with rule Record ID for the fogged interior cell (right-click > Exclude Record from Merged Patch). Create Merged Patch. | Only that cell is missing; other fixes are present. | |
| B5 | Replace with rule Record ID `GRID[x,y]` of the renamed exterior cell. Create Merged Patch. | That exterior cell is missing from the merged patch. | |
| B6 | Add a Record ID rule using the exterior cell's name (for example `^molag mar$`). Create Merged Patch. | The rule does not match the exterior cell (its ID is `GRID[x,y]`), as the manual now says. | |

---

## C. yEditor — merged cell references point at their owner (`99faa62`)

Setup: a cell where a placed object from a master (for example a chest from Morrowind.esm) has its owner changed by
one plugin, and a later plugin that overrides the same object with the original owner. The later plugin must list
more masters, or in a different order, than the merged patch will (for example a master that adds nothing to the
merge).

| ID | Steps | Expected | Result |
|---|---|---|---|
| C1 | Create Merged Patch. Open the cell in the record view and expand the object's reference row. | The merged patch column shows the earlier plugin's owner. | |
| C2 | Read the reference row label in each column. | Format is `<file>, master <n>, ref <number>`, for example `Morrowind.esm, master 1, ref 12345`. The file is the plugin that placed the object in every column. | |
| C3 | Compare the master number in the merged patch column with the merged patch master list (file header / TES3). | The master number names the file that placed the object. | |
| C4 | Load the game with the merged patch. Go to the object. | It is the original object with the merged owner; no duplicate, no missing object. | |
| C5 | Add rule File for the plugin that placed the object (the master). Create Merged Patch. | The reference is not in the merged cell, and that file is not a master of the merged patch. | |
| C6 | Rows where only the master number differs between a reference and its override. | They are not shown as a conflict. | |

---

## D. yEditor — every exclusion mode (`5e92c9d`, tests only)

Setup: any load order where at least three plugins change the same record.

| ID | Steps | Expected | Result |
|---|---|---|---|
| D1 | Rule File for one of those plugins. Create Merged Patch. | Its changes are not in the merged patch, and it is not in the merged patch master list. | |
| D2 | Same rule with different letter case (for example `MYMOD.ESP`). | Same result as D1. | |
| D3 | Rule Record ID for that record. | Only that record is missing; other records still merge. | |
| D4 | Rule Record Type for its type. | No record of that type is in the merged patch. | |
| D5 | Rule Sub-Record, for example `NPC_:FNAM`. | The record is merged without that sub-record; other sub-records still merge. | |
| D6 | Groundcover: rule File for a groundcover plugin (references only). Create Merged Patch, then start OpenMW. | The groundcover plugin is not a master of the merged patch; OpenMW starts without asking for it. | |

---

## E. yEditor — armor and clothing body parts (`c57510d`)

Setup: an ARMO or CLOT record changed by at least three plugins.

| ID | Steps | Expected | Result |
|---|---|---|---|
| E1 | An earlier plugin removes one body part (INDX + BNAM/CNAM), the last plugin keeps it as the master has it. Create Merged Patch. | The part is not in the merged record. | |
| E2 | An earlier plugin adds a part. | The part is in the merged record. | |
| E3 | An earlier plugin changes only a part's male model (BNAM), another only its female model (CNAM). | The merged part has both changes in the same part. | |
| E4 | Open the record in the record view where one plugin added or removed a part. | Parts line up by body slot across columns; the other parts are not shown as changed. | |
| E5 | A part that has only INDX (no BNAM, no CNAM) in one plugin. | It lines up with the same slot in the other columns. | |
| E6 | Start OpenMW with the merged patch. | No "Unknown subrecord" error for ARMO or CLOT. | |

---

## F. Regression smoke

| ID | Steps | Expected | Result |
|---|---|---|---|
| F1 | Open Folder, Open MO2 Profile, Open OpenMW Config each once. | Plugins load; merged patch handling is unchanged from before this branch (see the table in TODO.md, "Merged patch location"). | |
| F2 | Create Merged Patch twice in a row. | The second run asks to regenerate and produces the same records. | |
| F3 | yTranslator: open, edit, save and reopen a dictionary. | No change in behavior apart from section A. | |
