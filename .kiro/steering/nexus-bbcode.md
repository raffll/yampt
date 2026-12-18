# Nexus Mods BBCode

How to write the Nexus Mods description (`.bbcode`) for any of my mods. Nexus
shows every line break and draws its own spacing around block tags, so the
layout below is fixed. Always generate the BBCode from the markdown README;
never hand-edit the `.bbcode` file.

## Generator

- Shared converter: `C:\OMEN\Morrowind\MO2\mods\Remastered Rebalance Redux\tools\readme\readme_to_bbcode.py`.
  Use `nexus_layout(convert(markdown, True))` from it.
- Preview: `tools/readme/bbcode_preview.py` (same folder) renders BBCode as dark-theme
  HTML. Open the HTML to check before posting; the final check is the Nexus
  description preview.
- Regenerate the `.bbcode` in the same change as every README edit.
- The page ends with a Changelog section: one `[code]` block, each version on
  its own line followed by its entries. When the mod keeps a separate
  `CHANGELOG.md` (Remastered Rebalance Redux), the converter appends it; never
  copy the changelog into the README.

## Colors

| Element                                       | Style                      | Color     |
|-----------------------------------------------|----------------------------|-----------|
| Title (`#`)                                   | centered, `[size=6]`, bold | `#e8c26a` |
| Section (`##`)                                | `[size=5]`, bold           | `#6fb7e8` |
| Subsection (`###`)                            | `[size=4]`, bold           | `#8fd18a` |
| Group label (a line like `**Stats Group:**`)  | not bold                   | `#8fd18a` |
| Block label (`*Label*` above a block)         | italic, bold               | `#e8a35a` |
| Names, paths, settings, values (`` `code` ``) | color only, no `[font]`    | `#7fd4d4` |
| Bold words in text (`**x**`)                  | bold                       | `#e8c26a` |
| "NOT" in "Does NOT ..."                       | bold                       | `#e57373` |

- Never nest one `[color]` inside another. Close the outer color before an
  inner one and reopen it after (the converter does this for code inside bold).
- Items that sit inside a list look like the other items in it (a nested
  parent such as `Counter Mode` uses the `code` color, not a label color).

## Layout

- No `[list]` / `[*]`. Bullets are plain lines starting with `• `; nested
  bullets start with an em space (U+2003) and `◦ `.
- Exactly one blank line after the title, before and after each divider
  (`[line]`), before each heading and each green group label, and between a paragraph and a bullet list (either order). No
  other blank lines.
- `[code]` for long blocks and for any block aligned in columns (value lines
  like `fMagesGuildTravel   10 -> 50`; Nexus collapses the spaces outside
  `[code]`). Short unaligned snippets of up to 3 lines (e.g. `content=` lines)
  are plain lines in the `code` color, with a blank line before them.
- Nothing directly after `[/code]` on a new line: the next element follows
  `[/code]` without a line break.
- Markdown tables become `[code]` blocks (Nexus table support is not
  confirmed).
- Links: `[text](https://...)` becomes `[url=https://...]text[/url]`.
- Join lines wrapped at 80 columns in the markdown; every source line break
  shows on Nexus.
