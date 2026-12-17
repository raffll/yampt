"""Write README.md and docs/user/README.bbcode from one feature list so they stay mirrored.

Edit the lists below (groups and items in order of importance, no bold), then run:
  py scripts/readme-generator/write_readme.py
"""

import os

repo_root = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))

title = "Yet Another Morrowind Plugin Toolkit"
intro = ("A suite of tools for working with Morrowind plugins: a plugin conflict editor and merger, "
         "a translation workbench, and a command-line tool for batch translation work.")

# (heading, description, [(subheading, [text, ...]), ...]); groups and items in order of importance
apps = [
    ("yEditor.exe — Plugin Editor",
     "Views, compares, edits, and merges plugins, in the spirit of xEdit.",
     [
         ("Merging", [
             "Automatic merged patch: leveled lists plus three-way merging of individual fields",
             "Locks records or fields so later merges leave your manual changes alone",
             "One exclusion list for plugins, record IDs, record types, and sub-records",
             "Optional automatic fixes for fog density, summon persistence, and reverted cell names",
         ]),
         ("Viewing", [
             "Compares any number of plugins at once, with no plugin limit",
             "Loads plugins and OpenMW content files from a folder, a Mod Organizer 2 profile, or an OpenMW configuration",
             "Shows each record's decoded fields side by side, lined up by content across plugins",
             "Shows a topic's dialogue responses in their final in-game order, resolved the way OpenMW does it",
             "Navigation tree with xEdit-style conflict colors that carry up to each plugin",
             "Combinable filters: conflicts only, ID and name search, record type, deleted, locked, and excluded records",
             "Finds conflicting OpenMW Lua handler registrations across mods",
             "Side-by-side text comparison with character-level difference highlighting",
         ]),
         ("Editing", [
             "Edits decoded fields directly",
             "Copies or removes whole records, groups, or single fields between plugins",
             "Works on the merged patch or on a plugin you create yourself",
         ]),
         ("Maintenance", [
             "Plugin cleaning: removes evil GMSTs and junk cells in bulk",
             "Header repair: corrects master file sizes and updates the plugin version to 1.3",
         ]),
     ]),
    ("yTranslator.exe — Translation Workbench",
     "An interactive workbench for translating plugins.",
     [
         ("Translation", [
             "Built-in offline translation engine, no API key required",
             "Web translation providers: DeepL, Google Translate, ChatGPT, Claude",
             "Curated example records that guide the AI's translation style",
         ]),
         ("Editing", [
             "Three-panel editor: original text, adapted text, and your translation",
             "Record table filtered by type, sub-type, and translation status",
             "Entry validation, status tracking, and history with undo and revert",
             "Find and replace across the dictionary",
         ]),
         ("Workflows", [
             "Topic tags: marks dialogue topics, including inflected forms, as clickable links in translated responses, and removes them again",
             "Inserts dialogue hyperlinks while converting plugins",
             "EET import: turns an ESP-ESM Translator file into a complete, applicable dictionary using its source plugin",
             "Lua localization: creates a translation file from an OpenMW YAML localization file and edits it side by side with the original",
             "Generates localization files (.cel, .mrk, .top) from a dictionary",
         ]),
         ("Analysis", [
             "Spell checking per language",
             "Syntax highlighting for MWScript keywords, hyperlinks, glossary terms, and forbidden characters, each switchable",
             "Annotations: hyperlinks, speaker gender, glossary matches, and inflected topic forms",
             "Full script preview with synchronized scrolling between original and translation",
             "Live book preview",
         ]),
     ]),
    ("yampt.exe — Command Line",
     "Batch dictionary and conversion work for scripted workflows.",
     [
         ("Conversion", [
             "Converts plugins using dictionary translations",
             "Converts compiled script data without recompiling in the Construction Set",
             "Creates patch plugins that contain only the changed records",
         ]),
         ("Dictionary", [
             "Creates base dictionaries by pairing two language versions of a master file",
             "Creates plugin dictionaries from a base dictionary",
             "Merges dictionaries in priority order",
             "Adds dialogue topic tags to translated text",
         ]),
     ]),
]

general = [
    "Windows and Linux",
    "Dark mode",
    "Remembers window layout and session between runs",
]
changelog_url = "https://github.com/raffll/yampt/blob/master/CHANGELOG.md"
issues_url = "https://github.com/raffll/yampt/issues"


def markdown():
    out = [f"# {title}", "", intro, ""]
    for heading, description, groups in apps:
        out += [f"## {heading}", "", description, ""]
        for sub, items in groups:
            out.append(f"### {sub}")
            out += [f"- {text}" for text in items]
            out.append("")
    out += ["## General", ""] + [f"- {item}" for item in general] + [""]
    out += ["## Changelog", "", f"See the [full changelog]({changelog_url}) for version history.", ""]
    out += ["## Bug Reports", "", f"Report bugs and feature requests on [GitHub]({issues_url}) or in the Nexus Mods comments section.", ""]
    return "\n".join(out)


def bbcode():
    out = [f"[center][size=6][b][color=#e8c26a]{title}[/color][/b][/size][/center]", "", intro, ""]
    for heading, description, groups in apps:
        out += [f"[size=5][b][color=#6fb7e8]{heading}[/color][/b][/size]", description, ""]
        for sub, items in groups:
            out.append(f"[size=4][b][color=#8fd18a]{sub}[/color][/b][/size]")
            out += [f"• {text}" for text in items]
            out.append("")
    out += ["[size=5][b][color=#6fb7e8]General[/color][/b][/size]"] + [f"• {item}" for item in general] + [""]
    out += ["[size=5][b][color=#6fb7e8]Changelog[/color][/b][/size]", f"See the [url={changelog_url}]full changelog[/url] for version history.", ""]
    out += ["[size=5][b][color=#6fb7e8]Bug Reports[/color][/b][/size]", f"Report bugs and feature requests on [url={issues_url}]GitHub[/url] or in the Nexus Mods comments section.", ""]
    return "\n".join(out)


def main():
    for path, content in ((os.path.join(repo_root, "README.md"), markdown()),
                          (os.path.join(repo_root, "docs", "user", "README.bbcode"), bbcode())):
        with open(path, encoding="utf-8", newline="") as handle:
            newline = "\r\n" if "\r\n" in handle.read() else "\n"
        with open(path, "w", encoding="utf-8", newline="") as handle:
            handle.write(content.replace("\n", newline))
        print("wrote", path)


if __name__ == "__main__":
    main()