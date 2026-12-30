# Code Style

## File Organization

Scope: the limits below (max 1000 lines per file, 50 lines per function, 3 nesting levels, 2 arguments, names of at least 5 characters) apply to new and modified code. Existing code over a limit is grandfathered: do not retroactively split or rename it, and do not flag it in audits. When you substantially edit an oversized unit, bring the part you touch into compliance (extract what you change) rather than growing it.

- One file, one responsibility. One class per file (one `.hpp` + one `.cpp`). Max 1000 lines per file.
- MVC pattern with files sorted into folders. Folder responsibilities and what each may contain: `docs/dev/architecture/project-structure.md` → Source Folders.
- Utility code is separate from model classes. Types, enums and lists of names go in their own files. Names and messages go in YAML.
- Split a large file by extracting a new class with its own `.hpp`/`.cpp`. Never split one class across several `.cpp` files; a class over 1000 lines has more than one responsibility.
- Exceptions: a Qt main window may have a `_setup.cpp` companion for widget construction boilerplate (`setup_*`, `connect_*`). A Qt tree model whose decode logic is inseparable from its presentation role may exceed 1000 lines when nothing else consumes the decode.

## Main Window Anti-Gravity Rule

Never add logic to an app's main-window class. It is a signal router: it constructs views and controllers, connects signals to controller methods, and reads controller results to update views. New features, and anything that needs orchestration (dialogs, operations, updating several views), go on a controller. The main window calls one controller method.

## Function Design

- Max 50 lines, 3 nesting levels and 2 arguments per function (more arguments: use a struct). Remove unused arguments; never leave them unnamed or commented out.
- Flatten logic with early `return`, `continue` and `break` instead of nested `if` blocks. Put a blank line after each `continue`, `return` or `break` unless it is the last statement in its block.
- Every algorithm is callable from a unit test without heavy dependencies (no file I/O, no UI, no loaded plugins). Put pure logic in free or namespace functions that take data and return results; class methods that need infrastructure are thin wrappers. Test rules: `testing.md`.

## Naming

- All identifiers are snake_case: variables, functions, methods, namespaces, files. Qt-mandated names keep Qt's camelCase (virtual overrides such as `keyPressEvent`, signals in `connect()` such as `&QAction::triggered`, Qt API calls). Everything you create is snake_case, including your own signals, slots and local Qt objects.
- No name shorter than 5 characters and no abbreviations. A name says what the thing is; generalize it if it is reused. Long names are fine. Rename an existing short name only when you are already editing its surroundings.
- No generic words: `data`, `manager`, `provider`, `service`, `handler`, `helper`, `info`, `context`, `item`, `entry`, `state`. Name the class for what it is or does (`edit_history_t`, `glossary_t`, `find_replace_t`, `translator_t`, `row_filter_t`, `byte_limit_validator_t`). Acceptable suffixes: `_utils`, `_view`, `_model`, `_controller` (MVC mediators such as `editor_controller_t`).
- One word per meaning (`view_model` vs `translation_model`). Design patterns are named as patterns (`_factory`, `_observer`). Name `first`/`second` explicitly via structured binding or `const auto &`.
- Prefixes: `m_` for class members (not POD struct fields), `ptr_` for pointers, `it_` for iterators.
- Classes, structs, type aliases, interfaces and template arguments use the `_t` suffix, abstract or not (`dict_reader_t`, `record_map_t`, `container_t`). Enum values are lowercase snake_case (`enum class rec_type_t { cell, dial, unknown };`).
- Qt widget classes in `view/` use `_view_t`, never position-specific suffixes (`_panel`, `_tab`, `_bar`, `_widget`). Exception: `line_number_gutter_t`.
- File names are snake_case (`dict_reader.hpp`) and unique within a project (the same name in different projects is fine). A file is named for its own responsibility; matching sibling names are not required.
- Parameter names in `.hpp` and `.cpp` are identical and never omitted; use the more descriptive name in both.
- Dictionary entry fields are `key_text`, `old_text`, `new_text`, `status` in structs and locals (`const auto & key_text = esm.get_key().text;`, never `id`), and `"key"`, `"old"`, `"new"`, `"status"` in JSON.
- Never compare against raw status string literals. Use the shared named status constants; convert status only at JSON boundaries.

## Types and Safety

- Do not mix types (enum with int, string disguised as another type). Use smart pointers, not raw pointers. Use `constexpr` and `string_view` where appropriate.
- No magic numbers, no magic offsets, no pointer arithmetic without stating it explicitly.
- Local variables are `const auto &` unless a copy or mutation is intended (`const auto & key_text = ...;`, but `auto copy = original; copy += "x";`).
- Two or more bool members or parameters that are set together or are mutually exclusive are a state machine written implicitly. Model them as one `enum class` (values lowercase snake_case, `_t` suffix) and one transition function that is a free function and has a logic test. When asked to find these, list only states the code can reach (through retries, repeated clicks, a cancelled worker, or results arriving out of order) and name the call path for each. New code does not add a second bool to a class that already has one for the same workflow. Existing code is grandfathered like the other limits in this file.

## Code Quality

- SOLID, KISS, DRY. Clean code. Do not cut corners. Every line is understandable without reading the whole function. C++20.
- No comments unless the code cannot be explained by names alone; then one short line. No decorative banners.
- When hiding a UI feature (settings page, combo box, panel), remove it from the layout entirely (no `addWidget`/`addTab`); do not call `setVisible(false)`. Keep the object alive only if its API is still used internally.
- Lists the user sees, such as languages and translation providers, are stored in alphabetical order of their English display name wherever they are written: data files (`languages.json`, the `languages` lists in `providers/*.json`), code tables, docs tables and manuals. Never sort them at runtime. Keep the order when adding an entry.
- Save everything by its code or key, never by its position. This applies to settings, session files, dictionaries, caches and any other saved state: languages, codepages, providers, models, tabs, columns, filters. A list index is only a runtime detail; derive it from the saved code when it is needed.
- English is an ordinary language. Translating into English (for example a Russian or Polish mod into English) is a supported use case, and English can be both the source and the target. Never skip, hide or special-case English in language lists, translation model selection or provider language lists.
- Never leave commented-out code, and never reference a task number, TODO entry, spec or requirement ID in a source comment.
- Format every file you modify with the repository's `.clang-format`. Do not reformat lines you did not change.
- New and changed code adds no compiler warnings.

## Concurrency

- Background work never touches a `QWidget` or a Qt model. It returns values and delivers them to the UI thread with a queued signal or `QMetaObject::invokeMethod`.
- Every worker has one owner that requests stop and joins it before the owner is destroyed. Never detach a thread.
- Cancellation is cooperative: the worker checks a stop flag between units of work and reports completed, failed or cancelled. A polling loop waits on a stop signal with a timeout, never on a bare sleep.
- Shared state has one class-owned mutex. Never wait on a worker, and never emit a signal into the UI, while holding a lock.
- Never run network or file work of unbounded duration on the UI thread.

## Localization

All user-visible strings in yampt.translator and yampt.editor are wrapped for Qt translation: `tr("text")` in QWidget subclasses, `QCoreApplication::translate("yTranslator", "text")` or `"yEditor"` elsewhere. This covers menus, tooltips, labels, messages, dialog titles, button text, combo box items, form row labels, context menu actions, `QInputDialog` titles and prompts, list widget categories, and toolbar and statusbar text. Never leave a raw literal in UI code. Not translated: log messages (developer-facing, English), shortcut key sequences, settings keys, internal identifiers, and internal toolbar object names.

## Classes vs Namespaces

- A class (`_t`) has mutable state (including static mutable state) or manages a resource, and gets instantiated.
- A namespace (snake_case) groups functions with no shared mutable state; constants are fine. A struct (`_t`) is a data carrier with no behavior beyond trivial accessors.
- Never use a class with only static methods: use a namespace. This applies to new code; existing static-only classes are grandfathered until you substantially edit them for another reason.

## Function Placement

- File-local `static` functions (and the internal types they use) live in the `.cpp`.
- Shared logic is a namespace function declared in the `.hpp` and defined in the `.cpp`.
- Behavior on a class's own state is a class method.
- Keep headers minimal: declare only what callers or tests need.

## Libraries

Add a new third-party library only with the user's approval and a stated reason. Use the standard library first, then libraries already in the solution. Take a new library from vcpkg with its version pinned.

## Fixing Compilation/Linker Errors

Do not change the project architecture to fix a compile or linker error: no restructuring include hierarchies, moving code between projects, converting inline functions to out-of-line, or changing how projects link. Preserve the structure. If a project compiles `.cpp` files from another project's folder, add the missing `.cpp` to that project. If a header needs a type, use a forward declaration (`class QAction;`) instead of a full include.

A build error that looks like stale intermediate output (a precompiled header or object files built by another toolchain version) is reported with the toolchain in use before any source change.

## Path Handling and Shared Utilities

- Never build or compare paths by hand. Join with the shared path-join helper (`std::string`) or the Qt file-path API (`QString`), never `+ "/" +`, `+ "\\" +` or a trailing slash baked into a directory string. Directory accessors return a path with no trailing slash.
- Canonicalize with the shared canonicalize helper. Compare locations with the shared path-equality helper (case-insensitive on Windows), never raw `==`. A case-insensitive map key is the lowercased canonical form.
- Common string and path operations (lowercase, normalize backslashes, filename, trim, join, canonicalize, compare) live in one shared string-utility module. Never reimplement them as local static functions or lambdas. If one is missing, add it there with a unit test.
- Never hard-code a machine path, drive letter, user folder, Visual Studio install path or endpoint in code. Read it from settings, a provider JSON or a command-line argument. Tests build paths with `test_temp::dir()`. Per-machine values stay out of committed config.

## Logging

- Prefixes: `[error]` unrecoverable, `[warning]` non-fatal, `[info]` progress and status, `[debug]` diagnostics (gated, see `engineering-discipline.md`). Counter summary lines have no prefix.
- Lowercase tag and lowercase message body. No ad-hoc prefixes (`-->`, `->`, `Error:`, `Warning:`, `INFO:`).
- No decorative separator lines or column headers. Each line is self-describing with labeled counters: `CELL: created=5, missing=2, identical=10, total=17`.
- GUI log tab section headers are lowercase with no extra formatting: `"make dict"`, `"make base"`, `"convert"`, `"merge"`, `"download models"`.
