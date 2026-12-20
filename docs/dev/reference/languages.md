# Supported Languages

yampt's supported languages are defined in `languages.json` (deployed next to the executable). Adding a new language requires only editing this file — no recompilation needed.

Current languages:

| Code | Language | Spellcheck dict | Translation model |
|------|----------|-----------------|-------------------|
| BG | Bulgarian | bg_BG | nllb-600M |
| CA | Catalan | ca_ES | nllb-600M |
| HR | Croatian | hr_HR | nllb-600M |
| CS | Czech | cs_CZ | nllb-600M |
| DA | Danish | da_DK | nllb-600M |
| NL | Dutch | nl_NL | nllb-600M |
| FI | Finnish | (none — translation-only) | nllb-600M |
| FR | French | fr_FR | nllb-600M |
| GL | Galician | gl_ES | nllb-600M |
| DE | German | de_DE | nllb-600M |
| HU | Hungarian | hu_HU | nllb-600M |
| IT | Italian | it_IT | nllb-600M |
| NB | Norwegian Bokmal | nb_NO | nllb-600M |
| PL | Polish | pl_PL (SJP) | nllb-600M |
| PT-BR | Portuguese (Brazil) | pt_BR | nllb-600M |
| PT | Portuguese (Portugal) | pt_PT | nllb-600M |
| RO | Romanian | ro_RO | nllb-600M |
| RU | Russian | ru_RU | nllb-600M |
| SR | Serbian | sr_RS | nllb-600M |
| SK | Slovak | sk_SK | nllb-600M |
| SL | Slovenian | sl_SI | nllb-600M |
| ES-LA | Spanish (Latin America) | es_MX | nllb-600M |
| ES | Spanish (Spain) | es_ES | nllb-600M |
| SV | Swedish | sv_SE | nllb-600M |
| TR | Turkish | tr_TR | nllb-600M |
| UK | Ukrainian | uk_UA | nllb-600M |

Hunspell Spell-Check Dictionaries
Source: https://github.com/wooorm/dictionaries (UTF-8 normalized versions)

These dictionary files are NOT stored in this repository. They are provided by
the wooorm/dictionaries git submodule at external/dictionaries (pinned commit
8cfea40) and copied into the application's dictionaries/ folder at build time,
renaming each upstream index.aff / index.dic to the locale prefix used by yampt.

Each dictionary retains its original license from the upstream project.

## Translation Engine

The NLLB-600M model supports all languages natively. Language codes for CTranslate2:
- `eng_Latn` → `bul_Cyrl` (EN→BG)
- `eng_Latn` → `cat_Latn` (EN→CA)
- `eng_Latn` → `hrv_Latn` (EN→HR)
- `eng_Latn` → `ces_Latn` (EN→CS)
- `eng_Latn` → `dan_Latn` (EN→DA)
- `eng_Latn` → `nld_Latn` (EN→NL)
- `eng_Latn` → `fin_Latn` (EN→FI, translation-only — no Hunspell dictionary shipped)
- `eng_Latn` → `fra_Latn` (EN→FR)
- `eng_Latn` → `glg_Latn` (EN→GL)
- `eng_Latn` → `deu_Latn` (EN→DE)
- `eng_Latn` → `hun_Latn` (EN→HU)
- `eng_Latn` → `ita_Latn` (EN→IT)
- `eng_Latn` → `nob_Latn` (EN→NB)
- `eng_Latn` → `pol_Latn` (EN→PL)
- `eng_Latn` → `por_Latn` (EN→PT-BR)
- `eng_Latn` → `por_Latn` (EN→PT)
- `eng_Latn` → `ron_Latn` (EN→RO)
- `eng_Latn` → `rus_Cyrl` (EN→RU)
- `eng_Latn` → `srp_Cyrl` (EN→SR)
- `eng_Latn` → `slk_Latn` (EN→SK)
- `eng_Latn` → `slv_Latn` (EN→SL)
- `eng_Latn` → `spa_Latn` (EN→ES-LA)
- `eng_Latn` → `spa_Latn` (EN→ES)
- `eng_Latn` → `swe_Latn` (EN→SV)
- `eng_Latn` → `tur_Latn` (EN→TR)
- `eng_Latn` → `ukr_Cyrl` (EN→UK)

## Codepages (from OpenMW `components/toutf8/`)

OpenMW supports exactly 3 codepages (win1250, win1251, win1252). Every yampt language maps to one of these except Turkish, which uses Windows-1254 (Morrowind on a Turkish system):

| Codepage | OpenMW name | Languages |
|----------|-------------|-----------|
| Windows-1250 | `win1250` | HR, CS, HU, PL, RO, SK, SL (Central/Eastern European) |
| Windows-1251 | `win1251` | BG, RU, SR, UK (Cyrillic) |
| Windows-1252 | `win1252` | CA, DA, NL, EN, FI, FR, GL, DE, IT, NB, PT-BR, PT, ES-LA, ES, SV (Western European) |
| Windows-1254 | none      | TR (Turkish) |

yampt must support all 4 codepages for reading/writing ESM/ESP files. The codepage determines how raw bytes in plugin files are decoded to Unicode and re-encoded on save.

## Rules

- Never drop support for any of these languages.
- When adding a new language-dependent feature (spell check, translation suggestions, codepage detection), ensure it works for all of them.
- The GUI language selector must offer all target languages.
- Fine-tuning data is currently PL-only, but the base NLLB model handles all of them without fine-tuning.
- All 4 codepages (1250, 1251, 1252, 1254) must be supported for ESM/ESP reading and writing.
- The Translate button only works on entries with status `untranslated`. For all other statuses, it shows an info message and does nothing. Do NOT remove or bypass this restriction.

## Provider Language Codes

Each web provider file in `providers/` lists the codes that provider uses in a `languages` object keyed by the lowercase yampt language code (for example `pt-br`). Each entry has a `source` and a `target` code. English is one yampt language (EN); DeepL maps it to `EN` as source and `EN-US` as target. A language missing from a provider, or an entry without the source or target code, keeps the provider selectable, and translating reports an error that names the language.

- DeepL: Portuguese (Brazil) is `PT-BR`, Portuguese (Portugal) `PT-PT`, Spanish (Latin America) `ES-419`, Spanish (Spain) `ES`. Both Portuguese variants use `PT` and both Spanish variants use `ES` as source code. DeepL does not offer Catalan, Croatian, Galician or Serbian.
- Google Cloud and Google Free: no regional variants, so all four Portuguese and Spanish languages send `pt` or `es`.
- Chat providers (ChatGPT, Claude) have no `languages` object and receive the yampt code in the prompt.

Details: `docs/dev/reference/translation-providers.md`.
