# Requirements: Lua Content Changes in yEditor

## Summary

OpenMW mods can change records at startup from Lua, through LOAD scripts that
use the `openmw.content` package (for example the Remastered Rebalance Redux
plugins: R3 - Core sets game settings, skills and spell costs; Potions Tiering
rewrites potion magnitudes). These changes are not in any ESP, so yEditor shows
records with the values the plugins give them, not the values the game uses.

The goal is a conflict view across both sources: yEditor already shows which
ESP/ESM plugins change a record (for example a game setting); this feature adds
the changes Lua plugins can make to the same records, and classifies each
clash:

- **Hard conflict**: the Lua plugin always makes the change (no setting turns
  it off), so it overrides the plugin value in every game.
- **Soft conflict**: the change depends on a Lua plugin setting (a toggle or a
  choice), so the user can avoid it in the mod's settings menu.

To find every change a Lua plugin can make, the system runs its LOAD scripts in
a sandbox once per setting value and compares the results.

Today yEditor's Lua tab only lists handler registrations found by text parsing
(`lua_scanner_t`, `handler_parser_t`). It does not execute Lua. This feature
adds an embedded LuaJIT (OpenMW's Lua engine, Lua 5.1 semantics) with sol2,
both already installed through vcpkg (`vcpkg.json`: `luajit`, `sol2`).

### Conventions

EARS-style acceptance criteria (WHEN/IF ... THEN the system SHALL ...), numbered
for traceability. Decisions marked **[Iteration 1]** are the choices for the
first iteration; later iterations may widen them.

---

## Functional Requirements

### FR-1 — Find the LOAD scripts

As a mod user, I want yEditor to find the LOAD scripts the game would run, so
that the shown changes match my load order.

1. WHEN plugins are loaded, THEN the system SHALL collect the `LOAD:` entries of
   every `.omwscripts` content file in the load order, in load order.
2. The system SHALL ignore `.omwscripts` files that are in a data folder but not
   in the load order.
3. The system SHALL resolve each script path against the data folders the same
   way OpenMW's VFS does (later data folders win, case-insensitive paths).
4. IF a listed script file is missing, THEN the system SHALL log a warning naming
   the content file and the script, and continue with the next script.

### FR-2 — Run the scripts in a sandbox

As a mod user, I want the scripts run safely, so that inspecting a load order
can never change files or run arbitrary system code.

1. The system SHALL run each LOAD script's `onContentFilesLoaded` engine
   handler, in load order, in one shared Lua environment per scan (later
   scripts see the changes of earlier ones, as in OpenMW).
2. The system SHALL provide `require` that loads modules from the data folders
   (OpenMW module paths: `scripts.R3CoreLua.data` → `scripts/R3CoreLua/data.lua`).
3. The system SHALL NOT expose `io`, `os`, `debug`, `package.loadlib`, `dofile`
   or `loadfile` to scripts.
4. The system SHALL stop a script that runs longer than 5 seconds in one run
   and report it as failed (an instruction-count hook, so a loop cannot hang the
   scan).
5. IF a script raises an error, THEN the system SHALL log it with the script
   path and the Lua error message, keep the changes made before the error, and
   continue with the next script.
6. The system SHALL provide the OpenMW packages LOAD scripts can use
   (`files/lua_api/`): `openmw.content`, `openmw.storage` (read only),
   `openmw.util`, `openmw.core` (read-only parts a LOAD script can reach), and
   `print` (to the log). **[Iteration 1]** only what the scripts in the test
   corpus call; any other package or function is reported as unsupported
   (FR-3.6), not faked.

### FR-3 — `openmw.content` backed by the loaded plugins

As a mod user, I want scripts to read the same records the game would give
them, so that load-order-dependent scripts compute the right result.

1. WHEN a script reads `content.<type>.records[id]` or iterates
   `content.<type>.records`, THEN the system SHALL return the record as the
   loaded plugins define it (last plugin wins), with changes made by earlier
   scripts applied.
2. WHEN a script writes a record field, sets `records[id] = value` or
   `records[id] = nil`, THEN the system SHALL apply it to the sandbox copy and
   record a change.
3. The system SHALL support every record type `openmw.content` offers
   (`mwlua/contentbindings.cpp`, API revision 166): activators, apparatuses,
   attributes, books, classes, doors, enchantments, factions, game settings,
   globals, ingredients, levelled creatures, levelled items, lights, lockpicks,
   magic effects, miscs, potions, probes, races, repairs, skills, sounds, spells,
   statics and weathers. **[Iteration 1]** game settings, magic effects,
   spells, enchantments, potions, books, apparatus and skills (the types the R3
   plugins change); the other types are reported as unsupported (FR-3.6).
4. Field names and value types SHALL follow the OpenMW Lua API (for example
   `baseCost`, `effects[1].duration`, `magnitudeMin`); the mapping from yampt's
   decoded fields is defined in one table per record type (engineering
   discipline: table-driven behaviour).
5. Setting a game setting SHALL follow OpenMW's type rules: a string becomes a
   string; a whole number becomes an integer unless the existing setting is a
   float; other numbers become floats (`mwlua/contentbindings.cpp`).
6. IF a script uses a record type or field the system does not support, THEN
   the system SHALL log it once per script and field, not fail the script.

### FR-4 — Possible changes and the settings that control them

As a mod user, I want to see every change a Lua plugin can make and which
setting controls it, so that I know which conflicts I can switch off.

1. The system SHALL find the settings each Lua plugin reads through
   `openmw.storage` (`storage.playerSection(name):get(key)`), with their
   possible values, from the plugin's MENU script settings registration: the
   system runs the content file's `MENU:` scripts in the sandbox with a stub
   `I.Settings` that records `registerGroup` calls (group key, setting key,
   renderer, default, `argument.items` for `select`).
2. IF a script reads a setting that no registration declares, THEN the system
   SHALL use nil (the script's own default) and log it.
3. The system SHALL run the LOAD scripts once with every setting at its
   default, then once per other value of each setting (all other settings at
   their defaults): one run per checkbox flipped, one run per non-default
   choice.
4. A change SHALL be **unconditional** when it is made in every run, and
   **conditional** when it is missing or different in at least one run.
5. For a conditional change, the system SHALL record which setting and value
   remove or alter it (for example `SettingsR3CoreLuaCrime.crime = false`).
6. IF a plugin has no settings, THEN all its changes SHALL be unconditional.
7. **[Iteration 1]** number-entry and other non-choice settings (`number`,
   `textLine`, ...) run with their default only; changes that depend on them
   are classified from the default run alone.
8. **[Iteration 1]** settings are varied one at a time; combinations of two or
   more settings are not run.

### FR-5 — Record changes

1. For every change, the system SHALL record: content file, script path, record
   type, record id, field path, value before the change, value after, and
   whether it is unconditional or conditional (FR-4).
2. The system SHALL merge repeated writes to the same field by one script in
   one run into one change (first value before, last value after).
3. The system SHALL NOT record writes that leave the value unchanged.

### FR-6 — Conflicts

As a mod user, I want plugin and Lua changes to the same record shown as
conflicts, with the same meaning as plugin conflicts today.

1. A record field SHALL be in conflict WHEN a Lua plugin changes it and
   either (a) a plugin after the master sets it to a value other than the
   master's, or (b) another Lua plugin also changes it.
2. The conflict SHALL be **hard** WHEN at least one of the Lua changes is
   unconditional, and **soft** WHEN all of them are conditional.
3. The system SHALL show hard and soft conflicts with distinct colors, in line
   with the existing conflict colors and their legend.

### FR-7 — Show the changes

As a mod user, I want to see the Lua changes where I already look at records.

1. The record view SHALL show one extra column per Lua plugin that changes the
   record, after the last plugin column, labelled with the content file
   (for example `R3 - Core.omwscripts`), holding the value the Lua plugin sets
   with default settings.
2. For a conditional change, the column SHALL show the setting that controls it
   (for example as a tooltip or a second line: `Crime > Harsher Crime`).
3. The navigation tree SHALL mark records with hard and soft conflicts with the
   conflict colors, and Advanced Filters SHALL offer hard and soft Lua conflicts
   as criteria.
4. The Lua tab SHALL list, per Lua plugin, the records it can change, grouped by
   record type.
5. WHEN no `.omwscripts` content file changes records, THEN the system SHALL show
   nothing new.

### FR-8 — Effect on the merged patch

1. The merged patch SHALL be built from plugins as today. Lua changes are shown
   only (they apply after every plugin when the game starts, so a patch cannot
   override them).

---

## Non-Functional Requirements

### NFR-1 — Performance
1. A scan of the R3 load order (Morrowind + Tribunal + Bloodmoon + Tamriel Data
   + Tamriel Rebuilt, nine R3 content files, R3 - Core with about 20 settings,
   so about 25 runs) SHALL finish within 30 seconds, on a background thread,
   without blocking the UI.
2. The user SHALL be able to cancel it, as with the current Lua scan.

### NFR-2 — Safety
1. Running a scan SHALL never write a file.

### NFR-3 — Testability
1. The sandbox, the `openmw.content` stand-in and the change recording SHALL be
   testable from `yampt.tests` with synthetic records and inline Lua, with no
   file I/O and no UI (code-style: testable interfaces).

### NFR-4 — Build
1. LuaJIT and sol2 come from vcpkg (`vcpkg.json`). `lua51.dll` ships with the
   applications.

---

## Out of Scope

- GLOBAL, PLAYER, MENU and other non-LOAD scripts (they act on a running game).
- Changes made through ESP plugins (already shown).
- Writing Lua changes into plugins.

## Verification

- R3 against vanilla masters: yEditor lists the R3 - Core game setting values
  (for example `fLevelUpHealthEndMult` 0.1 → 0.05, `iCrimeKilling` 1000 → 5000)
  and the Potions Tiering potion values, matching `[R3 - ...]` log lines from
  an OpenMW run of the same load order.
- R3 - Core's game settings are conditional (each controlled by its setting);
  Potions Tiering's potion changes are unconditional (no settings).
- An ESP that sets `iCrimeKilling` together with R3 - Core: a soft conflict
  (Crime > Harsher Crime). An ESP that sets a potion's magnitude together with
  Potions Tiering: a hard conflict.
- A synthetic test per supported record type: script reads, writes, deletes;
  recorded changes match.
- A script that calls `io.open` or loops forever fails safely and the scan
  continues.
