# TODO

Ordered by priority, highest first. Wrong merge results come before everything else.

## Medium
- Cell reference master resolution (f5008a2 audit, not seen in real data): resolve_frmr (plugin_scan.cpp) matches master names case-sensitively while missing_masters matches case-insensitively, so a plugin that declares morrowind.esm against a loaded Morrowind.esm would not align with the master's objects; and every out-of-range master index maps to one shared frmr_unresolved_identity, so such objects from different plugins could share a row. scripts/analysis/find_frmr_master_issues.py found neither in the D: and NAS MO2 profiles — yEditor

- Copying a cell by hand keeps the source plugin's master numbers: copying a whole CELL from a plugin into the merged patch in yEditor (plugin_scan_t::copy_record_to_active and the merge_controller copy paths) does not call localize_cell_refs_to_active, so its placed references keep the master numbers of the source plugin's master list, which can name a different file in the merged patch. Only the auto-merge path rewrites them. Write a failing test first — yEditor
- Moved references: localize_cell_refs_to_active (plugin_scan.cpp) drops a reference whose owner is excluded or not loaded, but leaves the MVRF/CNDT marker that belongs to it, so the merged cell can hold a moved-reference marker without its reference. Decide how a moved reference is handled, pin it with a test — yEditor
- Re-saving a loaded merged patch is not tested: after opening an existing Merged Patch.esp from disk and saving it again, its placed references should keep pointing at the same files (rebase_active_masters maps their master numbers from the loaded MAST list to the new one). Add a test that saves, reloads and saves again with a changed master list — yEditor
## Testability
- Testability: state dump for automated checks — `--dump-state <file.json>` (or a debug hotkey) writes the navigation tree, active plugin, locks, exclusion rules and filter state as JSON, so end-to-end checks read exact state instead of the screen — yEditor
- Testability: headless yampt CLI commands for yEditor operations — create a merged patch from a folder or MO2 profile and edit a field in a plugin without the GUI, so merge regressions (e.g. the 963-plugin POTI check) run with no UI driving — CLI
- Testability: automation command channel — `--run steps.json` (or a local socket) that calls the controllers directly (open folder, set active, edit field, lock, create merged patch), implemented as its own controller rather than in the main window; UI driving would then only be needed for menu/widget wiring — yEditor

## yTranslator
- User report (miamian, regression): the Annotations panel no longer shows the purple Enchantment line for enchanted items (example: CLOT heartbite ring, Heartbite Ring); it used to. Find the commit that broke it, pin with a test — yTranslator
- let the user customize the colors in settings (bigger task than just adjusting defaults) — yTranslator
- colors blend together / hard to distinguish — adjust the palette so states are easier to tell apart (user reported with screenshot) — yTranslator
- Cross-workspace search window: search a phrase across all open dictionaries, results in a separate window with dictionary name column and highlighted match — yTranslator
- unify validation feedback across apps: yTranslator informs (three-tier, own validator) while yEditor blocks (binary, validator in yampt.core) — contradicts Consistent Across Apps; needs a design decision (shared validation core, unified message wording, deliberate block-vs-inform per app) before implementing

## Low
- Exclude Record menu may revert after Advanced Filters (unconfirmed): after Exclude Record from Merged Patch, the record's context menu offers Include Record, but after confirming Advanced Filters it offers Exclude Record again, while the rule stays in the ini and Excluded Only still matches. Seen only through the UI driver (scripts/e2e/run_suite.py --only exclude_record_toggle); confirm by hand first. Menu state comes from view_context_menu.cpp add_exclude_record_action reading settings_store merge_excludes() — yEditor
- Lua scan counts `.omwscripts` files that are not in the load order: OpenMW only loads omwscripts listed as content files, but `lua_scanner_t::scan` (lua_scanner.cpp) parses every `.omwscripts` at each data-folder root, so a disabled script file can still produce Lua conflicts. Pass the load order in and skip files not in it — yEditor
- guard_entry_computation (plugin_scan.cpp, from 9499737) catches every exception per conflict entry and skips it, so a real failure shows as a record without conflicts; nothing throws today (missing-master load of TR_Mainland without Tamriel_Data has no errors). Remove it if a no-fallbacks cleanup is done — yEditor
- Guard patch is hidden (plugin_session_t::guard_patch_enabled = false): make the merge follow .kiro/docs/reference/guard-patch-requirements.md (follow the guard only where it disagrees with the plugins before it; a later plugin equal to the master does not undo the guard; per field, bit and list entry), pin shockball and Com_Chest_11_k01 as tests, add the grey/purple record view coloring, then re-enable the menu, icon, manual and README entries and the user guide (.kiro/docs/reference/guard-patch-guide, move it back to docs/) — yEditor

## Merged patch location (yEditor)
Rules from the discussion:
1. The list shows only what the load mode sees. Open Folder: the files in the selected folder. MO2: the load order, each file taken from where MO2 finds it: overwrite, then the enabled mods from the highest priority, then game Data (the base ESMs). OpenMW: the `content=` list, each file taken from the last `data=` folder that holds it.
2. The output folder is the save path for new files: the merged patch, cleaned plugins and new plugins. By default it points to a location the mode sees. The defaults are already set in settings_store.cpp, relative to the load base path: Open Folder empty (the selected folder), MO2 `../../overwrite` (from the profile folder), OpenMW `data` (the `data` folder next to `openmw.cfg`).
3. After saving to a location the mode sees, the list is refreshed from the load mode under rule 1. After saving to a location the mode does not see, the list stays as it is and a warning is written to the log. A newly saved file that the mode sees but that is not yet in `loadorder.txt` or `content=` is added to the list the way the tool would add it (simulated at the end of the list). yEditor does not write `loadorder.txt` or `openmw.cfg`; MO2 or OpenMW adds the file to its own list when it next runs. After a reload the list follows rule 1 again, so with OpenMW a patch that is not in `content=` is no longer listed.
4. Modified time: saving the active plugin keeps its modified time; creating a new plugin gives it the current time; cleaning a plugin keeps its modified time. The merged patch is always shown last in the list in every mode, whatever its place in `loadorder.txt` or `content=`, and every save of the merged patch gives it the current time, also when it is the active plugin.
5. Plugins loaded from MO2 overwrite show an `[Overwrite]` label next to the icon (the icon stays); the tooltip lists the copies MO2 does not use. No extra rows for those copies.
Current behavior (read from plugin_session.cpp, merge_controller.cpp, plugin_workspace_view.cpp, not run):

| # | Mode | Where `Merged Patch.esp` is | Listed | Position in the list | Saved to |
|---|---|---|---|---|---|
| 1 | Open Folder | In the selected folder | Yes, that file | Its place in the folder order | That file |
| 2 | Open Folder | Not in the folder, but in the output folder | Yes, loaded from the output folder after the folder loads | Added at the end | That file |
| 3 | Open Folder | Nowhere | No, the log says "merged patch not found" | — | New patch to the output folder on Create Merged Patch |
| 4 | MO2 | In overwrite, in `loadorder.txt` or not | Yes, the overwrite copy | Always moved to the end | The overwrite file |
| 5 | MO2 | Only in a mod folder, listed in `loadorder.txt` | No, removed from the list | — | New patch to the output folder on Create Merged Patch |
| 6 | MO2 | In a mod folder and in overwrite | Yes, the overwrite copy only | Always moved to the end | The overwrite file |
| 7 | MO2 | Nowhere | No | — | New patch to the output folder on Create Merged Patch |
| 8 | OpenMW | In one or more `data=` folders, in `content=` or not | Yes, the copy in the last `data=` folder that holds it | Always moved to the end | That file |
| 9 | OpenMW | Nowhere | No | — | New patch to the output folder on Create Merged Patch |

In every row: a loaded file named exactly `Merged Patch.esp` (case-sensitive) becomes the active plugin; saving goes back to the listed file and the output folder setting is used only when no merged patch is listed; in MO2 mode the patch is always read from overwrite, whatever the MO2 output folder setting is; plugins from overwrite get the ⚡ icon but the merged patch shows ⚙, and there is no text tag; the locks file is always in the output folder; other created plugins follow rows 4 and 8.
