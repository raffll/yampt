# yEditor — User Manual

Plugin conflict viewer and merged patch creator for Morrowind.

## Loading Plugins

Open File menu and choose one of three loading methods:

- **Open Folder** (Ctrl+O) — select a folder containing ESM/ESP files. A dialog appears listing all plugins found. Check the ones you want to load. They are sorted by modification date (simulating load order).
- **Open MO2 Profile** — select a Mod Organizer 2 profile directory. The application reads loadorder.txt and modlist.txt to determine which plugins to load and in what order. Plugins are resolved through MO2's virtual filesystem (overwrite folder, mod folders).
- **Open OpenMW Config** — select an openmw.cfg file. The application reads all `data=` and `content=` lines to build the load order.

Only one location is loaded at a time. When plugins are already loaded and you open a folder, MO2 profile, or OpenMW config from a different location, the current set is unloaded first and the new selection is loaded in its place — opening a second location replaces what was loaded rather than loading several folders at once.

When a merged patch is present, it is always loaded last, after every other plugin, no matter where MO2 or OpenMW places it in the sort order. This keeps its column at the far right of the record view so it always wins over the plugins it merges.

Some mods that are made for OpenMW cannot be seen by Mod Organizer 2 directly, so their author ships a small empty placeholder plugin whose name carries a double extension, such as a file ending in `.omwgame.esp`, `.omwaddon.esp` or `.omwscripts.esp`. Mod Organizer 2 tracks the placeholder for load-order position while the real content lives in the matching `.omwgame`, `.omwaddon` or `.omwscripts` file beside it. When you open a Mod Organizer 2 profile, the real file is now found and loaded automatically right after its placeholder, so its records are read instead of the empty stand-in. If the real file cannot be found next to the placeholder, a warning is written to the Log tab and only the placeholder is loaded. This happens for every such plugin regardless of the Show OpenMW Stubs setting described under the View menu, which only controls what the tree displays.

The main window opens immediately, and a progress dialog shows how far the load has got while plugins are read into memory. The same dialog reappears at startup while the previous session is restored, so the window is visible right away instead of waiting for every plugin to load first.

If a plugin's data cannot be read cleanly, loading stops at that point and an error is reported in the Log tab, rather than continuing and showing its records under the wrong type.

When a loaded plugin declares a master file that is not among the plugins you loaded, a warning naming the plugin and the missing master appears in the Log tab. The master may simply live in a different folder; the plugin still loads, but conflicts involving the absent master cannot be resolved fully.

Use **Unload All** to close everything and start fresh.

Every edit is written to disk the moment you make it, so there is nothing to save by hand. Loading a new set of plugins, unloading everything, cleaning, and closing the application all proceed immediately without any save prompt.

## Main Layout

- **Left** — Navigation panel with two tabs. The Plugins tab shows the ESP/ESM record tree: plugins at the top level, records grouped by type under each plugin. The Lua tab shows OpenMW Lua handler registrations grouped by mod name, in a two-column tree that lists each handler's interface and method in the first column and its type argument in the second. It starts collapsed, showing only the mod names, and uses the same conflict colors as the Plugins tab, with a conflicting handler's color carried up to its mod name so a clash is visible without expanding the group.
- **Right** — Record view. When you click a record in the nav tree, this area shows all sub-records in a multi-column tree. Each column represents one plugin's version of that record. The leftmost column is the master definition, subsequent columns are overrides in load order.
- **Bottom** — Edit tab (field comparison and editing) and Log tab (operation output).

## Navigation Tree

The tree uses colors to communicate conflict information at a glance.

Background colors indicate the overall conflict severity for a record (worst-case across all sub-records):

- **Green** — no conflict. All plugins that touch this record agree on its content.
- **Yellow** — benign override. A later plugin changes the record but the change is non-destructive (e.g. moving a reference slightly).
- **Red** — real conflict. Multiple plugins make incompatible changes to the same record.

Text colors indicate how each specific plugin version relates to others:

- **Purple** — this is the master definition (first plugin to define the record).
- **Gray** — this plugin's version is identical to the master. No effective change.
- **Green** — this plugin overrides the master and wins (it's the last loaded).
- **Orange** — this plugin has a conflicting change and wins by load order.
- **Red** — this plugin has a conflicting change but loses (a later plugin overwrites it).

Records with no conflict (only one plugin defines them) show with no background color and black text.

Differences in two sub-records are real conflicts but are kept out of the colors until you ask for them: the object count of a cell (CELL NAM0) and the texture index of a land texture (LTEX INTV). By default a record whose plugins differ only in one of these shows with no conflict, exactly as if the difference were not there. When such a sub-record differs together with others, the other sub-records decide the color as usual. Turn on **Show CELL:NAM0 conflicts** or **Show LTEX:INTV conflicts** in Advanced Filters to color these differences like any other conflict.

The tree has two columns: ID and Name, showing the record identifier and its display name. For a global variable, the Name column shows its value type — Short, Long, or Float. On a plugin row, a single role icon appears before the plugin filename in the ID column. When a plugin fits more than one role, the highest-priority one is shown, in the order merged patch, then overwrite copy, then file type. The active plugin additionally shows an [Active] label after its role icon.

- 📜 — a master file that other plugins depend on.
- 📄 — a regular plugin loaded from a mod folder or game data directory.
- ⚙ — the merged patch produced by the auto-merge operation.
- ⚡ — the plugin is loaded from MO2's overwrite folder, meaning a second (cleaned or patched) copy of the file exists and is being used instead of the original mod version.
- [Active] — the active plugin: the one that currently receives copied records.

Content you excluded from the merged patch is tagged with [Excluded] in front of its name, in the same place as [Active], so you can see what the auto-merge leaves out. A plugin excluded by a File rule is tagged in the navigation tree and in its column header in the record view, and its records are not tagged one by one. A Record Type rule tags every record of that type and the record type group in the navigation tree. A Record ID rule tags the matching records. A Sub-Record rule tags the sub-record row name in the record view, for example "[Excluded] NAM5 - Map Color". When a plugin is both active and excluded, the tags read [Active] [Excluded]. Hovering over a tag gives the reason, for example "Excluded by rule file:FGM_MA.esp", and lists every rule that applies. The tags follow your rules, so they appear and disappear as soon as you add or remove a rule in Settings or from the context menu. Only your own rules are tagged. Content the program never merges on its own, such as scripts (SCPT), landscape (LAND), path grids (PGRD) and the CELL NAM0 sub-record, has no tag and no tooltip. The tags do not change colors, conflict status or which rows are shown: excluded content is still colored by its conflict status like everything else.

With the navigation tree focused, you can jump straight to a plugin by typing. Press a letter or number key and the selection moves to the next plugin whose file name begins with that character; pressing the same key again steps to the following match and wraps back to the first plugin after the last one. Matching ignores letter case, and only plugin rows respond, so the keys never select a record.

The application window title shows the active plugin: it reads "yEditor" followed by the [Active] marker and the active plugin's file name.

## Record View

Clicking a record in the nav tree displays its full content in the record view. Sub-records are decoded into readable fields where the format is known (names, positions, flags, stats). Unknown or binary sub-records display as raw byte counts. A dialogue condition reads as a plain sentence such as "Function Choice == 1", with its raw condition text shown and editable underneath.

Each column represents one plugin's version. Column headers show the plugin filename, colored by that plugin's conflict status for this record. Cells with differing values across plugins are highlighted to make conflicts visible.

Empty cells mean that plugin does not include the sub-record. This happens when a plugin only modifies some fields of a record.

The texture index row of a land texture is shown without conflict colors until **Show LTEX:INTV conflicts** is turned on in Advanced Filters. The object count row of a cell is not shown at all until **Show CELL:NAM0 conflicts** is turned on, and then it appears as "Object Count" with the usual conflict colors. These two options change only what is shown. They do not change which records the merged patch contains or what it writes.

Sub-records are shown in a fixed, consistent order: the record header first, then the simple single-value fields (including any optional placeholder rows in their usual position), then the data blocks that expand into sub-values, and finally repeating content such as inventory items, spells, or body-part slots. The order follows one shared sequence used for every record type, so a sub-record that several record types share, such as the display name or model path, always appears in the same relative position. The order is the same every time you open a record, so fields are always where you expect them.

Some fields are linked as a pair whose two values are always merged together from the same plugin, never taken from different plugins. Both rows are marked in front of their names with a 🔗 link icon, so you can see they move as one during a merge. This applies to a creature's attack damage minimum and maximum, a weapon's chop, slash, and thrust damage ranges, and the magnitude minimum and maximum of enchantment, spell, potion, and ingredient effects.

## Dialogue Responses

When you select a DIAL (dialogue topic) record, the record view shows an additional collapsible group below the sub-records: Dialogue Responses. Expand it to see all INFO records belonging to the topic in their final merged order, resolved using the same algorithm as OpenMW; collapse it to hide the list.

Each INFO is positioned according to its PNAM (Previous Info) sub-record. When a plugin adds a new INFO with PNAM pointing to an existing INFO, the new one is inserted immediately after it. When a plugin redefines an existing INFO with a different PNAM, the INFO is moved to its new position in the chain.

Each row is labeled with the INFO's display name (typically the speaker NPC ID), and each plugin column shows that plugin's response text for the INFO. Selecting a response row shows its full text in the Edit panel comparison, so long responses can be read in full. A column is left empty when the plugin does not contain the INFO. When two or more plugins define the same INFO with different response text, the row is highlighted as a conflict in the same way as any other differing sub-record, so you can see not only which plugin contributes each response and in what order the player encounters them, but also where plugins disagree on the wording.

## Context Menus

Right-click in the record view to copy content into the active plugin (the merged patch by default; see Choosing the Active Plugin):

- **Copy Record to Active Plugin** — copies the entire record from the selected plugin column into the active plugin.
- **Copy Sub-Record to Active Plugin** — copies a single sub-record (one row) from a plugin column.
- **Copy Field to Active Plugin** — copies a single decoded field within a sub-record from a plugin column.
- **Copy Bit to Active Plugin** — copies a single flag bit (a row under a Flags field, such as Female) from a plugin column, changing only that bit in the active plugin and leaving the record's other flags as they are.
- **Copy Group to Active Plugin** — copies a group of related sub-records (e.g. all fields of a referenced object in a cell).
- **Remove Sub-Record from Active Plugin** / **Remove Group from Active Plugin** — removes content from the active plugin's column.
- **Exclude Sub-Record** / **Include Sub-Record** — adds or removes a rule that leaves this sub-record type out of the merged patch. When the sub-record is already excluded, the action reads "Include Sub-Record" and removes the rule; when the whole record type is excluded, the option is greyed out because the sub-record is already covered. The rule is stored in the merged-patch exclude list and can be reviewed and edited in Settings. Exclusion applies only to top-level sub-records; sub-records nested inside a cell's referenced objects are never excluded, so a rule such as `CELL:DATA` affects the cell's own data and leaves the referenced objects intact. This option is offered only on top-level sub-record rows.

When you copy a cell, or a placed object from it, each placed object is pointed at the plugin that placed it, and that plugin becomes a master of the active plugin if it is not one yet. A cell in which any plugin has a placed object marked with ⚠ (see Cell merge under Creating a Merged Patch) cannot be copied at all, because that object's master is missing, loaded after its plugin, or out of range: the load order is wrong or a master is missing. Every copy action on that cell is greyed out with the tooltip "Cannot copy: ..." giving the reason: the whole cell, one placed object, a group, a sub-record, a field and a bit. Fix the load order or add the missing master, then copy again.

Right-click a record node belonging to the active plugin in the navigation tree to see the **Remove Record from Active Plugin** option, which deletes that record from the active plugin entirely.

Right-click a record node belonging to another loaded plugin to see the **Copy Record to Active Plugin** option, which copies the whole record from that plugin into the active plugin. It is greyed out unless an active plugin exists and the record is not already in it. A cell with a placed object marked with ⚠ in any plugin cannot be copied (the option is greyed out with the reason).

The same menu offers **Remove Record from Plugin**. After a confirmation prompt, the record is dropped from that plugin and the change is written to disk immediately. This removal cannot be undone. The option is greyed out when the selected row is not a removable record.

Right-click a plugin node in the navigation tree for plugin-level options:

- **Exclude from Merged Patch** / **Include in Merged Patch** — excluded plugins are completely ignored during auto-merge. Their records will not appear in the merged patch regardless of conflicts.

## View Menu

The View menu provides display options:

- **Toggle Sidebar** — shows or hides the left navigation panel, giving the record view the full width of the window.
- **Toggle Bottom Panel** — shows or hides the bottom edit and log panel, giving the record view more vertical space. Both toggles remember their state between sessions.
- **Sync Scrolling** — locks the scroll position between the two comparison panes in the Edit panel so they stay aligned as you scroll either one. The setting is remembered between sessions.
- **Show Only One Column Per Plugin** — when a plugin defines the same record more than once, collapses those versions into a single column showing only that plugin's last (winning) version, instead of one column per occurrence.
- **Strike Out Deleted Records** — renders deleted records and cell references with strikethrough text, making them visually distinct from active content.
- **Show Optional Fields** — adds a row for each sub-record a record can contain but currently does not, so you can see the fields that are available to add. These placeholder rows have a white background with light grey text and are empty in every plugin column. Only single-occurrence sub-records are shown this way; repeating content such as inventory items or spell effects is not. The setting is remembered between sessions.
- **Show OpenMW Stubs** — controls whether the empty double-extension placeholder plugins (those ending in `.omwgame.esp`, `.omwaddon.esp` or `.omwscripts.esp`) appear as rows in the navigation tree. It is off by default, so the placeholders are hidden while the real OpenMW files they stand in for stay visible. Turn it on to see the placeholders as well. This affects only what the tree shows; the real files are always loaded either way. The setting is remembered between sessions.

## Toolbar Search

The toolbar provides three filter controls that compose together: a record is shown only if it satisfies every active control at once. Enabling Conflicts Only while an advanced filter and a search are both active narrows the tree further rather than replacing either of them.

**Conflicts Only** is a quick preset that restricts the navigation tree to records touched by multiple plugins — those with a conflict or a benign override. It controls only the conflict dimension and combines with any active advanced filter or search.

The toolbar search field filters the navigation tree by record ID or display name. Type a query, select which fields to search with the toggle buttons, and press Enter to apply. The search combines with Conflicts Only and any advanced filter criteria already in effect.

- **Aa** — case-sensitive matching. When off, the search ignores letter case.
- **.\*** — interpret the query as a regular expression.
- **ID** — search in the record's internal ID (e.g. "iron_dagger", "balmora_guild").
- **Name** — search in the record's display name (e.g. "Iron Dagger", "Balmora Mages Guild").
- **Advanced Filters...** — opens the advanced filter dialog for filtering by conflict severity, per-plugin conflict status, record type, deleted status, and Lua handler criteria. The record type list uses the same readable names as the navigation tree (for example Cell, Creature, Dialogue Response), not the raw four-letter codes. OpenMW's Lua configuration records, which appear in content files made for OpenMW, are shown as "Lua Config". The Special group also offers Locked Only and Excluded Only. Locked Only restricts the tree to records that have any lock in the merged patch, whether the whole record or only a sub-record, field, bit or group is locked, so you can review everything the next auto-merge will leave untouched. Excluded Only restricts it to records that your exclusion rules keep out of the merge, matched by record type or record ID; it does not include sub-records left out by a sub-record ignore rule. Both start off, and like every other criterion in the dialog they narrow the result together: turning on both shows only the records that are at once locked and excluded. The Conflict Display group has two separate checkboxes, **Show CELL:NAM0 conflicts** and **Show LTEX:INTV conflicts**, both off by default. While one is off, a difference in that sub-record does not make a record show as a conflict in the navigation tree or the record view. Turning it on shows those differences with the normal conflict colors, and the Conflict All and Conflict This criteria and the status counts follow the same setting. Resetting the filters turns both checkboxes off again. The dialog opens pre-populated with the advanced criteria currently in effect, so adjustments build on the existing selection rather than starting from scratch.
- **No Filters** — a checkable toggle that shows whether any filters are active. When unchecked (filters are active), clicking it clears Conflicts Only, the search field, and the advanced filter in one action, returning the navigation tree to showing every record. When already checked, clicking it does nothing.

Press Escape to clear the search field and remove the text filter.

## Edit Panel

The Edit panel at the bottom of the window serves two purposes: text comparison and field editing.

When you click a cell in the record view, the Edit panel shows its value on the right and, on the left, the value from the nearest earlier plugin column that actually defines this field. Columns that leave the field empty are skipped, so the left pane always shows a real previous value to compare against rather than a blank. The exact characters that differ between the two versions are highlighted: the characters missing from the left value are marked with a red background on the left pane, and the characters added in the right value are marked with a green background on the right pane. The highlighting works the same whether the right pane is read-only or editable, and while you type an edit the marks update to reflect the new value.

The Diff button below the comparison turns this highlighting on and off. With it off, both panes show plain text with no coloring, which is useful for reading the raw content of each version. Toggling it keeps your current scroll position rather than jumping back to the top.

Field editing is always available in the Edit panel, and edits apply to the active plugin's column. Editing a plugin rewrites it automatically, so changes take effect as soon as you apply them.

Clicking a decoded field in the active plugin's column activates the Edit panel as an editor. The right pane becomes editable and an Apply button appears. For enum fields (race, class, type), a dropdown selector shows all valid values. For flag fields (NPC flags, cell flags), the dropdown presents checkboxes for each flag bit. Free-text fields such as names and IDs accept direct text input. The panel validates the input against the field's constraints — numeric range, string length, and codepage encoding limits. If you type a character that the selected text codepage cannot store, the field is rejected with an error rather than silently dropping or replacing that character, so you never lose text on save. A message to the left of the value selector and Apply button shows the field's accepted range while you edit (for example "Range: 0 to 255" for a byte field or "Range: up to 32 bytes" for a name); if the value becomes invalid, the field is marked red and the message switches to "Error:" followed by the reason. Fields edited through a dropdown show no range message, since the list already limits the choices. Some fields the game recomputes on its own, such as a leveled list's entry Count, cannot be edited; selecting one shows "Auto-calculated, not editable" in that same message spot and leaves the field read-only. A record's ID field is likewise read-only, since it identifies the record and renaming it in place would break references; selecting it shows "Record ID, not editable". Landscape records are read-only in full — their terrain data is not something the editor lets you change — and selecting any of their fields shows "Landscape data, not editable". The Apply button stays disabled until the value is both valid and different from the original. Clicking Apply updates the plugin and writes the change to its file right away, then refreshes the record view to reflect the new state. There is no separate save step and no pending-changes marker. Text you have typed into a field but not yet applied is not written; only changes you confirmed with Apply are saved.

## History

The History tab sits beside the Edit and Log tabs at the bottom of the window. It lists the changes you have made during the current session, most recent first: each field edit you applied and each record you removed from a plugin. Every line shows the time of the change, the plugin it affected, and a short description of what changed.

The history is a record of what you did this session only. It is not written to disk, it is not restored the next time you open the application, and it clears when you unload all plugins. It is a reference for reviewing your recent edits, not an undo mechanism.

## Creating a Merged Patch

Click **Create Merged Patch** in the toolbar to run the automatic merge. The merge uses the current state of each plugin, which is always already written to disk, so it runs straight away without any save prompt.

The auto-merge performs several operations:

- **Leveled list merge** — combines entries from all plugins that modify leveled item or creature lists. Entries added by any plugin are kept and an entry removed by a plugin stays removed. When a plugin changes an existing entry's PC level, or changes how many times an item appears in the list, that change is applied with the last plugin in load order winning; an entry deliberately listed more than once to weight its chance is preserved.
- **Three-way record merge** — for object records modified by multiple plugins, compares each plugin's changes against the master. Non-conflicting field changes from different plugins are combined into one record. Flag fields merge one bit at a time, so two plugins that each toggle a different flag on the same field both take effect. This includes the record's own Persistent and Blocked flags: when one plugin changes a flag and another leaves it as the master had it, the change is kept, and the two flags merge independently. Inventory items and spells merge as lists: an item or spell added by any plugin is kept and one removed by a plugin stays removed, even when the master record had none to begin with. The effects of a spell, enchantment or potion are not combined: the whole list of effects comes from the last plugin that changed it in any way (an effect added, removed, reordered or edited), so the merged record never contains a mix of effects that no plugin has. The conditions of a dialogue response work the same way: the whole list of conditions, with their comparison values, comes from the last plugin that changed it in any way, so conditions from different plugins are never combined.
- **Cell merge** — a cell's settings (water, sleep, lighting, region) merge with the same three-way rules as other records. The objects placed in the cell are otherwise left to load order rather than combined, with one exception: when two plugins change the owner of the same placed object (the person or faction who gets angry if you steal it), that owner change is carried into the merged patch. Only the owner is merged this way — the object is kept exactly as the winning plugin left it in every other respect, and objects a plugin merely adds, moves, or re-locks are not pulled into the merged patch. Such an object is written for the plugin that placed it, and that plugin becomes a master of the merged patch. When the plugin that placed it is excluded with a File rule, the owner change is left out, and so is the move of that object to another cell if the copied cell contains one. In the record view, the reference row of a placed object reads like `Morrowind.esm, master 1, ref 12345`: the plugin that placed the object, the master number stored in that column's plugin, and the object's reference number. When OpenMW cannot use the master number, the row ends with a warning and a tooltip explains it: `⚠ master not loaded before this plugin` (the named master is missing or is loaded after the plugin) or `⚠ invalid master: plugin has 1 master` (the number is larger than the plugin's number of masters). OpenMW treats such an object as a new object added by that plugin, so the plugin shown is the one of the column, and the Log tab lists how many such objects each plugin has. Such a warning means the load order is wrong or a master is missing, so the auto-merge does not merge that cell at all when any plugin has such an object: nothing of the cell is written to the merged patch and it is left to load order, while all other records merge normally. The Log tab has one warning per cell that names the cell, the plugin and the object.
- **Bug fixes** — optionally corrects known engine bugs: fog density values outside valid range, summon persistence flags, and cell name reverts.

Each record merged from three or more plugins gets one line in the Log tab, such as `merge 3-way: ARMO "imperial_chain_greaves" (AODT: Patch for Purists.esm; INDX/BNAM: Tribunal.esm)`. The text in parentheses says why the merged record differs from the winning plugin, the last plugin in load order that has the record: it lists the sub-records whose value comes from another plugin, grouped by that plugin, with the sub-record names joined by a slash and the plugins separated by semicolons in load order. When every sub-record comes from the winning plugin, the line ends with `(same as winner)`.
Some record types are never written to the merged patch, because their content cannot be combined field by field the way objects can: landscape (bulk terrain data), pathgrids, and scripts. These types still appear in the navigation tree so their conflicts remain visible, and you can still copy an individual record from any plugin into the active plugin by hand; they are simply left out of the automatic merge and handled by load order instead.

Merged dialogue responses are always written directly under the dialogue topic they belong to. When the merged patch does not already contain that topic, the topic is copied from the winning plugin so every response stays in its own conversation.

A progress dialog shows how far the merge has got while records are processed. After auto-merge completes, the merged patch is saved automatically. The output location depends on how you loaded plugins: same folder for Open Folder, MO2 overwrite directory for Open MO2 Profile, or the OpenMW data directory for Open OpenMW Config.

You can refine the auto-merge result manually. Use the record view context menu to copy individual sub-records from any plugin column into the active plugin, or remove sub-records that shouldn't be there. Changes are saved immediately.

## Choosing the Active Plugin

Copying always targets one plugin at a time, called the active plugin. It is marked with the ⭐ indicator in the navigation tree and record view, and its column is the one that accepts dropped and copied records. The merged patch is the active plugin by default, so if you only ever build merged patches nothing changes for you. The window title shows the active plugin's file name, so you can always see which plugin will receive copied records.

Click **Create New Plugin** in the toolbar to create an empty plugin and make it the active target. You are asked for a file name; the plugin starts with no records and is written to the same output directory as the merged patch. From then on, copied records go into this new plugin instead of the merged patch. This is a convenient way to build a small hand-made plugin — for example a single-record fix — without running the auto-merge.

Whenever a plugin is written — a new plugin created with an existing name, or the merged patch rebuilt — its modification date is set to the current moment. Because the Open Folder method orders plugins by modification date, this places the freshly written file last in load order, so it wins over everything it was built from, matching how the game and Mod Organizer 2 treat the newest file.

To switch which plugin receives copies, right-click any plugin in the navigation tree and choose **Set as Active Plugin**. The option is greyed out for the plugin that is already active. Switching takes effect immediately; the active plugin's edits are already written to disk, so nothing is lost. To go back to copying into the merged patch, set it as active again.

### Locking Merged Patch Values

Locking only applies to the merged patch, because a lock protects a value from being overwritten the next time the auto-merge runs. It works only when the merged patch is the active plugin; a hand-made plugin created with Create New Plugin has nothing to lock against, so the option stays in the menu but is greyed out there.

Right-click a cell in the merged patch column and choose Lock in Merged Patch to freeze that value. You can lock a whole record, a single sub-record, a decoded field, an individual flag bit, or a group — the lock covers exactly what you right-clicked, following the same selection rules as copying. A locked cell is shown with a light blue background and blue text, and keeps the value it had when you locked it. If you later edit a locked value, the lock pins your edited value: the change you made is what the merged patch keeps, not the value from when you first locked. When the cell you right-clicked has nothing that can be locked, the option appears greyed out. The copy and lock options stay in the right-click menu and are greyed out when they do not apply, and hovering one shows the reason, for example that there is no active plugin, that the record type cannot be copied or locked, that the option is only available in the merged patch, or that the merged patch is not the active plugin. The copy options are absent only in the merged patch column while the merged patch is the active plugin, because copying a record into itself makes no sense. On a hand-made active plugin the row-level copy options stay in the menu.

When you regenerate the merged patch, the auto-merge runs as usual and then every locked value is re-applied on top, so a lock is never overwritten by the merge. This is useful when the automatic result for one field is wrong and you want to pin your chosen value while still letting everything else re-merge. A group lock covers only the members that were in the group when you locked it; if a later merge adds a new member to the same group, the lock leaves it alone, and you can lock the new member separately if you want.

You can also lock an entire record straight from the navigation tree: right-click a record under the merged patch and choose Lock in Merged Patch to freeze the whole record, or Unlock in Merged Patch to release it. This is the quickest way to pin a complete record such as a script or a leveled list. A locked record is shown with a light blue background and blue text in the navigation tree so you can see at a glance which records are held.

Right-click a locked cell and choose Unlock in Merged Patch to remove the lock. Locks are remembered between sessions and stored alongside the merged patch itself, so each merged patch keeps its own locks — loading a different profile's merged patch shows that patch's locks, never another's.

A merged patch can be created even with a single plugin loaded. With one plugin there is nothing to merge automatically, so the patch starts empty; it still gives you a column to copy records into by hand, which is a convenient way to build a small patch from one mod. The empty patch is written to disk like any other, and it gains its master references as you copy records into it.

## Log File and Startup Options

Everything that appears in the Log tab is also written to a file named yEditor.log in your temporary folder (the folder %TEMP% points to). The file starts fresh every time yEditor opens, and every line carries the time it was written, so you can keep it open in a text editor, attach it to a bug report, or search it after the window is closed. Messages from loading and merging plugins that do not appear in the Log tab are written there as well.

You can start yEditor from a command prompt with these options:

- `--console` prints every log line to the command prompt you started yEditor from, as it happens.
- `--debug` adds extra diagnostic lines, marked [debug], describing decisions such as which exclusion rules were loaded, which filters were applied, and what kind of lock was created. They are off by default and are only useful when you report or investigate a problem.
- `--dump-state <file.json> [--settings <yEditor.ini>] [--merge] --record TYPE:ID [--record TYPE:ID ...] (--folder <path> | --restore-session | <plugin> [<plugin> ...])` writes the record view of each `--record` to the JSON file, exactly as the window would show it, and closes without opening a window. It runs the same steps as the window: it reads yEditor.ini (or the file given with `--settings`), loads the folder as Open Folder does with every plugin selected (or the listed plugins in that order), and with `--merge` runs Create Merged Patch with your exclusion rules, fixes and locks. The merged patch, locks, session and last folder are not saved. With `--restore-session` instead of a folder or plugins, it loads the plugins saved in the session of the settings file, as the window does when it starts, and saves the session back to that file. For every record the file holds the column headers and each row with its label, values per column and conflict status, including all nested rows. A `context` block lists the settings file, the loaded plugins, the exclusion rules, the fixes, the locks file and count, the view options and the steps that run differently from the window. The exit code is 0 when everything was written, 1 when the settings file, a plugin or a record could not be found, the merged patch was not created or the file could not be written, and 2 when the options are wrong. It is meant for automated checks.

## Settings

Open Settings via Ctrl+, or the Tools menu. Five pages are available:

- **Appearance** — choose between light and dark theme, and set the text codepage used to display plugin text. Choose Windows-1250 for Polish and Central European plugins, Windows-1251 for Russian, Windows-1252 for English and other Western languages, or Windows-1254 for Turkish. The codepage applies to the navigation tree, the record view, and the Edit panel. Changing it updates the navigation tree and record view right away; the Edit panel refreshes the next time you select a record cell. Plugin files carry no encoding marker, so pick the codepage that matches the language of the plugins you are inspecting; choosing the wrong one makes accented or non-English characters appear as replacement symbols.
- **Output Paths** — configure the merged patch output path for each loading mode (folder, MO2, OpenMW). Normally these are automatic and don't need changing.
- **Merged Patch** — two sub-tabs control how auto-merge behaves:
  - **Excludes** — one table listing everything left out of the merged patch. Each row has a kind and a target. The kind chooses what the rule matches: an entire plugin File (by filename), a Record ID (a regular expression matched against record IDs; an exterior cell's ID is its grid position, written `GRID[x,y]`, so a rule built from a cell name never matches an exterior cell), a whole Record Type (a four-letter code such as REGN), or a single Sub-Record (in `TYPE:SUB` form such as `CELL:NAM0`). Pick a kind, type the target, and press Add; select a row and press Remove to delete it. Excluding keeps the matched content out of the merged patch and tags it with [Excluded] — it does not change colors or how conflicts are detected. A plugin excluded as a File is also never listed as a master of the merged patch, so the patch does not require it to be enabled in the load order. Right-clicking a record or a sub-record in the record view adds the matching rule here automatically.
  - **Fixes** — toggle individual bug fixes applied during merge: fog density correction, summon persistence flag, and cell name reversion prevention.
- **Cleaning** — toggle which cleaning operations the Clean All button performs. Evil GMSTs are Construction Set artifacts from Tribunal/Bloodmoon that can cause issues in mods that don't require those expansions. Junk cells are empty exterior cell records that only contain position data and serve no purpose. The Header Repair group provides additional fixes applied during cleaning: updating master file sizes in the plugin header to match the actual file sizes on disk, and updating the plugin version field to 1.3 (required by some engines).

## Cleaning Plugins

Click **Clean All** in the toolbar to remove known problematic records from all loaded plugins (except masters). Cleaned plugins are written to the output directory alongside the merged patch. The original plugin files are never modified.

Two types of records are removed:

- **Evil GMSTs** — game settings injected by the Construction Set when editing plugins with Tribunal or Bloodmoon loaded. These settings override expansion-specific values and can cause problems for players without the expansions.
- **Junk cells** — exterior cell records that contain only a NAME and DATA sub-record with no references, no region assignment, and no meaningful content. These are Construction Set artifacts from brief edits near cell borders.

When loading via Open MO2 Profile, cleaned plugins are written to the MO2 overwrite folder. The overwrite folder has the highest priority in MO2's virtual filesystem, so reloading the same profile after cleaning will automatically use the cleaned copies instead of the originals. Plugins loaded from overwrite are marked with the ⚡ icon in the navigation tree. Running Clean All again on an already-cleaned profile will report "no records to clean" because the loaded files are already the cleaned versions.

## Lua Handler Conflicts

After plugins are loaded, the application scans the `.omwscripts` files in the data paths that are part of the load order for OpenMW Lua handler registrations. An `.omwscripts` file that is not listed in the load order is not scanned, because OpenMW does not load it either. It identifies cases where multiple mods register handlers on the same interface method (e.g. two mods both adding an `ItemUsage.addHandlerForType` for the same item type).

The navigation panel has two tabs: **Plugins** (the ESP/ESM record tree) and **Lua** (handler registrations). After a scan completes, the Lua tab shows registrations grouped by mod name, in a two-column tree: the first column gives each handler's interface and method, the second its type argument. The tree starts collapsed, showing only the mod names, so you can expand just the mods you want to inspect.

Handlers involved in a conflict use the same colors as plugin record conflicts, and the color is carried up to the mod name so a clash is visible before you expand the group. The severity behind each color is:

- **Red** — blocking conflict. One handler returns false (cancels the action) and another mod expects the action to proceed.
- **Orange** — mutating conflict. Multiple handlers modify the same data in potentially incompatible ways.
- **Green** — overlapping registration. Multiple mods register on the same hook but their behaviors are compatible.

Clicking a conflicting handler shows the participating mods side by side in the record view. Two rows are listed: the handler's classification (blocking, mutating, or passive), colored by the conflict severity, and its handler body, shown without coloring so the code of each mod can be read plainly.
