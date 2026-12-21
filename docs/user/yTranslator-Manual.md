# yTranslator — User Manual

Translation workbench for Morrowind ESM/ESP plugins.

## Getting Started

Open File → Add Folder and point it to a directory containing your plugins and dictionaries. The sidebar populates with all discovered files. Click a dictionary to open it for editing. Right-click a plugin to run operations like Make Dictionary or Convert Plugin.

## Main Layout

- **Left top** — Files tab (sidebar with loaded files), Filters tab (record type list), Statuses tab (status filter with counters), and Find/Replace tab (batch find and replace in translations).
- **Left bottom** — Annotations tab (glossary matches for the current entry), Auto Translate tab (translation providers), and History tab (edit history).
- **Right top** — Records table showing all entries in the active dictionary. Preview tab renders book HTML for TEXT records and full script source for SCTX/BNAM records. Log tab shows operation output.
- **Right bottom** — Editor with three panels: Original (read-only source text), Details (adaptation info when available), and Translation (editable).
- **Toolbar** — Search field with toggle buttons: Aa for case-sensitive, .* for regex, and column selectors (Key, Original, Translation) to control which fields are searched.

## Sidebar

Files are color-coded by type: green for plugins, gold for base dictionaries, blue for user dictionaries, purple for YAML localization files. An asterisk prefix indicates unsaved changes.

Right-click a file or folder to access its context menu. Plugins offer Make Dictionary, Make Base Dictionary, Convert Plugin, Convert Plugin with Hyperlinks, Create Patch Plugin, and Delete. Dictionaries offer Save, Apply Topic Tags, Remove Topic Tags, Generate Localization Files, and Delete. YAML foreign files offer Make Translation (creates a translation file for your language) and Delete. YAML native files offer Save and Delete. Localization files (.cel, .mrk, .top) offer Delete. Folders offer Remove Folder (unload from sidebar) and Delete Folder (remove from disk).

## Operations

### Import Archive

File → Import Archive opens a file dialog for zip or rar archives. The contents are extracted into the workspace folder. On Windows, 7za.exe must be in the same directory as the application. On Linux, the 7z command must be available in PATH (install p7zip from your distribution's package manager). After extraction the workspace auto-scans and shows new files in the sidebar.

### Make Dictionary

Right-click a plugin and select Make Dictionary. This reads all translatable records from the plugin and creates a new dictionary file. Every entry starts with status Untranslated — the original and translation fields are identical.

If you select "with Base" variant, the operation also applies translations from loaded base dictionaries to entries that match by key or by original text.

### Make Base Dictionary

Right-click a foreign-language plugin (e.g. English Morrowind.esm) and select Make Base Dictionary. A dialog asks you to pick the native-language version (e.g. Polish Morrowind.esm). The application compares both files record by record to produce matched translation pairs.

Two modes are available:

- **Full** — all matched entries receive status Translated. When the original and native text are identical, the entry is treated as a proper noun (same word in both languages).
- **Partial** — identical entries are checked against an English dictionary. If English words are detected, the entry is marked Untranslated (likely not yet translated). If no English words are found, it is marked To Verify (probably a proper noun, but confirm manually).

### Convert Plugin

Right-click a plugin and select Convert Plugin. This applies all Translated entries from loaded dictionaries to the plugin and writes a new output file. Entries with any other status are ignored — the original plugin text stays unchanged for those records.

### Convert Plugin with Hyperlinks

Works like Convert Plugin, but additionally inserts hyperlink markers around dialog topic names in INFO response text. These markers allow the game engine to render clickable topic links in dialog windows. Use this when preparing a plugin for in-game use with topic navigation.

### Create Patch Plugin

Works like Convert Plugin but the output file contains only the records that were actually modified. Use this to produce a lightweight translation patch.

### Dictionary Merger

Tools → Dictionary Merger opens a dialog where you select multiple dictionaries and an output path. Dictionaries are merged in priority order — the last one in the list wins when entries conflict.

### Generate Localization Files

Right-click a dictionary in the sidebar and select Generate Localization Files. This produces three files in the same directory as the dictionary, named after the source ESM:

- **.cel** — maps English cell names to their native translations. Used by OpenMW to display translated cell names in the local map and cell change messages.
- **.mrk** — maps native dialog topic names back to their English equivalents. Used by OpenMW to resolve hyperlinked topic text in dialog windows.
- **.top** — maps all grammatical forms of native topic names to their canonical (nominative) form. When a topic appears in an inflected form inside dialog text, OpenMW uses this file to match it back to the correct topic. Forms are generated using the Hunspell dictionary configured in Language settings.

Only entries with status Translated and where the original differs from the translation are included. The output files use the codepage set in Language settings.

### Apply Topic Tags

Right-click a dictionary in the sidebar and select Apply Topic Tags. This scans the text of every dialogue response in that dictionary, regardless of its status, and wraps any dialogue topic it finds with hyperlink tags, so the topics appear as clickable links in-game. Only dialogue responses are tagged; voice lines are left untouched.

Alongside the canonical topic names, it also tags inflected forms of those topics, so a topic mentioned in a declined form is still linked. These forms are read from the dictionary's generated .top file, so run Generate Localization Files first if you want inflected forms tagged. An inflected form is only tagged where it does not overlap a direct topic link, which always takes priority.

It is a refresh: existing tags are removed first and re-inserted from the current set of topics, so running it again does not nest or duplicate tags. Each changed entry is recorded in history and can be reverted, and a summary of the changes is written to the log. The action is offered only for dictionaries, not for localization files.

### Remove Topic Tags

Right-click a dictionary in the sidebar and select Remove Topic Tags. This strips all topic hyperlink tags from the translated text of every dialogue response in that dictionary, leaving the plain text. Each changed entry is recorded in history and can be reverted, and a summary is written to the log.

### Find/Replace

Find/Replace is a dedicated tab in the left panel, alongside Files, Filters, and Statuses. Type the text to find in the Search field and the replacement in the Replace field below it. Use the Aa button for case-sensitive matching or the .* button for regular expression mode. Replacement always operates on the translation field.

Replace All replaces the search term in all currently visible entries. Only entries shown in the table after filtering are affected — entries hidden by type, status, or text filters are left untouched, and so are the read-only entries of other dictionaries that All Dicts shows.

Entries modified by Replace All receive the status Replaced. This makes it easy to filter and review all changes after a batch operation.

Each replacement is recorded individually in the edit history. To undo a replacement, select the affected entries in the Records table, right-click, and choose Revert. This restores the text and status each entry had before the replacement. You can also revert from the History panel: it lists the recorded changes for the selected entry with the most recent at the top. Right-click a change and choose Revert to restore the entry to that state.

### EET Import

Place an EET file (produced by ESP-ESM Translator) in the workspace folder. It appears in the sidebar with an orange [EET] tag. Right-click it and choose Import Against Source Plugin to turn it into a dictionary.

An EET file records only the original and translated text; it does not carry the structure yTranslator needs to match a translation back to the right place in a plugin. Import Against Source Plugin therefore asks you for the plugin the translation was made for. yTranslator reads that plugin to learn the correct structure of every record and then fills in each entry's translation from the EET, by record where the EET identifies it and otherwise by its original text. The result is a complete dictionary you can apply to the plugin: dialogue responses, dialogue choices and result script messages, script messages, faction ranks, descriptions and place names come through alongside item, spell, and other object names.

Because the EET file names only the game and not the plugin, yTranslator tries to find the matching plugin for you by reading the plugin name out of the file name, and pre-selects it in the plugin list when it finds a match. When it cannot, you pick the plugin by hand from the list. If a translation's original text appears in more than one place in the plugin with no single correct choice, that entry is marked Ambiguous rather than guessed, so you can resolve it yourself. Cancelling the plugin selection aborts the import and changes nothing.


The generated dictionary is saved alongside the original EET file and becomes available in the sidebar immediately. This is a one-way import — the EET file itself is not editable within yTranslator.

## Editing

Click a row in the Records table to load it into the editor. The Original panel shows the source text. The Translation panel is where you type your translation. Press Shift+Enter to commit your edit and advance to the next row. Press Ctrl+S to save the active dictionary to disk. Use File → Save All to save all modified dictionaries at once.

When you commit an edit, the entry status changes to In Progress automatically. To mark it as final, press F10 (sets status to Translated). Press F9 to explicitly set In Progress without committing.

For script records (SCTX/BNAM), the editor shows only the translatable quoted strings extracted from the script. The surrounding code structure is preserved — you cannot accidentally break the script by editing.

For single-line entries, you can also double-click the Translation column directly in the Records table to edit in place. After committing, the next row is selected automatically.

The Details panel appears when an entry has adaptation or conflict information. For Adapted entries it shows the source translation that was modified. For Changed entries it shows the old original text so you can see what changed. For Ambiguous entries it lists all conflicting translations.

## Toolbar Search

Type text into the search field to filter the Records table. Only rows matching the query are shown. Use the toggle buttons to control the search:

- **Aa** — case-sensitive matching.
- **.\*** — interpret the query as a regular expression.
- **All Dicts** — also show the matching entries of the other open dictionaries (see All Dicts below). The button is off every time yTranslator starts.
- **Key / Original / Translation** — choose which columns to search. Multiple can be active at once.

The searched text is highlighted in the Key, Original and Translation cells of every row shown, including the rows of the active dictionary, whether or not All Dicts is on. The highlight follows Aa and .* and only appears in the columns that are switched on.
Press Escape or click the Clear button in the toolbar to clear the search and show all rows again.

## All Dicts
The toolbar search normally filters only the active dictionary. Switch on the All Dicts button next to Aa and .* to look for the same text in every open dictionary. With All Dicts on and text in the search field, the Records table lists the matching entries of the active dictionary first, as before, followed by the matching entries of every other open dictionary. The rows of the other dictionaries are greyed and read-only, and a Dictionary column at the end of the table names the dictionary each of them comes from. The other dictionaries are listed in the order in which they were opened, and each keeps its own row order; sorting a column sorts the active dictionary's rows and the other rows separately, so the other rows always stay below. An entry whose key also exists in the active dictionary is listed as well. Without text in the search field, All Dicts changes nothing.
The type filter, the status filter and the Key, Original and Translation buttons apply to all rows alike. The counts in the Filters and Statuses tabs still describe the active dictionary only.
Selecting a row of another dictionary shows its original text and its translation in the editor, read-only, so that you can copy them. It never changes the active dictionary, and there is no double-click or menu action that opens the other dictionary. Rows of other dictionaries cannot be edited, given a status, reverted, translated or marked as an example, and Replace All changes only entries of the active dictionary. To work on such an entry, open its dictionary in the Files tab.
When you open another dictionary, the search text, Aa, .*, the Key, Original and Translation buttons and All Dicts stay as they are. The newly active dictionary's matching rows become the editable rows at the top, the previous dictionary's matches move into the read-only part, the selection in the editor is cleared and the highlight stays. The type and status filters are kept per dictionary as always, and the rows of other dictionaries are shown with the filters of the active dictionary.
## Status Filter (Statuses tab)

The Statuses tab shows a list of all statuses present in the current dictionary, each with a colored bullet and a count. The counts reflect the active type filter: with a record type soloed in the Filters tab, each status count is the number of matching entries within that subset rather than the whole dictionary. The counts are not narrowed by the status selection or the search field, so soloing one status still shows the full tally for the others, and typing in the search box does not change them. Click a status to solo it (show only entries with that status). Right-click to toggle individual statuses on or off. Click "All" to reset and show everything. The status filter operates independently from the type filter.

Localization files (.cel, .top, .mrk) have no status, so their entries show only the Original and Translation columns, and the Statuses tab is empty while such a file is open.

## Type Filter (Filters tab)

The Filters tab shows record types present in the current dictionary (CELL, DIAL, INFO, FNAM, TEXT, GMST, etc.). Click a type to solo it. Right-click to toggle. Works independently from the status filter.

## View Menu

- **Toggle Sidebar** — show or hide the left panel entirely.
- **Toggle Bottom Panel** — show or hide the editor area.
- **Spell Check** — when enabled, misspelled words in the Translation panel are underlined in red. Uses Hunspell dictionaries configured in Settings → Language. Right-click a misspelled word to open a menu with up to ten spelling suggestions and Add to dictionary: choosing a suggestion replaces the word, and Add to dictionary stops marking it as misspelled for the rest of the session. On a correct word, or while Spell Check is off, right-click shows the usual editing menu.
- **Grammar Check** — marks common issues with an amber wavy underline (distinct from the red wavy underline used for spelling): double spaces, unmatched quotes or parentheses, missing terminal punctuation. Quoted text within entries is shown in a lighter color for visual distinction.
- **Whitespace Markers** — renders spaces as dots and line endings as paragraph marks in the editor panels.
- **Sync Scrolling** — locks the scroll position between the Original and Translation panels so they stay aligned as you scroll either one. The setting is remembered between sessions.

## Keyboard Shortcuts

- `Ctrl+S` — save the current dictionary to disk.
- `F8` — copy the original text into the translation field (sets status to In Progress). When multiple rows are selected, it applies to every selected row.
- `F9` — set status to In Progress. When multiple rows are selected, it applies to every selected row.
- `F10` — set status to Translated. When multiple rows are selected, it applies to every selected row.
- `Del` — reset the selected entry to its original text and set status to Untranslated. When multiple rows are selected, it applies to every selected row.
- `Shift+Enter` — commit the current edit (status becomes In Progress) and select the next row.
- `Ctrl+Down` — same as Shift+Enter.
- `Ctrl+Up` — select the previous row.
- `Escape` — clear the search field.

## Annotations

The Annotations tab shows contextual information about the currently selected entry. It updates automatically when you select a row in the Records table.

For INFO entries, the panel shows the speaker's NPC name and gender when available. NPC name entries show the character's name and gender in the same way, so you can see at a glance whether a name belongs to a male or female character; this appears in dictionaries created after this change. For FNAM entries belonging to weapons, armor, clothing, or books, it shows the enchantment ID if the item is enchanted. These metadata fields help translators choose correct grammatical forms in languages where gender or item properties affect the translation.

The Original and Translation panels also highlight recognized terms inline. Dialogue topic names appear in blue, but only while you are editing a dialogue topic or dialogue response entry; on every other record type the blue highlighting is not shown. Glossary terms from loaded base dictionaries appear in green, and inflected topic forms appear in their own distinct color, and both of these appear for every record type. Only entries marked Translated contribute topic links and glossary terms. Toggle buttons beside the Next button control what is marked in the translation editor. H, I, and G turn the hyperlink, inflection, and glossary highlights on or off; turning one off lets a lower-priority highlight take over the same word, so disabling hyperlinks reveals the inflection highlight on a word that is both a topic and an inflected form, and these choices are remembered between sessions. S, Gr, and W toggle spell check, grammar check, and whitespace markers, mirroring the matching entries in the View menu so either place stays in step with the other.

When one or more localization files (.top or .mrk) are loaded in the workspace, the Annotations tab adds an Inflection section related to the current entry's translation. When any form of a topic appears in the text, every known form of that topic is listed, not only the one present, so you can see the full set of declensions at a glance. The tab is a two-column table: the first column shows each annotation and the second shows the source file it came from, and the columns can be resized. Clicking an entry copies the standard form. This section appears whether you are editing a dictionary or viewing a localization file.

## Auto Translate

The Auto Translate tab at the bottom-left provides machine translation. Select a provider from the combo box, then click Translate to fill the translation field with a suggestion.

- **CTranslate2** — an offline translation model that runs locally. Supports Bulgarian, Catalan, Croatian, Czech, Danish, Dutch, Finnish, French, Galician, German, Hungarian, Italian, Norwegian Bokmal, Polish, Portuguese (Brazil), Portuguese (Portugal), Romanian, Russian, Serbian, Slovak, Slovenian, Spanish (Latin America), Spanish (Spain), Swedish, Turkish, and Ukrainian. Finnish can be translated but has no spell-check dictionary. Does not require an internet connection. The model must be present in the `models/` folder next to the application.
- **Web providers** — online services like DeepL, Google Translate, and Claude. Each requires an API key configured in Settings → Auto Translation. The source language is read from your Language settings automatically. DeepL accepts both Free keys (ending in :fx) and keys of paid plans; yTranslator sends each key to the matching DeepL server. DeepL does not offer Catalan, Croatian, Galician or Serbian; translating to or from one of them with DeepL shows an error instead of a suggestion. Each web provider has its own list of languages, and a language missing from it shows the same kind of error naming the language. DeepL translates Portuguese (Brazil) as PT-BR, Portuguese (Portugal) as PT-PT, Spanish (Latin America) as ES-419 and Spanish (Spain) as ES; Google Translate does not distinguish these regions and translates both Portuguese languages as Portuguese and both Spanish languages as Spanish.

When the selected provider is an AI service that offers a choice of models, a model combo box appears on the row below the provider selector. It lets you pick which model performs the translation from the list the provider offers. The chosen model is remembered separately for each provider and restored the next time you select that provider. Providers without a model choice (CTranslate2 and simple translation services) do not show this control. If the model saved for the provider is no longer offered, it stays at the top of the list and a red message below the model row says that the saved model is no longer offered and asks you to select another model; the message disappears once you select a model that the provider offers.

Next to the model combo is a Refresh control. When the provider can report its own model list, clicking Refresh contacts the service and replaces the choices with the models currently available on your account. Your selected model stays selected. If the refreshed list no longer offers it, it stays at the top of the list with the red message, and it is still the model used for translation until you select another model. If the refresh cannot complete — for example when no API key is set or the service is unreachable — the existing list is kept and the reason is reported in the panel's output area.

After a successful translation, the entry status is set to Generated. Review the result and set to Translated when satisfied.
When a web provider refuses a request because it receives too many requests from your network, the suggestion area of the Auto Translate panel shows an error saying that the provider is rate-limited or blocked from this network, for example a VPN. Google Free is the provider most likely to do this, because it limits requests per address and many VPNs share one address. Try again later, turn the VPN off, or select another provider.

Additional providers can be added by placing a configuration file in the `providers/` folder next to the application.

## Entry Statuses

Each dictionary entry has a status. Only **Translated** entries are applied during Convert Plugin/Create Patch Plugin — all others are skipped. You can manually apply **Copy Original**, **Set In Progress**, **Set Translated**, **Set Untranslated**, or **Set Error** via right-click context menu on selected rows in the Records table. Copy Original, Set In Progress, Set Translated, and Set Untranslated also have keyboard shortcuts (F8, F9, F10, and Del), shown next to their menu items, and every one of these actions applies to all selected rows. Set Untranslated clears the translation and sets the status to Untranslated, the same as pressing Del. The same menu offers **Revert**, which restores each selected entry to its previous text and status from the edit history.

The context menu also lets you teach an AI provider your preferred style. Right-click one or more records and choose **Mark as Example** to store their original and current translation as reference pairs. When a selected record is already stored, the same entry reads **Unmark Example** and removes it. You can keep up to twenty examples at once; if you try to mark more, the extra selection is skipped and a message explains that the limit was reached. Examples apply to any record regardless of its status, and every stored example is sent to AI providers alongside your translation. They are managed in Settings → Auto Translation → Examples.

- **Translated** — the translation is approved. This is the only status that produces output when running Convert Plugin or Create Patch Plugin.
- **Untranslated** — no translation exists. The original and translation fields contain the same text.
- **In Progress** — assigned automatically when you edit a translation. Indicates work has started but the entry is not yet approved.
- **Generated** — assigned when the Auto Translate button fills in a translation. Review the result, then set to Translated if correct.
- **To Verify** — assigned during Make Base Dictionary (partial mode) when the original and native text are identical but no English words were detected. May be a proper noun that needs no translation, or may be an untranslated entry in a language that shares words with English. Check manually.
- **Changed** — the original text in the source plugin differs from what was originally translated. The existing translation may no longer be accurate. Compare the current original with the old original shown in the Details panel.
- **Adapted** — no entry with a matching key was found in the base dictionary, but another entry with identical original text provided a translation. The translation may not fit this context. The Details panel shows which entry it was adapted from.
- **Outdated** — like Changed, but the entry had not been approved as Translated before the source text changed.
- **Ambiguous** — multiple entries in the base dictionary offer different translations for the same original text. The Details panel lists all candidates. Pick the correct one and set to Translated.
- **Reused** — the base dictionary contained a matching original text under a different key. The translation was copied from that entry.
- **Propagated** — after you committed a translation, all entries sharing the same original text (including the committed entry itself) were updated to match. Both the source and all targets receive this status. Propagation applies even when the translation is identical to the original (a proper noun). Editing one occurrence of an already-propagated group spreads the new text to the whole group again, so the duplicates stay in sync. Entries you manually finalized with a different status are left untouched, entries that already hold the same translation are left untouched, and an entry is skipped if its record type cannot hold the text within its byte limit (for example a long translation is not propagated to a short-limit name field).
- **Replaced** — the translation was modified by a Replace All operation. Review the result and set to Translated when satisfied.
- **Missing** — during Make Base Dictionary, this record existed in the foreign file but no corresponding record was found in the native file. Requires manual translation.
- **Heuristic** — during Make Base Dictionary, this cell or topic was matched by the translation engine heuristic rather than by exact record pairing. The match may be incorrect. Verify the translation and set to Translated if correct.
- **Duplicate** — the same key appeared more than once in the source plugin. Only the first occurrence is stored.
- **Mismatch** — during Make Base Dictionary, a record existed in the native file with no corresponding record in the foreign file. Informational; no action needed.
- **Error** — the translation cannot be written to the plugin, either because it exceeds the maximum byte length for this sub-record type, contains a forbidden character, or contains a character not representable in the plugin's codepage. The validation line at the bottom states the specific reason. An entry with this status is not propagated to other entries. Fix the translation to clear it.

## Log File and Startup Options

Everything that appears in the Log tab is also written to a file named yTranslator.log in your temporary folder (the folder %TEMP% points to). The file starts fresh every time yTranslator opens, and every line carries the time it was written, so you can keep it open in a text editor, attach it to a bug report, or search it after the window is closed.

You can start yTranslator from a command prompt with these options:

- `--console` prints every log line to the command prompt you started yTranslator from, as it happens.
- `--debug` adds extra diagnostic lines, marked [debug], from operations such as creating dictionaries and converting plugins. They are off by default and are only useful when you report or investigate a problem.
- `--dump-state <file.json> --steps <steps.json> [--settings <yTranslator.ini>]` writes the state of the yTranslator panels to the JSON file and closes without showing a window. It runs the steps of the steps file one after another through the same actions as the window: `open` (a dictionary file given as `path`), `select` (a table row given as `row`, written TYPE:KEY, for example `CELL:Balmora`), `type` (the `text` typed into the translation editor), `commit` (the Apply button), `copy_original`, `set_status` (`status` is `in_progress` or `translated`), `set_untranslated`, `type_filter` and `status_filter` (a click on the filter row named by `label`), `search` (optional `text`, `case_sensitive`, `regex`, `all_dicts` and `columns` with `key`, `original` and `translation`) and `dump` (an optional `name`). Each `dump` step adds to the file the Files list, the Records table with its filters, the editor panes with the highlighted spans, the annotations, history and validation text, the Auto Translate provider list, the preview, the status bar and the end of the log. The settings are read from a temporary copy of yTranslator.ini (or of the file given with `--settings`), so the file itself is never changed. Nothing is saved, the workspace folder is not scanned and Auto Translate sends no request. The exit code is 0 when every step ran and the file was written, 1 when the settings file is missing, a step failed (the run stops there and the file still lists the steps run so far) or the file could not be written, and 2 when the options or the steps file are wrong. It is meant for automated checks.

## Settings

Open Settings via Ctrl+, or the Tools menu. Four pages are available:

- **Appearance** — choose between light and dark theme.
- **Shortcuts** — customize keyboard shortcuts for all actions. Conflicts are highlighted in red.
- **Language** — set the foreign language (source) and native language (target); both lists are ordered alphabetically and English is listed like every other language, so it can be either one (translating a Russian or Polish plugin into English works like any other direction). Choose a spell check dictionary for the Translation panel. Configure the English dictionary used for partial mode in Make Base Dictionary. The Encoding line shows which byte encoding the selected native language uses for reading and writing plugin text (Central and Eastern European languages such as Croatian, Czech, Hungarian, Polish, Romanian, Slovak, and Slovenian use Windows-1250; Cyrillic languages such as Bulgarian, Russian, Serbian, and Ukrainian use Windows-1251; the Western European languages use Windows-1252; Turkish uses Windows-1254). This is determined by the native language and is shown for reference; nothing about it is saved. A Spell Check line below it reports whether the chosen native dictionary loads and which one, so a missing or unreadable dictionary is visible without leaving the page.
- **Auto Translation** — five tabs. Local Models shows installed offline translation models and their supported languages. Web Providers shows all discovered online services with a field for each API key and an indicator of whether the provider is configured and ready to use; model selection lives in the Auto Translate panel, not here. Prompt holds the system prompt sent to AI providers; it is a single instruction shared by every AI provider, and a Reset to Default button restores the built-in prompt. The prompt is a template: it may include placeholders for the source and target languages, for the marked examples, and for the known dialogue topics, and each placeholder is filled in when a translation is requested. If you remove a placeholder, that part is simply left out. Preview is a read-only tab showing the full prompt exactly as it will be sent, with the languages and examples resolved; the dialogue topics depend on the entry being translated and are noted rather than listed. Examples lists the translation pairs you have marked as AI style references, each with its original and translation and a Remove control to delete it. When you have not marked any examples the tab shows a message saying so, and the list holds at most twenty examples.
