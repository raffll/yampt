# Changelog

## [XXX]

### yTranslator

- [NEW] Portuguese (Brazil) and Spanish (Latin America) are available as separate languages next to Portuguese (Portugal) and Spanish (Spain), each with its own spell-check dictionary. DeepL translates into them as PT-BR and ES-419. Every web translation provider file in the providers folder now lists the language codes it uses, so a provider that lacks a language still shows in the list and translating to or from that language reports an error naming the language
- [NEW] Turkish is available as a language, with a spell-check dictionary, translation into and from Turkish by the CTranslate2 model and by DeepL, Google Cloud and Google Free, and the Windows-1254 encoding for Turkish plugin text
- [NEW] The All Dicts button in the toolbar, next to Aa and .*, adds the matching entries of every other open dictionary to the Records table when the search field has text. Those rows are greyed and read-only, listed after the active dictionary's rows, and a Dictionary column names the dictionary each comes from. The type filter, the status filter and the Key, Original and Translation buttons apply to all rows. Selecting such a row shows its original and translation in the editor, read-only, without switching the active dictionary. The button is off every time yTranslator starts
- [NEW] The searched text is highlighted in the Key, Original and Translation cells of every row in the Records table, also when All Dicts is off, honoring the case-sensitive (Aa) and regular expression (.*) buttons
- [NEW] yTranslator can write the state of its panels to a JSON file from the command line, for automated checks: yTranslator --dump-state out.json --steps steps.json. It runs the listed steps (open a dictionary, select a row, type, commit, set a status, filter, search, dump) through the same actions as the window, without showing it, and saves nothing
- [CHANGE] Portuguese is now listed as Portuguese (Portugal) and Spanish as Spanish (Spain). Their codes PT and ES are unchanged, so saved language settings, tags and dictionary file names keep working
- [CHANGE] Custom web translation provider files must replace the {{target_lang_upper}} and {{source_lang_upper}} placeholders with {{target_lang_code}} and {{source_lang_code}} and list their language codes in a `languages` object, as described in providers/README.md. The old placeholders are no longer replaced and are sent as written
- [CHANGE] English is now an ordinary language in yTranslator. It can be the native (target) language as well as the foreign (source) language, so a Russian or Polish plugin can be translated into English, and CTranslate2 translates between any two listed languages. Before, English was left out of the translation languages. The plugin encoding now always follows the native language, so an encoding saved by an earlier version is ignored
- [CHANGE] Every message of the Auto Translate tab now appears in its message box. The provider status line below the box (for example CTranslate2: no model, ready, or the characters remaining) and the red message about a saved model that is no longer offered are gone as separate lines; their text is added to the box when the status changes or the warning applies, and an unknown source language is reported in the box instead of only the application log
- [FIX] Web translation (DeepL Free, Google Free) failed with "TLS initialization failed" because the release package was missing a Qt component. The package now includes it
- [FIX] Import Against Source Plugin now fills every entry the EET file translates. Tested on a full EET translation of a large mod: all 1130 translated dialogue responses, all dialogue choices and result script messages, all script messages, every faction rank, and item names whose translation is the same as the original now come through. Previously dialogue responses, dialogue choices and script messages were dropped or never matched, only the first rank of each faction was filled, and many item names were marked ambiguous
- [FIX] Dialogue topic hyperlinks and glossary terms now follow status changes right away. Setting a topic to Translated underlines it at once, and setting it back to In Progress or Untranslated (including Copy Original, Set Untranslated and edits in the table) removes the underline, instead of waiting for a restart. A typed translation now becomes a hyperlink only once its status is Translated, the same rule used when dictionaries are loaded
- [FIX] Importing an EET file now also brings in the names of birthsigns, races, lockpicks and probes, birthsign and race descriptions, skill descriptions, and the place names used in dialogue conditions, and files magic effect descriptions where the dictionary keeps them
- [FIX] The Claude and ChatGPT web translation providers now list current models. Claude Sonnet 4 and the other Claude models offered before had been retired by Anthropic, so translating with them returned an error. Claude offers Haiku 5.5 (default), Sonnet 5.5 and Opus 5.5, and ChatGPT offers GPT-6 Luna (default), GPT-6.2 Sol and GPT-6.3 Astra. A model saved in the settings that a provider no longer lists is still shown in the model selector and reported as a warning both in the log and in a red message below the model selector; select a current model to continue.
- [FIX] The DeepL web translation provider now sends real language codes. It sent the text {{target_lang_upper}} instead of a language code, so DeepL could not translate. It now sends codes such as ES and PL, English as EN-US and Portuguese (Portugal) as PT-PT. DeepL does not offer Catalan, Croatian, Galician or Serbian; translating to or from one of them now shows an error
- [FIX] The DeepL web translation provider now accepts keys of paid DeepL plans. It always used the DeepL Free server, which rejects every key that does not end in :fx, so users with a paid plan could not translate. Keys ending in :fx still go to the Free server and all other keys go to the paid server. The provider is now listed as DeepL instead of DeepL Free
- [FIX] Web translation no longer fails when an API key is saved with spaces before or after it, for example from pasting a key with a trailing space. The spaces are now ignored, so the DeepL, ChatGPT, Claude and Google providers accept the key
- [FIX] When a web translation provider answers with HTTP 429 (too many requests), Auto Translate now says that the provider is rate-limited or blocked from this network, for example a VPN, and suggests trying later, without the VPN, or with another provider. Google Free in particular throttles the shared address of many VPNs. Before, the generic network error text was shown.
- [FIX] Right-clicking a misspelled word in the Translation panel now opens a menu with up to ten spelling suggestions and Add to dictionary. Choosing a suggestion replaces the word, and Add to dictionary stops marking the word as misspelled. Before, the menu never appeared. Right-clicking a correct word, or any word while Spell Check is off, shows the usual editing menu
- [REMOVE] Export as Reference Pool is gone from the EET file menu. Use Import Against Source Plugin, which now brings in everything the EET file translates and gives a dictionary you can apply

### yEditor

- [NEW] Advanced Filters has a Conflict Display group with two checkboxes, Show CELL:NAM0 conflicts and Show LTEX:INTV conflicts. Both are off by default, so a cell that differs only in its object count and a land texture that differs only in its texture index still show as no conflict, as before. Turning one on shows those differences as conflicts with the usual colors in the navigation tree and the record view, and the cell object count row appears in the record view. The merged patch is not affected
- [NEW] Content you excluded from the merged patch now shows [Excluded] before its name: excluded plugins in the navigation tree and in their record view column header, excluded record types and records in the navigation tree, and excluded sub-records in the record view. Hovering the tag lists the rules that exclude it
- [NEW] yEditor can write the record view of chosen records to a JSON file from the command line, for automated checks: yEditor --dump-state out.json [--merge] --record TYPE:ID (--folder <path> | plugin1 plugin2 ...). It runs the same steps as the window with your settings, exclusion rules and locks, writes the rows exactly as the record view shows them, and closes without opening a window or saving anything else
- [NEW] The Appearance settings offer the Windows-1254 (Turkish) text codepage for viewing Turkish plugins
- [CHANGE] Advanced Filters now lays out its groups in three columns side by side, so the dialog is wider and shorter
- [CHANGE] In the record view, the reference row of a placed object now shows the plugin that placed it, the stored master number and the reference number, for example Morrowind.esm, master 1, ref 12345, instead of the reference number alone
- [CHANGE] The Log tab line of each merged record now ends with the reason for the merge instead of the list of plugins: the sub-records whose value comes from a plugin other than the winning one, grouped by plugin, for example (AODT: Patch for Purists.esm; INDX/BNAM: Tribunal.esm), or (same as winner) when all of them come from the winner
- [CHANGE] The merged patch now takes the effects of a spell, enchantment or potion as one list instead of merging them effect by effect. The whole list comes from the last plugin that changed it in any way (an effect added, removed, reordered or edited), and effects are never combined across plugins, so a merge cannot build a spell that no plugin has. Before, removing an effect from the middle of a list in one plugin while a later plugin kept the old list could leave the same effect twice. Leveled lists, inventories and faction reactions still combine the additions of all plugins
- [CHANGE] The merged patch now takes the conditions of a dialogue response as one list, with their comparison values, from the last plugin that changed the list in any way. Before, the winning plugin's conditions were always used, so a change to the conditions by a lower-priority plugin was lost when the winning plugin did not touch them. Conditions are never combined across plugins, because a mix of conditions from different plugins can change when the response appears in game
- [FIX] The merged patch now treats a deleted record as one change to the whole record. The last plugin that changes the record decides: when it deletes the record, the merged patch writes that deleted record as it is, and when a later plugin changes the record again, the record stays in the game and no fields from the deleted version are merged in. Before, a record that one plugin deleted and the last plugin changed could be written as deleted and lose its fields, and a deleted record could get fields from other plugins. This also applies to leveled lists: a leveled list that the last changing plugin deletes is written as that deleted record, without an item count or items from other plugins
- [FIX] The merged patch now takes an NPC's race, head, hair and gender together from the last plugin that changes any of them, so an NPC no longer gets a head or hair that does not fit its race or gender. The cost of a spell or enchantment, and the value of a potion, now come from the plugin whose effect list the merged patch uses. Before, the cost could come from one plugin and the effects from another
- [FIX] The merged patch now keeps values that belong together from one plugin: an ingredient effect with its skill or attribute, a class's major skills and its minor skills, a race's skill bonus with its skill, a color, a faction rank's requirements, and a region's weather chances. Before, two plugins could each contribute part, giving for example an effect with another effect's attribute, a class with the same major skill twice, or weather chances that sum to more than 100
- [FIX] The merged patch now merges region sounds by sound name. A sound that a plugin removes no longer comes back as a copy of the next sound, and a sound that a plugin adds keeps its own chance. The AI packages of an NPC or creature, and its travel destinations, now come as a whole list from the last plugin that changes them. Before, a package or destination that one plugin inserted shifted the others, so a follow or escort package could get the cell of another package and a destination the cell of another destination
- [FIX] The merged patch no longer takes the deleted or ignored flag of a record header from an earlier plugin when a later plugin changes the record. Both flags now come from the last plugin that changes the record, the same rule as for deleted records, so a record the last plugin edits is not hidden or deleted in the game by an earlier plugin. Only the persistent and blocked flags are still combined from several plugins; other header flags are taken from the last plugin
- [FIX] The merged patch now writes at most one quest marker for a dialogue response (name, finished or restart). The last plugin that changes the marker decides, including a plugin that removes it. Before, a marker that an earlier plugin added was kept next to the last plugin's marker, and the game used whichever came last, so an earlier plugin could finish or restart a quest that the last plugin only names
- [FIX] The merged patch now keeps the AI packages of NPCs and creatures in their order. An AI package that an earlier plugin adds after the others stays after them, with its follow or escort cell right after it. Before, an added wander package could move in front of a travel package, which changes the NPC's behavior
- [FIX] The merged patch now puts a sub-record that only an earlier plugin adds at its proper place in the record instead of at the end. For example, a dialogue response text an earlier plugin adds to a dialogue line now comes before its conditions instead of after the result script
- [FIX] Copying a sub-record, a field or a group into the merged patch now puts a sub-record the merged record lacks at its proper place in the record instead of at the end. For example, copying a name into an activator that has a script now puts the name before the script, and copying faction ranks puts them before the faction data. A new armor or clothing part still goes after the parts the record already has
- [FIX] Books, doors, races and armor now keep the sub-record order of Morrowind.esm, Tribunal.esm and Bloodmoon.esm in the record view and in the merged patch: a book's text comes before its enchantment, a door's model before its name, a race's powers before its description, and an armor's script before its armor data. Before, a sub-record that an earlier plugin adds could land in a different place than the Construction Set writes it
- [FIX] Armor and clothing now keep their body parts before the enchantment, as Morrowind.esm and OpenMW write them, in the record view and in the merged patch. An armor or clothing item where an earlier plugin removed the enchantment, the script or another sub-record that follows the body parts is now merged. Before, the merged patch skipped such a record and the Log tab showed an error
- [FIX] NPCs in the merged patch now keep their inventory before their spells and AI data, as Morrowind.esm and OpenMW write them. When plugins changed an NPC's or creature's inventory or spells, the merged list was moved to the end of the record, after the AI packages; it now stays where the record has it, and a list that only an earlier plugin adds goes in at its place. The record view lists an NPC's inventory before its spells
- [FIX] Placed objects now line up across plugins the way OpenMW resolves them. A master name written in a different letter case (morrowind.esm against Morrowind.esm) now matches the loaded master, a master that is loaded after the plugin or not loaded at all is no longer used, and an object whose master number is larger than the plugin's master count is no longer lumped together with the same number from other plugins. OpenMW treats the last two as new objects added by the plugin itself, and the record view says so: the reference row ends with ⚠ master not loaded before this plugin or ⚠ invalid master, a tooltip explains it, and the Log tab lists how many such objects each plugin has
- [FIX] The merged patch no longer gets cell records that only leave out a water height or ambient light setting an earlier plugin already set. The game keeps those settings from earlier plugins when a later cell omits them, so such records, for example Bthuand, changed nothing in game and are no longer written
- [FIX] The merged patch now keeps an NPC's Autocalc setting in step with its stats. When plugins disagreed on whether an NPC autocalculates its stats, the merged record could end up with full stats and Autocalc on, or autocalculated stats and Autocalc off, so the NPC could play with wrong stats in game. Autocalc is now on exactly when the merged NPC autocalculates its stats
- [FIX] Plugins excluded from the merged patch are no longer listed as masters of the patch. Previously an excluded plugin that shared records with merged ones, such as a groundcover plugin disabled during play, became a required master, so the game refused to start without it
- [FIX] The merged patch no longer writes ARMO and CLOT records with body parts out of order. When plugins disagreed on an armor's or clothing's parts, a part's male or female model could land after other data or on the wrong part, and OpenMW stopped with "Unknown subrecord BNAM". The merged record keeps the winning plugin's part order
- [FIX] The fog, summon and cell name fixes now respect merge exclusions. Excluding a record type such as CELL or CREA, or a single record, now keeps that record out of the merged patch even when one of these fixes would have changed it
- [FIX] Placed objects whose owner change is carried into the merged patch now point at the plugin that placed them. Previously the object kept the master number from the winning plugin, which could name a different file in the merged patch's master list, so the game changed the wrong object or none. The plugin that placed the object is now always a master of the merged patch, and when that plugin is excluded with a File rule the owner change is left out
- [FIX] The merged patch now removes an armor or clothing body part that an earlier plugin removed, when the winning plugin left that part as the master has it. Previously the part was kept
- [FIX] The record view now lines up armor and clothing body parts by body slot across plugins, including parts that have no male or female model. Previously every part was shown in file order, so a plugin that added or removed a part made the remaining parts look changed
- [FIX] The merged patch no longer leaves a move marker behind when it leaves out a moved placed object. When the plugin that placed an object is excluded with a File rule and another plugin moved that object to a different cell, the object is left out of the merged cell together with its move marker. Before, the marker stayed and made the game move the next object of the cell to the other cell and hide the excluded plugin's object
- [FIX] A moved placed object that the merged patch keeps now keeps a move marker that names it. When the patch added the owner of a moved object as a master, the object was renumbered but its move marker was not, so the game could move or hide a different object of the other plugin. Both numbers are renumbered together now
- [FIX] Copying one placed object of a cell into the merged patch now takes its own move marker with it. Previously the marker of a moved object stayed with the object before it, so the copy of the previous object carried a marker that named another object, and the copy of the moved object lost its marker, so the game could move or hide the wrong object
- [FIX] Copying a single sub-record of a cell into the merged patch now points a copied placed object at the file that owns it. Previously Copy Sub-Record to Active Plugin on a placed object's reference kept the master number of the plugin it came from, so the object could end up pointing at the wrong file or at none in the merged patch. Copying the whole cell, one placed object or a placed-object group already did this.
- [FIX] Copying a field of a placed object in a cell into the merged patch now points the object at the file that owns it. Previously Copy Field to Active Plugin on the object index of a placed object (or of a moved-object marker) kept the master number of the plugin it came from, so the object could end up pointing at the wrong file or at none in the merged patch.
- [FIX] The fog fix no longer leaves a move marker behind in the merged patch. The fixed cell carries none of the cell's placed objects, but when its first placed object was a moved one, the move marker in front of it was kept with the master number of the plugin it came from, so the game could move or hide an unrelated object
- [FIX] The fog fix no longer drops the placed objects of a merged cell. When plugins changed the placed objects of an interior cell with zero fog density, for example the owner of one object and the position of another, the merged patch kept the fixed fog but lost those objects, so their changes did not reach the game. The merged cell now keeps all of its placed objects together with the fixed fog density
- [FIX] A merged cell whose first placed object was moved by the winning plugin now carries that object's move marker once. Previously the marker was also kept in front of the cell's placed objects, so the merged patch held it twice
- [FIX] Excluding or including a sub-record from the record view context menu is now saved to the settings file at once. Before, the rule was written only when yEditor closed normally, so a crash or a forced close could lose it
- [FIX] yEditor now saves and restores its window size, position and panel layout in the same settings file as all other settings. Before, it used a yEditor.ini in the folder it was started from, so starting yEditor from a shortcut or another folder (for example from Mod Organizer 2) lost the window layout or created a second yEditor.ini there
- [FIX] The merged patch no longer writes records that match the winning plugin except for a trailing null character in a text. Some plugins, such as Tamriel_Data.esm, store a name or script text with one more zero byte at the end than other plugins, so a faction (for example Redoran), a dialogue response (for example BM_Rumors) or a leveled list that equals the winning plugin was written to the patch anyway. Such texts now count as the same, and the record is left to the winning plugin
- [FIX] The merged patch now removes a sub-record that a plugin between the master and the winning plugin removed, when the winning plugin left that sub-record as the master has it. Previously the sub-record was kept, so the removal did not reach the game
- [FIX] Right-click menus in yEditor now keep Lock in Merged Patch and the copy actions in the menu and grey them out, with a tooltip that gives the reason, when they do not apply: no active plugin, the record is already in the active plugin, the record type or row cannot be copied or locked, or the clicked plugin is not the merged patch. Before, these actions disappeared from the menu
- [FIX] The merged patch now keeps the damage range of a weapon or creature attack together. When two plugins between the master and the winning plugin both changed the same Chop, Slash or Thrust minimum and maximum of a weapon, or the same Attack 1 to 3 minimum and maximum of a creature, the merge took part of the pair from the lower plugin and part from the higher one, giving a range that no plugin had. The higher plugin now wins the whole pair.
- [FIX] Plugins that contain an empty sub-record (a sub-record with no data) no longer lose sub-records or records. Before, the sub-record after an empty one could be misread or dropped when plugins were merged, and a plugin that stores a zero byte after an empty sub-record, as MultiMark.esp does, stopped loading at that record, so saving it dropped that record and every record after it. Empty sub-records are now read the way OpenMW reads them, kept when loading, saving and merging, and written back as empty
- [FIX] The merged patch no longer collapses two stacks of the same item in a container, creature or NPC inventory to the first stack's count. Stacks of one item keep their own counts, a plugin's change to one stack is merged per stack, and an inventory that no plugin touched is no longer written as changed. Inventories still add the items of every plugin
- [FIX] The merged patch no longer writes an NPC record that only differs from the winning plugin in the size of its stats when plugins mix short (12 byte) and full (52 byte) stats. The record was reported as changed although the merged stats equal those of the winning plugin, so it was written to the patch needlessly.
- [FIX] The Lua handler scan no longer reads `.omwscripts` files that are not in the load order. OpenMW loads only the scripts listed as content files, but yEditor scanned every `.omwscripts` file in the data folders, so a disabled script file could still show Lua conflicts
- [FIX] The merged patch now treats the water height of a cell as one value, whether the plugins store it as INTV or WHGT. When a plugin between the first and the last switched the cell from one kind to the other, the merged patch no longer lost that change or mixed the two kinds, and merging the same plugins again no longer changes the patch. A plugin that leaves out the water height keeps the one it had from an earlier plugin.
- [FIX] A later change to a leveled list entry now beats an earlier plugin's removal of that entry. Before, the merged patch dropped an entry from a creature or item list whenever any plugin removed it, even when a plugin loaded after it changed the entry's level or listed it again. The plugin that changed an entry last now decides: a removal still wins when no later plugin touches the entry, and a later change or re-add beats the removal. The same applies to how many times an entry is listed.

## [0.1321] - 2026-11-30

### yEditor

- [FIX] Leveled list and container items are lined up by item again when comparing plugins. Since 0.1303 the rows were matched by position, so when a plugin added, removed, or reordered items, every row after that point compared different items. The same item now sits on the same row in every plugin, and an item listed more than once gets one row per copy, so the second copy lines up with the second copy in the other plugins
- [FIX] Dialogue response conditions are now compared by position, the way the game reads them: the first condition of each plugin sits on Condition #0, the second on Condition #1, and so on. Previously they were matched by their text, so the same condition in a different slot got its own row and a response could show more than its six conditions
- [FIX] The merged patch now takes a dialogue response's conditions together from the winning plugin. Previously conditions were merged one by one, so conditions from a lower-priority plugin could be mixed into the winning plugin's list, changing when the response appears in game
- [FIX] The merged patch no longer gets land texture records whose only difference is the texture index. That index is ignored when comparing plugins and shown greyed out, but the merge still carried a changed index over from a lower-priority plugin and wrote the record. The winning plugin's index is now kept, so these records are only merged when the texture file itself changes
- [FIX] The Locked Only filter in Advanced Filters now shows every record with a lock in the merged patch. Previously it showed only records locked as a whole, and records with only a sub-record, field, bit, or group lock were left out
- [FIX] The character-level difference highlight in the comparison panel now falls on the changed characters in texts with line breaks. Previously it moved one character further right after every line break, so in longer texts such as dialogue responses, books, and scripts it marked the wrong characters
- [FIX] Copying a cell by hand into the merged patch (whole cell, one placed object, or a placed-object group) now points each placed object at the file that owns it. Before, the objects kept the master numbers of the plugin they came from, which can name a different file in the merged patch. A cell in which any plugin has a placed object whose master is missing, loaded after its plugin, or out of range (shown with ⚠ in the record view) means the load order is wrong or a master is missing, so that cell is blocked as a whole: the auto-merge leaves it out of the merged patch with a warning in the Log tab, and every copy action on it (whole cell, placed object, group, sub-record, field, bit) is refused and greyed out with the reason
- [REMOVE] Mark as Guard Patch is hidden for now, and guard patches no longer affect the merged patch. It ignored every earlier plugin for the guard plugin's records, even where the guard agreed with them, and a later plugin that only restored the original value could undo the guard's fix. It will come back once it follows the guard only where it disagrees with the plugins before it. Plugins you marked as guard patches stay marked and are used again when the feature returns

## [0.1303] - 2026-11-15

### yTranslator

- [NEW] Importing a translation file against a source plugin. Right-click an EET file and choose Import Against Source Plugin to build a complete, applicable dictionary: yTranslator reads the plugin for the correct record structure and fills in the translations from the file, matching them up by their original text. Dialogue responses, dialogue choices, and place names now import alongside item and spell names, instead of only item names coming through. The app offers the matching plugin automatically by reading the file name, and lets you pick one by hand when it cannot find it; cancelling the picker aborts the import
- [CHANGE] The EET right-click action that produced a plain dictionary is renamed Export as Reference Pool, to make clear it creates a non-applicable reference dictionary rather than one that can be applied to a plugin. For an applicable result, use the new Import Against Source Plugin action instead
- [FIX] Editing one occurrence of an already-propagated translation now spreads the new text to all its duplicate occurrences again, keeping the whole group in sync. Previously only the single edited entry changed and the other duplicates kept the old text. Entries you manually finalized with another status (Translated, In Progress, Generated, and so on) are still left unchanged
- [FIX] Selecting a record now shows the Translation box scrolled to the top of the text, matching the Original box, instead of jumping to the end; long translations now start at the beginning when you select the entry
- [FIX] Importing a translation file now brings in weapon names and stores script message-box strings under the correct entries, recovering translations that were previously dropped or stored where they could not be matched
- [FIX] Importing a translation file against a source plugin no longer adds unrelated cell names from the master plugins to the dictionary. Only the place names the chosen plugin actually uses in its dialogue are added

### yEditor

- [NEW] A Show OpenMW Stubs item in the View menu hides or shows the double-extension OpenMW stub placeholder plugins in the navigation tree. It is off by default, so the placeholders stay out of the way while the real files they stand in for remain visible, and the choice is remembered between sessions. The toggle only changes what is shown; it never changes what is loaded
- [NEW] The Advanced Filters dialog has two new Special options. Locked Only restricts the navigation tree to records locked in the merged patch, and Excluded Only restricts it to records excluded from the merge by your exclusion rules. Both are off by default and may be combined with each other and the dialog's other criteria; when both are on, only records that are both locked and excluded remain
- [FIX] A value you change on a locked field (or locked record) is now kept in the merged patch. Previously, after you locked a record and then edited one of its values, rebuilding the merged patch reverted that value to what it was when you first locked it; the edit is now preserved through the merge for every lock scope
- [FIX] Editing a leveled list after a merged patch has been created no longer corrupts the plugin. Adding or removing an item now keeps the list's item count correct, so OpenMW and the Construction Set can read the file again instead of reporting it as unreadable
- [FIX] Leveled lists and containers that hold the same item more than once now show every copy as its own row, so the number of rows matches the list's real contents instead of collapsing the repeats into a single entry
- [FIX] Opening a plugin or folder from a different location while one is already loaded no longer closes the editor. The currently loaded folder is now unloaded first and the new selection is loaded in its place, instead of leaving stale records on screen that pointed at plugins no longer present. Loading stays single-folder: opening a new location replaces what was loaded rather than watching several folders at once
- [FIX] When loading a Mod Organizer 2 profile or opening a folder, a double-extension OpenMW stub (such as a `.omwgame.esp`, `.omwaddon.esp` or `.omwscripts.esp` placeholder) now also loads the real `.omwgame`, `.omwaddon` or `.omwscripts` file right after it, so its records are seen instead of only the empty placeholder. When a Mod Organizer 2 profile is missing the real file, a warning is logged and only the placeholder is loaded
- [FIX] The merged patch no longer rewrites a dialogue response's previous and next links from a lower-priority plugin. These links set the order dialogue responses appear in; they are now carried through unchanged from the winning plugin instead of being merged field-by-field, so dialogue ordering stays correct in-game
- [FIX] Editing a plugin no longer changes anything except the fields you edited. The plugin's author, description, flags, and master list are now kept exactly as they were, so mods stay sorted by author in tools like Mash. Previously, saving an edit replaced the plugin's author and description with yEditor's own text. When you copy records from other plugins into the active plugin, the plugins they come from are added to the end of its master list; existing masters are never removed or reordered
- [FIX] An edit to a locked field now survives restarting yEditor. Previously the saved lock kept the value from before the edit, so after a restart the next merge reverted your change
- [FIX] Changing the merge exclusion rules in Settings now refreshes the navigation tree right away, so the Excluded Only filter reflects the new rules instead of the old ones
- [FIX] The Lua scan no longer reads script lists from a mod's subfolders. OpenMW only loads `.omwscripts` files at the top of a data folder, but the scan also picked up example and test files tucked away in subfolders, which produced "script path does not exist" warnings and Lua conflicts that never happen in-game
- [FIX] Dialogue responses in a saved plugin now always sit under their own dialogue topic. Previously the merged patch wrote merged responses without the topic they belong to, so they were filed under whatever topic happened to come before them, or under none, and could appear in the wrong conversation or not at all. Each response is now written right after its topic, and the topic is taken from the winning plugin when the patch does not already contain it

### Both Apps

- [NEW] Everything shown in the Log tab is also written to yEditor.log or yTranslator.log in your temporary folder, started fresh each time the app opens and with the time on every line, so it can be read after the window is closed or attached to a bug report. Starting either app from a command prompt with `--console` also prints each line there as it happens, and `--debug` adds extra diagnostic lines marked [debug]
- [FIX] The character-level difference highlight now lines up correctly on text with accented or non-Latin characters. Previously, when a value contained letters such as Polish ł or ę, Cyrillic letters, or punctuation like an en-dash, the highlight marking what changed could be shifted by a couple of characters; it now falls exactly on the characters that differ

## [0.1264] - 2026-10-13

### yTranslator

- [NEW] The toolbar has a Clear button next to the search field that empties the filter, as an alternative to pressing Escape
- [NEW] NPC display-name entries now show the character's gender next to the name in the Annotations panel, the same way dialogue entries show the speaker's gender; it appears in dictionaries created after this change
- [CHANGE] The blue dialogue-topic highlighting in the Original and Translation boxes now appears only while editing a dialogue topic or dialogue response entry; on all other record types it is no longer shown. The green glossary highlighting is unaffected and still appears for every record type
- [FIX] Propagating a translation now only applies to entries that are Untranslated. Entries with any other status — Translated, In Progress, Generated, and so on — are left unchanged

### yEditor

- [NEW] When two plugins change the owner of the same placed object in a cell (the person or faction who gets angry if you steal it), the merged patch now keeps that owner change instead of losing it. Only the owner is merged: the object otherwise stays exactly as the winning plugin left it, and no other placed objects are copied. This applies to changing an owner, adding one, or clearing one
- [NEW] In the navigation tree you can jump to a plugin by typing: with the tree focused, press a letter or number key and the selection moves to the next plugin whose file name begins with that character, wrapping back to the top after the last match. Only plugin rows respond, so the keys never land on a record
- [CHANGE] The window title now shows the [Active] marker before the active plugin's file name (for example "yEditor - [Active] Merged Patch.esp"), matching the [Active] label already shown in the navigation tree and record view
- [CHANGE] OpenMW Lua configuration records now show the readable name "Lua Config" in the navigation tree and the Advanced Filters record-type list, instead of the raw four-letter code
- [FIX] Editing a field (such as an NPC display name) on a loaded plugin now saves back to that plugin's original file. Previously, the save always wrote to the configured output directory, so edits on a plugin other than the merged patch would silently land in the wrong location
- [FIX] The cell conflict view no longer lines up unrelated placed objects as if they were the same object. When separate plugins each add their own object to a cell, those objects can share an internal slot number, and they were being shown stacked in one row with mismatched values. Objects are now matched by their true identity, so a plugin's edit to a base-game object still lines up with the original, while objects added independently by different plugins are shown as separate entries
- [FIX] A cell that differs between plugins only in its internal object count is no longer flagged as a conflict or override. That count is a meaningless bookkeeping value the game recalculates, so cells that are otherwise identical are now treated as identical
- [FIX] Inventory and spell lists now merge correctly when the master record has none: an item or spell added by a plugin is kept in the merged patch even if the base game record had no inventory or spells at all. Previously the addition was dropped unless the master already listed at least one entry of that kind
- [FIX] A record's Persistent and Blocked flags now merge across plugins instead of always taking the winning plugin's value. When one plugin changes a flag and another leaves it as the original, the change is kept, and the two flags merge independently so a change to one never discards a change to the other. Differences in these flags now also show as conflicts in the record view
- [FIX] Records no longer appear under the wrong record type (for example a script shown under Cell, or armor under NPC) in large load orders. A plugin whose data cannot be parsed cleanly now reports an error instead of silently showing records under the wrong type
- [FIX] Loading plugins whose master files are not present in the loaded folder no longer crashes the application. Each missing master is now reported in the Log tab, naming the plugin and the master it expects, and any record that cannot be read while conflicts are computed is skipped with an error message instead of ending the program
- [FIX] Editing a field now refuses characters that cannot be stored in the selected text codepage, showing an error next to the Apply button instead of silently dropping or replacing them
- [REMOVE] Removed the manual Save and Save All actions and the unsaved-changes asterisk. The merged patch, the active plugin's edits, and the merge locks are now saved automatically whenever they change, so there is nothing to save by hand and loading, unloading, cleaning, switching the active plugin, and closing never prompt to save

## [0.1233] - 2026-09-15

### yTranslator

- [CHANGE] Copy Original (F8), Set In Progress (F9), Set Translated (F10), and Set Untranslated (Del) now apply to every selected row instead of only the active one, and all four appear in the Records context menu with their shortcut keys shown; Set Untranslated clears the translation and sets the status to Untranslated, the same as pressing Del
- [CHANGE] The Statuses tab counts now reflect the active type filter, showing the tally within that subset (for example the counts for a soloed CELL type) instead of always counting the whole dictionary; the counts are not narrowed by the status selection or the search field
- [FIX] Converting a plugin now rewrites compiled script data correctly, so translated scripts run in the original Morrowind engine and open in the Construction Set without errors. Message boxes, say subtitles, and choice options keep their exact translated text (including multi-line messages that use the vertical bar), message-box buttons are translated, and a topic reference is no longer confused with an identically named creature or object elsewhere in the same script

### yEditor

- [NEW] Build a plugin by hand into any target, not only the merged patch. One loaded plugin is the active plugin, marked with an [Active] label in the navigation tree and record view, and it receives every copied record, sub-record, and field. Create New Plugin in the toolbar makes an empty plugin and sets it active; Set as Active Plugin in a plugin's right-click menu switches the target. The merged patch is active by default, so existing workflows are unchanged. Only one plugin is active at a time, and switching offers to save the current one first
- [NEW] Lock an entire record directly from the navigation tree: right-click a record under the merged patch and choose Lock in Merged Patch to freeze the whole record, or Unlock in Merged Patch to release it
- [NEW] Fields that must merge together as a pair are marked in the record view with a "> " prefix before both of their names, showing that the two values always come from the same plugin during a merge and are never split. This covers a creature's attack damage minimum and maximum, a weapon's chop, slash, and thrust damage minimums and maximums, and the magnitude minimum and maximum of enchantment, spell, potion, and ingredient effects
- [NEW] Show Optional Fields (View menu): adds a placeholder row for each single-occurrence sub-record a record can have but currently does not, drawn on a white background with light grey text, so you can see which fields are available to add. The choice is remembered between sessions
- [NEW] While editing a field, the Edit panel shows its accepted range next to the Apply button (for example "Range: 0 to 255" or "Range: up to 32 bytes"), so you know the limits before you type
- [CHANGE] Copy and remove record-view and navigation actions now read "Active Plugin" instead of "Merged Patch", since they target whichever plugin is active (the merged patch by default); locking remains available only on the merged patch, because a lock protects a value from the next auto-merge
- [CHANGE] Locked content is now shown by color instead of an icon: locked cells and locked records use a light blue background with blue text, and the 🔒 lock glyph has been removed from both panels. Content excluded from the merged patch is no longer marked at all — excluded plugins, records, and sub-records keep their normal conflict coloring, since exclusion only affects what the merge writes, not how content is shown
- [CHANGE] Record and navigation context menus are now ordered consistently in three bands: setters and copy actions first, then the reversible toggles (lock/unlock and exclude/include), then destructive actions last — Save and record removal — each band separated by a divider
- [CHANGE] The window title now shows the active plugin's file name (for example "yEditor - New Plugin.esp"), updating whenever you switch, create, load, or unload the active plugin; the unsaved-changes asterisk still appears after the name
- [CHANGE] The record header's flags are now shown as separate Persistent and Blocked rows, each reading Yes or No like other flags, instead of a single combined text line, so each flag can be compared per plugin
- [CHANGE] Inventory and spell lists now merge as a true three-way merge: entries added by any plugin are kept, changes follow load order (later plugins win), and an entry removed from the master by a plugin stays removed in the merged patch. Previously all entries were simply combined and removals were ignored
- [CHANGE] The record view now shows sub-records in a fixed order shared across every record type: the record header, then simple single-value fields (with any optional placeholder rows in their usual position), then data blocks that expand into sub-values, then repeating content such as inventory items, spells, and body-part slots. Because the order follows one shared sequence, a sub-record common to several record types (such as the display name or model path) always appears in the same relative position
- [CHANGE] The Advanced Filters dialog now lists record types by their readable names (Cell, Creature, Dialogue Response) matching the navigation tree, instead of the raw four-letter codes
- [CHANGE] The toolbar button that creates an empty active plugin is now labelled "Create New Plugin" (previously "New Plugin")
- [CHANGE] A field's validation error now appears in the Edit panel next to the Apply button, prefixed "Error:", instead of in the status bar at the bottom of the window
- [CHANGE] A leveled list's entry Count is no longer editable, since the game recomputes it automatically; selecting it shows "Auto-calculated, not editable" next to the Apply button
- [CHANGE] A record's ID field is no longer editable, since it identifies the record and renaming it in place would break references; selecting it shows "Record ID, not editable" next to the Apply button
- [CHANGE] Landscape (LAND) records are never written to the merged patch, since landscape is bulk terrain data that the merge cannot combine meaningfully. Landscape records still appear in the navigation tree so conflicts remain visible
- [CHANGE] Pathgrids, regions, scripts, and dialogue topics with their responses are no longer combined by the automatic merge, matching landscape: their content cannot be merged field by field, so they are left to load order. These records still appear in the navigation tree and can be copied into the active plugin by hand
- [CHANGE] A global variable's Name column in the navigation tree now reads its type as Short, Long, or Float instead of the raw single-letter code
- [CHANGE] Everything left out of the merged patch is now managed in one Excludes table under Merged Patch settings, replacing the separate sub-record and record-ID lists. Each row targets a plugin file, a record ID (regular expression), a whole record type, or a single sub-record. Right-clicking a record or sub-record in the record view still adds the matching rule
- [CHANGE] Excluding a sub-record or record type no longer hides it from conflict detection — conflicts are always shown for what the plugins actually contain, and exclusion only keeps the content out of the merged patch. The previous defaults that suppressed a cell's object count and a land texture's index as conflicts have been removed, so those differences now appear as normal conflicts
- [FIX] The navigation tree no longer jumps or scrolls away from where you were working when you exclude, include, guard, save, lock, or unlock — the scroll position and expanded state stay put
- [FIX] An unused skill or attribute slot in a record (such as a race's empty bonus-skill slots) now reads "None" in the record view instead of the raw number 4294967295
- [FIX] When one plugin defines an NPC with auto-calculated stats and another with full stats, the record view now lines the two up field by field: shared fields (level, disposition, reputation, rank, gold) compare correctly and the auto-calculated fields read "Auto" for the auto-calc version, instead of showing mismatched or garbage values
- [FIX] An NPC or creature's travel destination now reads "Travel Destination" in the record view instead of "Door Destination", and its destination cell is no longer mislabelled "Hair Model"
- [FIX] Locking a group now covers exactly the group members you selected, following the same rules as copying a group; the Lock and Unlock options are greyed out when the right-clicked cell has nothing that can be locked
- [FIX] Locking a text field — such as a name, model path, script, book text, or dialogue value — now actually holds its value through a re-merge; previously locking these variable-length fields appeared to work but the value was not preserved when the merged patch was regenerated
- [FIX] The Edit panel's left comparison pane now shows the value from the nearest earlier plugin that actually defines the clicked field, skipping columns that leave it empty, instead of only the immediately preceding column which could be blank
- [FIX] A deleted-record marker in the record view now reads "DELETED" instead of showing 0 or a raw value
- [FIX] Cell records now merge into the merged patch as a true three-way merge: cell settings such as water, sleep, and lighting merge per setting, and object references are combined so a reference added by any plugin is kept. Each placed object is treated as a whole — when plugins change the same reference, the last plugin's version of that object wins in full, so a reference is never left combining position from one plugin and ownership or lock state from another. Previously the merged patch simply took the last plugin's version of a cell, dropping every other plugin's cell changes
- [FIX] The plugin-loading progress bar now starts empty and fills as each plugin loads, instead of briefly showing as full at the start
- [FIX] The difference highlighting in the Edit panel comparison now lines up with the text it marks, instead of being shifted onto the wrong characters
- [FIX] Flag bits on a cell's placed objects (such as a door or lock flag) now read Yes or No in the record view, matching every other flag, instead of showing 1 or 0
- [FIX] When merging a spell, enchantment, or potion effect whose magnitude was changed by more than one plugin, the effect's minimum and maximum magnitude are now taken together from the same plugin. Previously the merge could pair the magnitude minimum with the effect's duration instead, producing a wrong magnitude range in the merged patch
- [FIX] Race records now merge field by field, so a race's skill bonuses, attributes, height, weight, and flags from different plugins are combined instead of the last plugin's entire race data replacing the rest
- [FIX] Faction reactions now merge by faction rather than by position, so reactions listed in a different order across plugins no longer drop or get mismatched; a changed reaction value follows load order and a reaction removed by a plugin stays removed
- [FIX] An NPC whose stats a plugin changed now carries that change into the merged patch, including when the change switches the NPC between auto-calculated and full hand-set stats. The stat block is resolved like any other field, so the last plugin in load order to change it wins instead of the change being dropped
- [FIX] The Edit panel's difference highlighting now shows on editable fields as well as read-only ones, and updates as you type. Differences are marked character by character — the removed characters on the left pane and the added characters on the right — instead of highlighting whole lines
- [FIX] Leveled list entries now merge per item instead of treating each item-and-level pair as separate: when a plugin changes an entry's PC level, or changes how many times an item appears, that change is applied with the last plugin in load order winning, instead of the old value being kept or the entry appearing twice. Items intentionally repeated for spawn weighting are preserved
- [FIX] Flag fields now merge one bit at a time, so changes to different flags of the same field made by different plugins are combined instead of the last plugin's whole set of flags overwriting the rest. This includes a leveled list's calculation flags (Calc for Each Item, Calc from All Levels) and the flag fields of NPCs, creatures, and containers
- [FIX] A book or scroll's skill is now read correctly in the record view (it was previously misread from the wrong bytes)
- [FIX] Start Script and Land Texture records now show their fields (script data, texture index and path) in the record view instead of raw bytes
- [FIX] Interior cells no longer show Grid X and Grid Y in the record view, since those coordinates only apply to exterior cells; the interior cell's data previously displayed meaningless numbers in those rows
- [FIX] Conflicting values are now colored in the record view even when only one plugin and the merged patch define a record; previously a differing merged-patch value showed in the plain no-conflict color instead of the conflict colors
- [REMOVE] Direct in-place editing of loaded plugins has been removed, along with its Editing settings page. Records are now built up by copying into the active plugin (the merged patch by default), and only the active plugin's column receives changes

### Both Apps

- [CHANGE] The log panel no longer wraps long lines; instead it scrolls horizontally, so each log entry stays on one line

## [0.1135] - 2026-09-04

### yTranslator

- [NEW] Added Spanish and Portuguese, plus Czech, Slovak, Slovenian, Croatian, Romanian, Ukrainian, Bulgarian, Serbian, Dutch, Swedish, Danish, Norwegian Bokmal, Finnish, Catalan, and Galician as target languages; Finnish can be translated but has no spell-check dictionary
- [NEW] Apply Topic Tags in a dictionary's right-click menu: wraps dialogue topics found in the text of dialogue responses in hyperlink tags so they appear as clickable links in-game. It also tags inflected forms of topics (read from the dictionary's generated .top file) where they do not collide with a direct topic link. All dialogue responses are tagged regardless of their status, excluding voice lines. Changes are recorded in history and can be reverted, and re-running refreshes the tags rather than duplicating them
- [NEW] Remove Topic Tags in a dictionary's right-click menu: strips all topic hyperlink tags from dialogue responses; the change is recorded in history and can be reverted
- [NEW] While editing a dictionary, the Annotations tab lists the inflected topic forms (from loaded .top and .mrk files) related to the current entry's translation, under an Inflection section. When any form of a topic appears in the text, every known form of that topic is listed, not only the one present. The tab is now a two-column table showing each annotation and its source file, with resizable columns
- [NEW] Editable AI translation prompt: a Prompt tab in the Auto Translation settings holds a single system prompt shared by all AI providers, with a Reset to Default button to restore the built-in prompt. The prompt is a template with placeholders for the source and target languages, the marked examples, and the known dialogue topics, so you control where each part appears. A read-only Preview tab shows the full prompt as it will be sent, with the languages and examples filled in
- [NEW] Toggle buttons beside the Next button control what is marked in the translation editor: H, I, and G turn hyperlink, inflection, and glossary highlights on or off, and S, Gr, and W toggle spell check, grammar check, and whitespace markers. Turning a highlight off lets a lower-priority one take over the same word — for example disabling hyperlinks reveals the inflection highlight underneath. The S, Gr, and W buttons stay in sync with the matching View menu items, and the highlight choices are remembered between sessions
- [NEW] Language settings show whether the native spell-check dictionary loads and which one, so a missing or broken dictionary is visible at a glance
- [CHANGE] Inflected topic forms are highlighted in the editor with their own color, distinct from dialogue topics and glossary terms
- [CHANGE] Localization files (.cel, .top, .mrk) no longer show the Status column or the Statuses filter, since their entries have no status
- [CHANGE] Language settings now list the foreign and native languages in alphabetical order
- [CHANGE] The Encoding line in Language settings is now shown in the normal text color instead of a greyed-out note
- [CHANGE] Sync Scrolling now remembers its on/off state between sessions instead of always starting enabled
- [CHANGE] The History panel now lists the selected entry's changes as a plain list; right-click a change and choose Revert to restore it, instead of a Revert button on every row
- [CHANGE] Grammar issues in the translation editor are now marked with a wavy underline, like spell check (amber for grammar, red for spelling), instead of a background highlight
- [CHANGE] The over-the-byte-limit part of a translation now uses the same highlight color as forbidden characters, so all validation problems share one color
- [CHANGE] The @ character is no longer treated as a forbidden character, so translations containing topic tags no longer show a validation error
- [CHANGE] The Tools menu entry and its dialog title "Merge Dictionaries" are now named "Dictionary Merger"
- [CHANGE] Hyperlink and glossary annotations are now built only from entries with the Translated status, so unverified translations no longer contribute topic links or glossary terms
- [CHANGE] When editing a localization file, the two columns are now labelled for the file type: Cell and Translation for .cel, Topic Form and Topic for .top, and Translation and Topic for .mrk
- [CHANGE] History entries now show the status in square brackets to match the timestamp style
- [FIX] The validation status now states the reason when a translation is invalid (for example the byte limit it exceeds, or the forbidden character it contains), instead of only the character count
- [FIX] A translation is now propagated to other entries with the same source text even when the translation is identical to the original (a proper noun), while entries that already hold that text are left untouched
- [FIX] An invalid translation (containing a forbidden character or exceeding the byte limit) is marked with the Error status and is no longer propagated to other entries; propagation also skips any entry whose record type cannot hold the text within its own byte limit
- [FIX] Topic tag markers in the editor are no longer shown as underlined colored web-style links; the tagged text now renders normally while recognized topics keep their background highlight
- [FIX] Grammar and topic highlights in the translation editor now refresh correctly when text is edited back to its original value — removing a double space now clears the grammar mark, and reverting a broken topic tag to a valid form restores its highlight

### yEditor

- [NEW] Sync Scrolling: a View menu toggle binds scrolling between the two comparison panes in the Edit panel, so both sides move together; the state persists between sessions
- [NEW] When a field edit is invalid, the reason is shown in the status bar instead of only marking the field red
- [NEW] Remove Record from Plugin: right-click a record in a loaded plugin to delete it from that plugin; the record is dropped when the plugin is saved. This cannot be undone. The option is greyed out unless editing is enabled
- [NEW] Copy Record to Merged Patch is now also available by right-clicking a record in the navigation tree, copying the whole record into the merged patch
- [NEW] Copy Bit to Merged Patch: right-click an individual flag (such as a body part's Female flag) to copy just that one bit into the merged patch, leaving the record's other flags untouched
- [NEW] Selecting a response under the Dialogue Responses group now shows that response text in the Edit panel comparison, instead of clearing the panel
- [NEW] Each dialogue condition now reads as a plain sentence (for example "Function Choice == 1"), with the raw condition text shown and editable underneath
- [NEW] History tab: a tab beside the Edit and Log panels lists the field edits and record removals made during the current session, newest first. The history is not saved and resets when plugins are unloaded
- [NEW] Diff button in the Edit panel toggles the difference highlighting between the two comparison panes. When on, lines that changed between the plugins are highlighted (removed text on the left, added text on the right); when off, both panes show plain text. Differences are compared ignoring leading indentation, so a script that differs only in spacing shows as unchanged while each pane keeps its original layout
- [NEW] The main window now opens immediately at startup, with a progress dialog shown while the previous session is restored and while plugins are loaded or a merged patch is created, instead of a blank wait until everything is in memory
- [NEW] Lock in Merged Patch: right-click a cell in the merged patch column to lock a whole record, a sub-record, a decoded field, or a single flag bit. A locked cell shows a lock icon, keeps its current value, and is re-applied unchanged after you regenerate the merged patch, so the auto-merge cannot overwrite it. Locks are remembered between sessions. Right-click again to unlock
- [CHANGE] Direct editing of loaded plugins is now turned on from a new Editing page in Settings (with a warning that it can break a plugin) instead of the toolbar button, and the choice is remembered between sessions. The merged patch remains editable at all times regardless of this setting
- [CHANGE] The Lua tab's conflict list is now a two-column tree, showing the handler as interface and method in the first column and its type argument in the second, and it starts collapsed so only the mod names are shown
- [CHANGE] Lua handler conflicts now use the same conflict colors as plugin records, with the color carried up to the mod name so a conflicting mod is visible without expanding it
- [CHANGE] Selecting a Lua handler conflict now shows only its Classification and Handler Body in the Edit panel, colored by the conflict severity; the interface, method, type, script path, and callback rows are no longer listed since they added no comparison value
- [CHANGE] The dialogue INFO chain now shows each plugin's response text for every INFO and highlights conflicts where plugins give the same INFO different text, instead of only showing a checkmark for presence
- [CHANGE] A merged patch can now be created with a single plugin loaded, instead of requiring at least two. With one plugin the patch starts empty and serves as a scaffold to copy records into by hand
- [CHANGE] Sub-record row labels in the record view no longer repeat the record type; a record's identifier and name rows now read "NAME - ID" and "FNAM - Name" instead of "NAME - Activator ID" and "FNAM - Activator Name"
- [CHANGE] A flag sub-record's individual flags now appear directly under the sub-record row in the record view, without a redundant intermediate "Flags" grouping row
- [CHANGE] A data sub-record that decodes to a single field now shows that field as a nested row under the sub-record instead of printing the value inline on the sub-record row
- [CHANGE] The dialogue response list is now a single collapsible "Dialogue Responses" group in the record view instead of a flat separator followed by loose rows
- [CHANGE] The status bar now reads "mode | path | plugin" (for example "MO2 | ...profiles/Default | Morrowind.esm") and no longer appends the selected record type and id
- [CHANGE] Each faction reaction now appears as a single collapsible "Faction Reaction" group in the record view, pairing the reacting faction with its reaction value, instead of separate loose rows
- [CHANGE] Sub-records that repeat within a record (such as a container's items and an NPC's spells) are now numbered in the record view, so each row reads "NPCO - Item #0", "NPCO - Item #1", and so on; sub-records that appear only once are left unnumbered
- [FIX] The Edit panel comparison now leaves a pane blank when the corresponding plugin has no version of the selected sub-record, instead of showing stray placeholder characters
- [FIX] Merging a record where two mods change different parts of the same multi-byte value (such as a weapon's stat) no longer produces a spliced value that neither mod set; each value is now taken whole from one mod
- [FIX] Merging a faction where two mods change different rank requirements now keeps both changes, combining the requirement data field by field instead of taking the whole block from a single mod
- [FIX] Copy Field to Merged Patch now works for fields shown under a grouping heading (such as a class's major and minor skills); previously the copy silently failed for those fields
- [FIX] Faction reaction values now line up by faction across plugin columns in the record view, instead of being matched by position so different factions shared a row
- [FIX] Editing a dialogue condition now updates that condition in place instead of adding a duplicate condition
- [FIX] The merged patch is now always loaded last, regardless of where MO2 or OpenMW places it in the load order, so its column stays at the far right and it wins over the plugins it merges
- [FIX] When several plugins each change the same field of a record and the last plugin reverts it to the original, the merged patch now keeps the change from the latest plugin that made one, instead of the earliest
- [FIX] Armor and clothing body-part records now merge correctly: a female or male body-part name added by one plugin is carried into the merged patch in its own body-part slot, instead of being dropped or attached to the wrong body part
- [FIX] Creature attack damage values (minimum and maximum for each of the three attacks) now merge as whole values, so a merged creature no longer ends up with a corrupted attack range
- [FIX] The Edit panel Diff highlighting now colors both comparison panes as soon as a record is selected, instead of coloring only the left pane until the Diff button was toggled off and back on

## [0.1060] - 2026-08-31

### yEditor

- [CHANGE] Merged-patch context menu actions renamed for clarity: "Remove Sub-Record", "Remove Group", and the navigation tree's "Remove" are now "Remove Sub-Record from Merged Patch", "Remove Group from Merged Patch", and "Remove Record from Merged Patch"
- [FIX] Text with accented or non-English characters (such as the curly quotes in book text) now renders correctly using the codepage chosen in settings, instead of showing replacement symbols
- [FIX] Changing the text codepage in settings now updates the navigation tree and record view immediately; the Edit panel updates the next time a record cell is selected
- [FIX] Clean All now works with a single loaded plugin, instead of wrongly reporting that two plugins are required
- [FIX] Excluding a sub-record now affects only top-level sub-records; a rule like `CELL:DATA` no longer also strips the matching sub-record from every referenced object inside cells during merge
- [FIX] Scanning for Lua handler conflicts no longer crashes when a mod contains files or folders whose names use accented, Cyrillic, or other non-English characters; such scripts are now read correctly, and an unreadable folder is skipped instead of aborting the scan

## [0.1054] - 2026-08-30

### yTranslator

- [NEW] Enchantment annotation: FNAM entries for weapons, armor, clothing, and books now show the enchantment ID in the Annotations panel when the item is enchanted
- [NEW] Revert from record table context menu: right-click selected entries → Revert restores previous text and status from history
- [NEW] Encoding line in Language settings: shows which codepage the selected native language uses for plugin text
- [NEW] Mark records as AI translation examples: right-click records to mark up to twenty as style examples sent to the AI provider
- [NEW] Fetch available models from the provider: a Refresh control in the Auto Translate panel pulls the current model list from the provider
- [CHANGE] Settings: "Providers" page renamed to "Auto Translation" with three tabs — Local Models, Web Providers, and Examples
- [CHANGE] Model selection moved from Settings into the Auto Translate panel
- [CHANGE] Find & Replace moved from the filter toolbar into its own tab in the left panel, after Statuses
- [CHANGE] History tab moved to the end of the bottom-left tabs; each history entry now shows its status and timestamp
- [CHANGE] Find & Replace no longer has a batch Undo button — each replacement is recorded in edit history and revertable per-entry
- [CHANGE] Localization documents (.top, .mrk, .yaml) no longer show the ID and Key columns, since those entries have no record type or key — only Original, Translation, and Status are shown
- [FIX] Web translation providers that send form-encoded requests now work — the request was previously rejected for a missing content type
- [FIX] Numeric web provider settings (such as a temperature value) are now sent as numbers, so providers that require a numeric field no longer reject the request
- [FIX] Quoted values in localization YAML files now decode \n and \t escapes into real line breaks and tabs instead of showing them as literal characters
- [FIX] Localization YAML block scalars written with the keep indicator (|+) are now read correctly instead of being treated as broken entries

### yEditor

- [NEW] Enable Editing: a single toolbar toggle makes decoded fields editable in the Edit panel for all plugins (combobox for flags and enums); starts disabled each time the app opens
- [NEW] View menu: Toggle Sidebar and Toggle Bottom Panel hide or show the navigation and edit/log panels; state persists across sessions
- [NEW] Lua handler conflict detection in a separate Lua tab: scans OpenMW Lua scripts and highlights conflicting handler registrations between mods
- [NEW] Exclude Sub-Record from context menu: right-click any sub-record row to add it to the exclusion list
- [NEW] Toolbar search: filter the navigation tree by record ID or display name with case-sensitive and regex support
- [NEW] No Filters button on the toolbar: clears Conflicts Only, the search field, and the advanced filter in one click
- [NEW] Save edited plugins on demand: right-click a plugin to save it, or use Save / Save All in the File menu; plugins with unsaved changes are marked with an asterisk in the plugin list and the window title
- [CHANGE] Filter dialog moved from View menu to toolbar button
- [CHANGE] Settings reorganized: Sub-Record Rules merged into Merged Patch page, Paths renamed to Output Paths, record type checkboxes replaced by TYPE:* syntax
- [CHANGE] File Header shown as flat entry at the top of each plugin (no nesting)
- [CHANGE] Unknown/binary sub-records now display hex bytes instead of placeholder
- [CHANGE] View menu: "Hide Duplicate Columns" renamed to "Show Only One Column Per Plugin", "Show Deleted Strikeout" renamed to "Strike Out Deleted Records" (disabled by default)
- [CHANGE] Conflicts Only, Advanced Filters, and search now compose: all active filters combine as a logical AND instead of overwriting each other
- [FIX] Record view context menu now works when right-clicking the label column
- [FIX] A plugin can no longer be both a guard patch and excluded from the merged patch — setting one clears the other
- [FIX] Edit panel now shows the full multi-line content of text sub-records (book TEXT, script SCTX/BNAM) instead of only the first line
- [FIX] Decoded fields inside CELL reference groups (X/Y/Z Position, rotations, door destinations) can now be edited when Enable Editing is active
- [FIX] Decoded fields grouped under a heading (creature stats attributes, stats, skills and attacks, and similar grouped fields) can now be edited when Enable Editing is active
- [FIX] Empty sub-records (e.g. FNAM with no display name) can now be edited — previously the empty value blocked the edit panel
- [FIX] Exclude Sub-Record context menu no longer adds duplicates if the rule already exists
- [FIX] Excluding a sub-record from context menu now immediately greys out the row in the record view
- [FIX] Excluded sub-records now grey out their decoded children (fields, flags) as well
- [FIX] Dialogue conditions (INFO records) now read as a single line such as `Journal "IL_TalosTreason" >= 10`, grouped under a numbered Condition entry; the condition type and comparison operator show as words (Journal, Dead, Local, `==`, `>=`), function conditions show the function name, variable conditions show the variable storage type, and the comparison value appears as a sub-record, instead of raw hex bytes

### Both Apps

- [NEW] Linux support: builds with CMake and system libraries, AUR package available
- [NEW] Cross-platform resource paths: shared data in `/usr/share/yampt/`, user data in `~/.yampt/`
- [FIX] Disabled widgets now show greyed-out text on all platforms
- [FIX] Workspace sidebar no longer shows a duplicate "Workspace" node when paths differ only by trailing slash
- [FIX] Converting a plugin whose master reference or file name has no extension no longer crashes
- [FIX] Converting a malformed plugin where a dialogue response appears before its topic no longer produces corrupted output
- [FIX] Cell names with accented or Cyrillic letters referenced in scripts are now translated correctly instead of being cut off at the first non-ASCII character
- [FIX] Case-insensitive search, glossary matching, and text highlighting now work for accented and Cyrillic letters, so a word matches regardless of the case of its non-ASCII letters

## [0.940] - 2026-07-29

### yTranslator

- [NEW] Find/Replace dialog (Tools menu) with regex, case sensitivity, and batch undo
- [NEW] "Replaced" status assigned to entries modified by Find/Replace
- [NEW] EET file import: export ESP-ESM Translator dictionaries to JSON (partial support)
- [NEW] Generate localization files (.cel, .mrk, .top) from dictionary with Hunspell inflection
- [NEW] Full script preview: selecting a script entry shows the entire script source in Preview tab
- [NEW] Script source stored as reference data in dictionaries for context lookup
- [NEW] Sync Scrolling: View menu toggle to bind scrolling between original and translation panes
- [NEW] Grammar check: quoted text highlighted in lighter color for visual distinction
- [NEW] Web translation providers: config-driven architecture (DeepL, Google, Claude via JSON config files)
- [NEW] Translation settings page: table showing all providers with API key fields
- [NEW] Translation engine: pre-substitution of glossary terms before sending to AI model
- [NEW] Translation engine: SCTX/BNAM tokenization — only translatable strings are sent to model
- [NEW] Inline table editing: double-click Translation column to edit single-line entries directly
- [NEW] Lua l10n workflow: auto-pairs foreign/native YAML files in the same directory
- [NEW] Lua l10n workflow: opening a native YAML allows editing, opening a foreign YAML shows read-only reference
- [NEW] Lua l10n workflow: save writes only translated entries to the native file
- [NEW] Lua l10n workflow: Make Translation creates a scaffold native file with all keys
- [NEW] Merge Dictionaries in Tools menu
- [NEW] View menu: Spell Check toggle
- [NEW] Spell check dictionaries: added de_DE, fr_FR, ru_RU, it_IT, hu_HU
- [NEW] First run dialog: added Italian and Hungarian languages
- [NEW] Language list externalized to `languages.json` — add new languages without recompiling
- [CHANGE] Status filter moved to a dedicated Statuses tab (same interaction as Filters tab)
- [CHANGE] Language settings: simplified panel (foreign/native language, spell check, tags)
- [CHANGE] Script editor: `say` keyword sound file path hidden from display and translation
- [CHANGE] Book Preview tab renamed to Preview
- [CHANGE] Translate tab renamed to Auto Translate
- [CHANGE] "Model" status display renamed to "Generated"
- [CHANGE] Filters and Statuses are now fully independent (no cross-reset)
- [CHANGE] YAML context menu: foreign files show "Make Translation", native files show "Save"
- [CHANGE] YAML files in workspace auto-loaded on startup
- [CHANGE] Translation button populates the translation editor with result
- [CHANGE] Translation button only works on untranslated entries
- [CHANGE] Translation button commits immediately and advances to the next row
- [CHANGE] Translation button works for YAML documents (not just dict)
- [CHANGE] Inline table editing advances to the next row after commit
- [CHANGE] Read-only documents disable editing actions in menus and shortcuts
- [CHANGE] Make Dict and Make Dict with Base merged into single "Make Dictionary" menu item
- [CHANGE] Make Base dialog: removed dictionary combo box (uses language settings)
- [CHANGE] Language settings: encoding and translation target auto-derived from language selection
- [CHANGE] Language settings: spell check auto-set to None when dictionary not found
- [CHANGE] All operation dialogs use consistent 450×400 initial size
- [CHANGE] Convert/Create: preserves original file timestamp
- [CHANGE] "Make Base" renamed to "Make Base Dictionary"
- [CHANGE] "Convert" renamed to "Convert Plugin"
- [CHANGE] "Create" renamed to "Create Patch Plugin"
- [FIX] Annotation highlight misalignment
- [FIX] EET import: raw SCTX script bodies no longer imported — only extracted translatable strings (MSGB, CELL, SAY, DIAL) are converted
- [FIX] Dictionary marked dirty on row click without editing
- [FIX] SCTX/BNAM validation: quotes no longer flagged as forbidden characters
- [FIX] Whitespace markers: newline indicator now visible at line breaks
- [FIX] Spell check: dictionary now loads correctly on startup
- [FIX] Grammar check: missing punctuation no longer flagged while cursor is at end of text
- [FIX] Propagation: entries with leading/trailing whitespace differences now match correctly

### yEditor

- [NEW] Dialogue INFO chain resolved using OpenMW ordering algorithm (PNAM-based insertion)
- [NEW] Plugin cleaning: removes evil GMSTs and junk cells from all loaded plugins
- [NEW] Header repair: update master file sizes in plugin headers to match actual files on disk
- [NEW] Header repair: update plugin version to 1.3
- [NEW] Cleaning settings page with toggleable removal options
- [NEW] Sub-Record Rules settings page for configuring conflict and merge behavior
- [NEW] Guard Patch: plugins before guard are excluded from merge for records the guard contains
- [NEW] Status bar shows load mode and path
- [CHANGE] Sub-record conflict rules applied at runtime (changes take effect immediately after settings)
- [CHANGE] Right panel columns redistribute on resize to fill available width
- [CHANGE] Nav tree decodes codepage characters correctly
- [CHANGE] Filter dialog: record type list unchecked by default (all unchecked = show all)

### Both Apps

- [NEW] Localization support: all UI strings wrapped with `tr()` for Qt translation system

## [0.842] - 2026-07-05

### yTranslator

- [NEW] Settings dialog (appearance, shortcuts, language, translation engine)
- [NEW] Workspace folder watches for file changes and refreshes automatically
- [NEW] Multi-layer highlighting (MWScript, hyperlinks, glossary, forbidden characters)
- [NEW] Merge dialog for combining dictionaries
- [CHANGE] Consistent syntax coloring across all editor panels

### yEditor

- [NEW] Automatic merged patch creation (leveled lists, dialogues, three-way object merge)
- [NEW] Fog fix, summon fix, and cell name fix applied automatically to merged patches
- [NEW] Copy records, groups, or individual fields to the merged patch via right-click menu
- [NEW] Remove records and groups from the merged patch via right-click menu
- [NEW] Decoded field view for CELL objects, leveled lists, containers, factions
- [NEW] Advanced filter dialog (conflict level, override status, record type, ID, name, deleted records)
- [NEW] Side-by-side text comparison panel
- [NEW] Settings dialog (appearance, paths, merge options)
- [NEW] Session persistence — remembers loaded plugins and window state between runs
- [NEW] Configurable merge: exclude plugins or records by pattern, toggle record types and automatic fixes
- [CHANGE] Conflict coloring now works at the individual field level (not just whole records)
- [CHANGE] Navigation tree inherits worst-case conflict color from children up to file level
- [CHANGE] Entries from different plugins aligned by content identity (item ID, object index, rank) instead of file order

### Both Apps

- [NEW] Dark mode

## [0.735] - 2026-06-21

### Both Apps

- [NEW] yTranslator: translation workbench with spell check, annotations, history, and translation suggestions
- [NEW] yEditor: plugin conflict viewer and merged patch creator (xEdit-like)
- [NEW] JSON dictionary format with per-entry status tracking
- [CHANGE] Rewritten from scratch as a Qt6 application suite
