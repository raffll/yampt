# yampt architecture (C4)

C4 diagrams of yEditor and yTranslator, from the system down to the main components. The diagrams use Mermaid's C4
syntax, which GitHub renders. Names in the component diagrams are the C++ classes in the repository.

Sources: `docs/dev/architecture/project-structure.md`, the project files and the headers under each `source/` folder.
Relations are drawn from the code as it is on `work-editor`; small helpers are left out.

## 1. System context

Who uses yampt and which outside systems it reads or writes.

```mermaid
C4Context
    title System context: yampt

    Person(modder, "Modder", "Merges and edits Morrowind plugins")
    Person(translator, "Translator", "Translates Morrowind plugins and mods")

    System_Boundary(yampt, "yampt") {
        System(yeditor, "yEditor", "Conflict viewer and merged patch editor")
        System(ytranslator, "yTranslator", "Translation workbench and dictionary editor")
        System(cli, "yampt CLI", "Batch dictionary and conversion tool")
    }

    System_Ext(game, "Morrowind data", "ESM / ESP / omwaddon plugins in a folder")
    System_Ext(mo2, "Mod Organizer 2", "Profile: loadorder.txt, modlist.txt, mods, overwrite")
    System_Ext(openmw, "OpenMW", "openmw.cfg: data= folders, content= list")
    System_Ext(web, "Web translation providers", "DeepL, Google, ChatGPT, Claude")
    System_Ext(models, "CTranslate2 models", "Local machine translation models")
    System_Ext(hunspell, "Hunspell dictionaries", "Spell check .aff / .dic")
    System_Ext(sevenzip, "7-Zip", "7za.exe, imports archives")

    Rel(modder, yeditor, "Loads plugins, merges, edits")
    Rel(translator, ytranslator, "Edits dictionaries, converts plugins")
    Rel(translator, cli, "Runs batch jobs")

    Rel(yeditor, game, "Reads plugins, writes merged patch and cleaned plugins")
    Rel(yeditor, mo2, "Reads profile, writes to overwrite")
    Rel(yeditor, openmw, "Reads openmw.cfg, writes to a data folder")
    Rel(ytranslator, game, "Reads plugins, writes translated plugins")
    Rel(ytranslator, web, "Requests translations", "HTTPS")
    Rel(ytranslator, models, "Runs local translation")
    Rel(ytranslator, hunspell, "Spell checks")
    Rel(ytranslator, sevenzip, "Unpacks archives")
    Rel(cli, game, "Reads and writes plugins")
```

## 2. Containers

The executables, the libraries they link, and the files they keep.

```mermaid
C4Container
    title Containers: yampt solution

    Person(user, "User")

    Container_Boundary(apps, "Applications") {
        Container(yeditor, "yEditor.exe", "C++, Qt 6", "Navigation tree, record view, merged patch, cleaning, Lua conflicts")
        Container(ytranslator, "yTranslator.exe", "C++, Qt 6", "Sidebar, entry table, editor, annotations, auto translate")
        Container(cli, "yampt.exe", "C++", "Make, merge, convert, create from the command line")
    }

    Container_Boundary(libs, "Libraries") {
        Container(qtlib, "yampt.qt.lib", "C++, Qt 6", "settings_store, theme_system, resource_paths, path_resolver")
        Container(core, "yampt.core.lib", "C++, no Qt", "Plugin reading and writing, conflicts, merge, dictionaries, conversion, translation engine")
    }

    ContainerDb(plugins, "Plugins", "ESM / ESP", "Game data, mods, Merged Patch.esp, cleaned and new plugins")
    ContainerDb(dicts, "Dictionaries", "JSON / XML / YAML", "Translation dictionaries in the workspace folders")
    ContainerDb(ini, "Settings", "yEditor.ini, yTranslator.ini", "Paths, exclusion rules, fixes, view and session state")
    ContainerDb(locks, "Locks", "Merged Patch.esp.locks", "Locked merged patch content")
    ContainerDb(providers, "Provider configs", "providers/*.json", "Web translation provider definitions")

    Rel(user, yeditor, "Uses")
    Rel(user, ytranslator, "Uses")
    Rel(user, cli, "Runs")

    Rel(yeditor, qtlib, "Links")
    Rel(yeditor, core, "Links")
    Rel(ytranslator, qtlib, "Links")
    Rel(ytranslator, core, "Links")
    Rel(cli, core, "Links")
    Rel(qtlib, core, "Uses headers")

    Rel(yeditor, plugins, "Reads, writes merged patch")
    Rel(yeditor, locks, "Reads, writes")
    Rel(yeditor, ini, "Reads, writes yEditor.ini")
    Rel(ytranslator, dicts, "Reads, writes")
    Rel(ytranslator, plugins, "Reads, writes converted plugins")
    Rel(ytranslator, ini, "Reads, writes yTranslator.ini")
    Rel(ytranslator, providers, "Reads")
    Rel(cli, dicts, "Reads, writes")
    Rel(cli, plugins, "Reads, writes")
```

## 3. Components: yEditor

The main classes inside yEditor.exe and the yampt.core parts they call.

```mermaid
C4Component
    title Components: yEditor.exe

    Person(user, "User")

    Container_Boundary(ui, "Views") {
        Component(window, "editor_window_t", "QMainWindow", "Menus, toolbar, settings dialog")
        Component(workspace, "plugin_workspace_view_t", "QWidget", "Wires views and controllers, load actions, filters")
        Component(nav, "nav_tree_view_t / nav_tree_model_t", "Qt model-view", "Plugins, record types, records, conflict colors")
        Component(record, "record_view_t / view_tree_model_t", "Qt model-view", "Sub-records and fields per plugin column")
        Component(preview, "preview_view_t", "QWidget", "Field preview and editing")
        Component(lua, "lua_tree_view_t / lua_scan_worker_t", "Qt, thread", "OpenMW Lua handler conflicts")
    }

    Container_Boundary(ctrl, "Controllers") {
        Component(merge, "merge_controller_t", "C++", "Create merged patch, copy and remove actions, locks")
        Component(saver, "plugin_saver_t", "C++", "Writes the active plugin, tracks copy sources")
        Component(activeplugin, "active_plugin_controller_t", "C++", "Sets the active plugin, loads and stores its locks")
        Component(fieldedit, "field_edit_controller_t", "C++", "Edits fields in the active plugin")
        Component(menu, "view_context_menu_t", "C++", "Copy, lock, remove, exclude actions")
        Component(routing, "save_routing", "C++", "Save target and master list choice")
        Component(dump, "state_dump", "C++", "--dump-state: runs the workspace hidden, writes JSON")
    }

    Container_Boundary(sess, "Session and patcher") {
        Component(session, "plugin_session_t", "QObject", "Load from folder, MO2 profile, openmw.cfg; session state")
        Component(builder, "patch_builder_t", "C++", "Writes the active plugin to disk")
        Component(cleaner, "plugin_cleaner_t", "C++", "Clean All: evil GMSTs, junk cells, identical records")
    }

    Container_Boundary(corelib, "yampt.core") {
        Component(scan, "plugin_scan_t", "C++", "Loaded plugins, conflict entries, active plugin store")
        Component(automerge, "auto_merge_t", "C++", "Merged patch records, fixes, exclusions")
        Component(submerge, "sub_record_merge_t", "C++", "Three-way merge per sub-record, lists, parts, references")
        Component(slots, "conflict_slots", "C++", "Lines up sub-records across versions")
        Component(excl, "merge_exclusions_t", "C++", "File, record id, type and sub-record rules")
    }

    ComponentDb(settings, "settings_store_t", "yampt.qt, QSettings", "yEditor.ini")

    Rel(user, window, "Uses")
    Rel(window, workspace, "Hosts")
    Rel(workspace, nav, "Owns")
    Rel(workspace, record, "Owns")
    Rel(workspace, preview, "Owns")
    Rel(workspace, lua, "Owns")
    Rel(workspace, session, "Loads plugins")
    Rel(workspace, merge, "Create Merged Patch")
    Rel(record, menu, "Context menu")
    Rel(preview, fieldedit, "Edits")
    Rel(dump, workspace, "Drives hidden")
    Rel(merge, automerge, "Runs")
    Rel(merge, routing, "Picks target and masters")
    Rel(merge, builder, "Saves")
    Rel(merge, settings, "Rules, fixes, paths")
    Rel(workspace, cleaner, "Clean All")
    Rel(session, scan, "Loads into")
    Rel(nav, scan, "Reads entries")
    Rel(record, scan, "Reads versions")
    Rel(record, slots, "Aligns rows")
    Rel(automerge, submerge, "Merges records")
    Rel(automerge, excl, "Checks rules")
    Rel(automerge, scan, "Reads versions, writes active store")
    Rel(workspace, settings, "View options")
```

## 4. Components: yTranslator

The main classes inside yTranslator.exe and the yampt.core parts they call.

```mermaid
C4Component
    title Components: yTranslator.exe

    Person(user, "User")

    Container_Boundary(ui, "Views") {
        Component(window, "main_window_t", "QMainWindow", "Owns every panel and controller, menus, shortcuts")
        Component(sidebar, "sidebar_view_t", "QWidget", "Workspace files, open and unsaved state")
        Component(table, "record_table_view_t / record_table_model_t", "Qt model-view", "Entries: type, key, original, translation, status")
        Component(filters, "filter_tree_view_t / status_filter_view_t", "QWidget", "Type and status filters with counts")
        Component(editor, "editor_view_t", "QWidget", "Original, adapted and translation text with highlights")
        Component(panels, "annotations / validation / history views", "QWidget", "Glossary matches, validation messages, edit history")
        Component(suggest, "translation_suggestion_view_t", "QWidget", "Auto Translate tab")
        Component(book, "book_preview_view_t", "QWidget", "Book and scroll preview")
    }

    Container_Boundary(ctrl, "Controllers and session") {
        Component(display, "record_display_controller_t", "C++", "Loads an entry into the editor and panels")
        Component(edit, "editor_controller_t / commit_orchestrator", "C++", "Current row, commit, status, propagation")
        Component(shortcuts, "shortcuts_controller_t", "C++", "Copy original, set status, reset")
        Component(request, "translation_request_controller_t", "C++", "Sends text to the translators")
        Component(dictops, "dict_operations_controller_t", "C++", "Merge, topic tags, dictionary actions")
        Component(pluginops, "plugin_operations_controller_t", "C++", "Make dictionary, convert, import")
        Component(sidectl, "sidebar_controller_t / workspace_watcher_t", "C++, Qt", "Workspace scan, open, save, file changes")
        Component(session, "session_t", "C++", "Open documents: dictionaries, YAML, plugins, EET")
    }

    Container_Boundary(services, "Editing services") {
        Component(glossary, "glossary_t", "C++", "Topics and glossary terms for hyperlinks and annotations")
        Component(highlight, "highlight_coordinator_t", "C++", "Topic, glossary, inflection, spell and grammar highlights")
        Component(history, "edit_history_t", "C++", "Per-entry history")
        Component(validator, "byte_limit_validator_t", "C++", "Length limits per record type")
        Component(spell, "spell_checker_t", "Hunspell", "Spell check")
        Component(engines, "ctranslate2_translator_t / web_translator_t", "C++", "Local and web translation")
    }

    Container_Boundary(corelib, "yampt.core") {
        Component(creator, "dict_creator_t", "C++", "Makes dictionaries from plugins")
        Component(merger, "dict_merger_t", "C++", "Merges dictionaries")
        Component(converter, "esm_converter_t", "C++", "Applies a dictionary to a plugin")
        Component(engine, "translation_engine_t", "C++, CTranslate2", "Local model inference")
    }

    ComponentDb(settings, "settings_store_t", "yampt.qt, QSettings", "yTranslator.ini")

    Rel(user, window, "Uses")
    Rel(window, sidebar, "Owns")
    Rel(window, table, "Owns")
    Rel(window, filters, "Owns")
    Rel(window, editor, "Owns")
    Rel(window, panels, "Owns")
    Rel(window, suggest, "Owns")
    Rel(window, book, "Owns")
    Rel(table, display, "Row selected")
    Rel(display, editor, "Fills")
    Rel(display, panels, "Fills")
    Rel(display, glossary, "Annotations")
    Rel(editor, highlight, "Highlights")
    Rel(highlight, spell, "Spelling")
    Rel(window, edit, "Commit")
    Rel(edit, glossary, "Updates terms")
    Rel(edit, history, "Records")
    Rel(edit, validator, "Checks")
    Rel(window, shortcuts, "F9, F10, copy original")
    Rel(shortcuts, glossary, "Updates terms")
    Rel(suggest, request, "Requests")
    Rel(request, engines, "Translates")
    Rel(engines, engine, "Local model")
    Rel(sidebar, sidectl, "Clicks, saves")
    Rel(sidectl, session, "Opens documents")
    Rel(window, pluginops, "Plugin actions")
    Rel(window, dictops, "Dictionary actions")
    Rel(pluginops, creator, "Make dictionary")
    Rel(pluginops, converter, "Convert")
    Rel(dictops, merger, "Merge")
    Rel(window, settings, "Reads, writes")
```

## 5. yEditor around its center

`plugin_workspace_view_t` owns the views and controllers and connects them, so it sits in the middle. Each branch is
something it owns or drives; the outer leaves are what those parts use.

```mermaid
mindmap
  root((plugin_workspace_view_t))
    Views
      nav_tree_view_t
        nav_tree_model_t
      record_view_t
        view_tree_model_t
        conflict_slots
      preview_view_t
        field_edit_controller_t
      lua_tree_view_t
        lua_scan_worker_t
    Controllers
      merge_controller_t
        auto_merge_t
          sub_record_merge_t
          merge_exclusions_t
        save_routing
        patch_builder_t
      plugin_saver_t
      active_plugin_controller_t
      view_context_menu_t
      plugin_cleaner_t
    Session
      plugin_session_t
        plugin_scan_t
        profile_file_reader
    Settings
      settings_store_t
        yEditor.ini
    Callers
      editor_window_t
      state_dump
```

## 6. yTranslator around its center

`main_window_t` owns every panel, controller and service, so it sits in the middle.

```mermaid
mindmap
  root((main_window_t))
    Panels
      sidebar_view_t
      record_table_view_t
        record_table_model_t
      filter_tree_view_t
      status_filter_view_t
      editor_view_t
        highlight_coordinator_t
          spell_checker_t
      annotations_view_t
      validation_view_t
      history_view_t
      translation_suggestion_view_t
      book_preview_view_t
    Controllers
      record_display_controller_t
      editor_controller_t
        commit_orchestrator
      shortcuts_controller_t
      translation_request_controller_t
        ctranslate2_translator_t
          translation_engine_t
        web_translator_t
      dict_operations_controller_t
        dict_merger_t
      plugin_operations_controller_t
        dict_creator_t
        esm_converter_t
      sidebar_controller_t
        workspace_watcher_t
    Services
      glossary_t
      edit_history_t
      byte_limit_validator_t
      inflection_store_t
    Session
      session_t
        dict_document_t
    Settings
      settings_store_t
        yTranslator.ini
```

## 7. Main flows

The few paths that matter most, without the ownership lines.

```mermaid
flowchart LR
  subgraph yEditor
    direction LR
    load["Open Folder / MO2 / OpenMW"] --> session["plugin_session_t"] --> scan["plugin_scan_t"]
    scan --> nav["nav_tree_model_t"]
    nav -- "record selected" --> view["view_tree_model_t"]
    create["Create Merged Patch"] --> merge["merge_controller_t"] --> auto["auto_merge_t"] --> sub["sub_record_merge_t"]
    auto --> scan
    merge --> save["patch_builder_t"] --> esp[("Merged Patch.esp")]
  end
  subgraph yTranslator
    direction LR
    click["sidebar click"] --> sctl["sidebar_controller_t"] --> tsession["session_t"] --> table["record_table_model_t"]
    table -- "row selected" --> display["record_display_controller_t"] --> panels["editor, annotations, history"]
    commit["commit / F9 / F10"] --> orch["commit_orchestrator"] --> gloss["glossary_t"]
    orch --> doc[("dictionary")]
    ask["Auto Translate"] --> req["translation_request_controller_t"] --> engines["CTranslate2 / web"]
  end
```