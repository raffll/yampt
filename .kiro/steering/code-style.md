# Code Style

## File Organization

Scope: these limits apply to new and modified code. Existing code over a limit is grandfathered. Do not split or rename it retroactively. Do not flag it in audits. When you substantially edit an oversized unit, bring the part you touch into compliance by extracting what you change. Do not grow the unit.

- One file has one responsibility. One class per file (one `.hpp` + one `.cpp`). Max 1000 lines per file (`check_file_length.py`).
- Use the MVC pattern with files sorted into folders. For folder responsibilities and what each may contain, see `docs/dev/architecture/project-structure.md` → Source Folders.
- Keep utility code separate from model classes. Put types, enums and lists of names in their own files. Put names and messages in YAML.
- To split a large file, extract a new class with its own `.hpp`/`.cpp`. Never split one class across several `.cpp` files. A class over 1000 lines has more than one responsibility.
- Exception 1: a Qt main window may have a `_setup.cpp` companion for widget construction boilerplate (`setup_*`, `connect_*`).
- Exception 2: a Qt tree model may exceed 1000 lines when its decode logic cannot be separated from its presentation role and nothing else consumes the decode.

## Main Window Anti-Gravity Rule

Never add logic to an app's main-window class. The main window is a signal router. It constructs views and controllers. It connects signals to controller methods. It reads controller results to update views. Put new features on a controller. Put anything that needs orchestration (dialogs, operations, updating several views) on a controller too. The main window calls one controller method.

## Function Design

- Max 50 lines per function (`check_function_length.py`), 3 nesting levels (`check_nesting_depth.py`) and 2 arguments (`check_argument_count.py`). For more arguments, use a struct. Remove unused arguments. Never leave them unnamed or commented out.
- Flatten logic with early `return`, `continue` and `break` instead of nested `if` blocks. Put a blank line after each `continue`, `return` or `break`, unless it is the last statement in its block.
- A unit test must be able to call every algorithm without heavy dependencies (no file I/O, no UI, no loaded plugins). Put pure logic in free or namespace functions that take data and return results. Class methods that need infrastructure are thin wrappers. Test rules: `testing.md`.

## Naming

- All identifiers are snake_case: variables, functions, methods, namespaces, files. Qt-mandated names keep Qt's camelCase: virtual overrides such as `keyPressEvent`, signals in `connect()` such as `&QAction::triggered`, and Qt API calls. Everything you create is snake_case. This includes your own signals, slots and local Qt objects.
- No name is shorter than 5 characters (`check_name_length.py`). No abbreviations. A name says what the thing is. Generalize the name if the thing is reused. Long names are fine. Rename an existing short name only when you are already editing its surroundings.
- No generic words: `data`, `manager`, `provider`, `service`, `handler`, `helper`, `info`, `context`, `item`, `entry`, `state`. Name the class for what it is or does (`edit_history_t`, `glossary_t`, `find_replace_t`, `translator_t`, `row_filter_t`, `byte_limit_validator_t`). Acceptable suffixes: `_utils`, `_view`, `_model`, `_controller` (MVC mediators such as `editor_controller_t`).
- Use one word per meaning (`view_model` vs `translation_model`). Name design patterns as patterns (`_factory`, `_observer`). Name `first` and `second` explicitly, with a structured binding or `const auto &`.
- Prefixes: `m_` for class members (not POD struct fields), `ptr_` for pointers, `it_` for iterators.
- Classes, structs, type aliases, interfaces and template arguments use the `_t` suffix, abstract or not (`dict_reader_t`, `record_map_t`, `container_t`). Enum values are lowercase snake_case (`enum class rec_type_t { cell, dial, unknown };`).
- Qt widget classes in `view/` use `_view_t`. Never use position-specific suffixes (`_panel`, `_tab`, `_bar`, `_widget`). Exception: `line_number_gutter_t`.
- File names are snake_case (`dict_reader.hpp`) and unique within a project. The same name in different projects is fine. Name a file for its own responsibility. Matching sibling names are not required.
- Parameter names in `.hpp` and `.cpp` are identical and never omitted. Use the more descriptive name in both.
- Dictionary entry fields are `key_text`, `old_text`, `new_text`, `status` in structs and locals (`const auto & key_text = esm.get_key().text;`, never `id`). In JSON they are `"key"`, `"old"`, `"new"`, `"status"`.
- Never compare against raw status string literals. Use the shared named status constants. Convert status only at JSON boundaries.

## Types and Safety

- Do not mix types (enum with int, string disguised as another type). Use smart pointers, not raw pointers. Use `constexpr` and `string_view` where appropriate.
- No magic numbers. No magic offsets. No pointer arithmetic without stating it explicitly.
- Local variables are `const auto &` unless you intend a copy or mutation (`const auto & key_text = ...;`, but `auto copy = original; copy += "x";`).
- Two or more bool members or parameters that are set together, or are mutually exclusive, are an implicit state machine. Model them as one `enum class` (values lowercase snake_case, `_t` suffix) and one transition function. The transition function is a free function and has a logic test. When asked to find these, list only states the code can reach (through retries, repeated clicks, a cancelled worker, or results arriving out of order). Name the call path for each. New code does not add a second bool to a class that already has one for the same workflow. Existing code is grandfathered like the other limits in this file.

## Code Quality

- Follow SOLID, KISS and DRY. Write clean code. Do not cut corners. Make every line understandable without reading the whole function. Use C++20.
- No comments unless names alone cannot explain the code. Then write one short line. No decorative banners.
- To hide a UI feature (settings page, combo box, panel), remove it from the layout entirely (no `addWidget`/`addTab`). Do not call `setVisible(false)`. Keep the object alive only if its API is still used internally.
- Lists the user sees, such as languages and translation providers, are stored in alphabetical order of their English display name. This holds wherever they are written: data files (`languages.json`, the `languages` lists in `providers/*.json`), code tables, docs tables and manuals. Never sort them at runtime. Keep the order when you add an entry.
- Save everything by its code or key, never by its position. This applies to settings, session files, dictionaries, caches and any other saved state: languages, codepages, providers, models, tabs, columns, filters. A list index is only a runtime detail. Derive it from the saved code when you need it.
- English is an ordinary language. Translating into English (for example a Russian or Polish mod into English) is a supported use case. English can be both the source and the target. Never skip, hide or special-case English in language lists, translation model selection or provider language lists.
- Never leave commented-out code. Never reference a task number, TODO entry, spec or requirement ID in a source comment.
- Format every file you modify with the repository's `.clang-format`. Do not reformat lines you did not change.
- New and changed code adds no compiler warnings.

## Concurrency

- Background work never touches a `QWidget` or a Qt model. It returns values. It delivers them to the UI thread with a queued signal or `QMetaObject::invokeMethod`.
- Every worker has one owner. The owner requests stop and joins the worker before the owner is destroyed. Never detach a thread.
- Cancellation is cooperative. The worker checks a stop flag between units of work. It reports completed, failed or cancelled. A polling loop waits on a stop signal with a timeout, never on a bare sleep.
- Shared state has one class-owned mutex. Never wait on a worker while holding a lock. Never emit a signal into the UI while holding a lock.
- Never run network or file work of unbounded duration on the UI thread.

## Localization

Wrap all user-visible strings in yampt.translator and yampt.editor for Qt translation. Use `tr("text")` in QWidget subclasses. Elsewhere use `QCoreApplication::translate("yTranslator", "text")` or `"yEditor"`. This covers menus, tooltips, labels, messages, dialog titles, button text, combo box items, form row labels, context menu actions, `QInputDialog` titles and prompts, list widget categories, and toolbar and statusbar text. Never leave a raw literal in UI code. Do not translate these: log messages (developer-facing, English), shortcut key sequences, settings keys, internal identifiers, and internal toolbar object names.

## Classes vs Namespaces

- A class (`_t`) has mutable state (including static mutable state) or manages a resource. You instantiate it.
- A namespace (snake_case) groups functions that share no mutable state. Constants are fine. A struct (`_t`) carries data and has no behavior beyond trivial accessors.
- Never use a class with only static methods. Use a namespace. This applies to new code. Existing static-only classes are grandfathered until you substantially edit them for another reason.

## Function Placement

- File-local `static` functions (and the internal types they use) live in the `.cpp`.
- A shared-logic function is a namespace function. Declare it in the `.hpp` and define it in the `.cpp`.
- Behavior on a class's own state is a class method.
- Keep headers minimal. Declare only what callers or tests need.

## Libraries

Add a new third-party library only with the user's approval and a stated reason. Use the standard library first. Then use libraries already in the solution. Take a new library from vcpkg with its version pinned.

## Fixing Compilation/Linker Errors

Do not change the project architecture to fix a compile or linker error. Do not restructure include hierarchies, move code between projects, convert inline functions to out-of-line, or change how projects link. Preserve the structure. If a project compiles `.cpp` files from another project's folder, add the missing `.cpp` to that project. If a header needs a type, use a forward declaration (`class QAction;`) instead of a full include.
Report a build error that looks like stale intermediate output (a precompiled header or object files built by another toolchain version) with the toolchain in use before you change any source.

## Path Handling and Shared Utilities

- Never build or compare paths by hand. Join paths with the shared path-join helper (`std::string`) or the Qt file-path API (`QString`). Never use `+ "/" +`, `+ "\\" +` or a trailing slash baked into a directory string. Directory accessors return a path with no trailing slash.
- Canonicalize with the shared canonicalize helper. Compare locations with the shared path-equality helper (case-insensitive on Windows). Never use raw `==`. A case-insensitive map key is the lowercased canonical form.
- Common string and path operations (lowercase, normalize backslashes, filename, trim, join, canonicalize, compare) live in one shared string-utility module. Never reimplement them as local static functions or lambdas. If one is missing, add it there with a unit test.
- Never hard-code a machine path, drive letter, user folder, Visual Studio install path or endpoint in code. Never write an absolute path (a drive-letter path or a Git Bash style `/<drive>/...` path) anywhere in the repo: not in code, tests, scripts, steering, docs, specs, skills or hooks. Refer to a place as "the repo root", as a path relative to the repo root, or by what it is ("the Morrowind Data Files folder", "the vcpkg root"). Code reads it from settings, a provider JSON, an environment variable or a command-line argument. A script or hook that needs the repo root gets it from `git rev-parse --show-toplevel`. Absolute paths that were already in code, tests and scripts stay, and no new ones are added. Historical records in `.kiro/audits` are not rewritten. Tests build paths with `test_temp::dir()`. Keep per-machine values out of committed config.

## Logging

- Prefixes: `[error]` unrecoverable, `[warning]` non-fatal, `[info]` progress and status, `[debug]` diagnostics (gated, see `engineering-discipline.md`). Counter summary lines have no prefix.
- Use a lowercase tag and a lowercase message body. No ad-hoc prefixes (`-->`, `->`, `Error:`, `Warning:`, `INFO:`).
- No decorative separator lines or column headers. Each line describes itself with labeled counters: `CELL: created=5, missing=2, identical=10, total=17`.
- GUI log tab section headers are lowercase with no extra formatting: `"make dict"`, `"make base"`, `"convert"`, `"merge"`, `"download models"`.
