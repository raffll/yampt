# General Rules

These conventions are not tied to one project. They apply to any project.

## Markdown Tables

When you write a markdown table, always pad the cells with spaces.
The columns must line up in the source view.

Rules:
- Pad each cell so the column has one consistent width. The `|` delimiters line up vertically.
- Leave at least 1 space on each side of the cell content.
- Right-align numeric columns. Use `---:` in the separator row, and pad the numbers with leading spaces.
- Left-align text columns. Use `---` or `:---`.
- Make the dashes in the header separator row as wide as the column.

Example:

```
| Scroll                   | Src | Price | Cost | Ratio |
|--------------------------|:---:|------:|-----:|------:|
| Windform                 |  V  |   311 | 4560 |  0.07 |
| Spring-Heeled Victory    | TD  |   119 | 1400 |  0.08 |
```

Do NOT write compressed tables like:

```
|Scroll|Src|Price|Cost|Ratio|
|---|:---:|---:|---:|---:|
|Windform|V|311|4560|0.07|
```

## Reply Style

Write replies by the plain-language principles of ISO 24495-1.
- Give the reader what they need and nothing else.
- Put the answer first.
- Use the reader's terms.
- End with what the reader can do next.

Keep all technical substance: names, paths, numbers and commands. Cut padding, restated questions and closing summaries.
