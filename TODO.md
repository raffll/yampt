# TODO

Bugs take precedence over features — always fix what is broken before adding anything new.

## Bugs
- Exclude Record menu may revert after Advanced Filters (unconfirmed): after Exclude Record from Merged Patch, the record's context menu offers Include Record, but after confirming Advanced Filters it offers Exclude Record again, while the rule stays in the ini and Excluded Only still matches. Seen only through the UI driver (scripts/e2e/run_suite.py --only exclude_record_toggle); confirm by hand first. Menu state comes from view_context_menu.cpp add_exclude_record_action reading settings_store merge_excludes() — yEditor

- Lua scan counts `.omwscripts` files that are not in the load order: OpenMW only loads omwscripts listed as content files, but `lua_scanner_t::scan` (lua_scanner.cpp) parses every `.omwscripts` at each data-folder root, so a disabled script file can still produce Lua conflicts. Pass the load order in and skip files not in it — yEditor

## Features
- Merged patch location: a merged patch can be in the loaded folder (Open Folder), in a mod folder or overwrite (MO2), in the per-mode output folder from Settings, or at a path the user sets. load_existing_merged_patch (merge_controller.cpp) only checks the output folder path, so a patch that is only in the load order is not used (logs "merged patch not found"), and with copies in both places the one picked is the loaded one by file name. Proposed rule: read the copy the game loads (the last Merged Patch.esp in the load order, overwrite included), else the user path or output folder; always save back to the file that was read (keeps b180c8d); create a new one at the user path, else the output folder. Reproduce each of the four places first and pin them with tests — yEditor
- Cell reference master resolution (f5008a2 audit, not seen in real data): resolve_frmr (plugin_scan.cpp) matches master names case-sensitively while missing_masters matches case-insensitively, so a plugin that declares morrowind.esm against a loaded Morrowind.esm would not align with the master's objects; and every out-of-range master index maps to one shared frmr_unresolved_identity, so such objects from different plugins could share a row. scripts/find_frmr_master_issues.py found neither in the D: and NAS MO2 profiles — yEditor
- guard_entry_computation (plugin_scan.cpp, from 9499737) catches every exception per conflict entry and skips it, so a real failure shows as a record without conflicts; nothing throws today (missing-master load of TR_Mainland without Tamriel_Data has no errors). Remove it if a no-fallbacks cleanup is done — yEditor
- Testability: state dump for automated checks — `--dump-state <file.json>` (or a debug hotkey) writes the navigation tree, active plugin, locks, exclusion rules and filter state as JSON, so end-to-end checks read exact state instead of the screen — yEditor
- Testability: headless yampt CLI commands for yEditor operations — create a merged patch from a folder or MO2 profile and edit a field in a plugin without the GUI, so merge regressions (e.g. the 963-plugin POTI check) run with no UI driving — CLI
- Testability: automation command channel — `--run steps.json` (or a local socket) that calls the controllers directly (open folder, set active, edit field, lock, create merged patch), implemented as its own controller rather than in the main window; UI driving would then only be needed for menu/widget wiring — yEditor

- let the user customize the colors in settings (bigger task than just adjusting defaults) — yTranslator
- colors blend together / hard to distinguish — adjust the palette so states are easier to tell apart (user reported with screenshot) — yTranslator
- Cross-workspace search window: search a phrase across all open dictionaries, results in a separate window with dictionary name column and highlighted match — yTranslator
- unify validation feedback across apps: yTranslator informs (three-tier, own validator) while yEditor blocks (binary, validator in yampt.core) — contradicts Consistent Across Apps; needs a design decision (shared validation core, unified message wording, deliberate block-vs-inform per app) before implementing
