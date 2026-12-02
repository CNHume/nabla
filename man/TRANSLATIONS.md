# Translation roadmap

The nabla manual page (`nabla.1`) is localized with po4a; see `README.md` for
the tooling and workflow.  This file records the target locales, their region,
and the status of each translation.

Canonical English is the source and needs no `.po` file.

## Target locales

The following locales are in scope; Chinese splits into two scripts, for 29
`.po` files total.

| Code | Language | Notes |
|------|----------|-------|
| `am` | Amharic | |
| `ar` | Arabic | right-to-left |
| `bn` | Bengali | |
| `cs` | Czech | |
| `de` | German | |
| `el` | Greek | |
| `en_GB` | English (British) | spelling-only variant of the source |
| `es` | Spanish | |
| `fa` | Persian | right-to-left |
| `fr` | French | |
| `hi` | Hindi | Devanagari |
| `id` | Indonesian | |
| `it` | Italian | |
| `ja` | Japanese | |
| `ko` | Korean | |
| `mr` | Marathi | Devanagari |
| `nl` | Dutch | |
| `pl` | Polish | |
| `pt` | Portuguese | Brazil + Portugal |
| `ro` | Romanian | |
| `ru` | Russian | Cyrillic |
| `ta` | Tamil | |
| `th` | Thai | |
| `tr` | Turkish | |
| `uk` | Ukrainian | Cyrillic |
| `ur` | Urdu | right-to-left |
| `vi` | Vietnamese | |
| `zh_CN` | Chinese (Simplified) | mainland |
| `zh_TW` | Chinese (Traditional) | Taiwan / Hong Kong |

Chinese is represented as `zh_CN` (simplified) and `zh_TW` (traditional).
po4a accepts region codes, so these work with the existing `[po_directory]` configuration.

## Regional categories

Locales are grouped by broad region rather than by priority.

- **English:** `en` (source), `en_GB` (British spelling)
- **East Asia:** `zh_CN` (Simplified Chinese), `zh_TW` (Traditional Chinese), `ja` (Japanese), `ko` (Korean)
- **South Asia:** `hi` (Hindi), `bn` (Bengali), `ta` (Tamil), `mr` (Marathi), `ur` (Urdu)
- **West & Central Europe:** `de` (German), `fr` (French), `es` (Spanish), `pt` (Portuguese), `it` (Italian), `nl` (Dutch), `pl` (Polish), `cs` (Czech)
- **East & Southeast Europe:** `ru` (Russian), `uk` (Ukrainian), `ro` (Romanian), `el` (Greek)
- **Middle East & North Africa:** `ar` (Arabic), `fa` (Persian), `tr` (Turkish)
- **Southeast Asia & Africa:** `id` (Indonesian), `th` (Thai), `vi` (Vietnamese), `am` (Amharic)

## How a translation happens

1. `make -C man new-po LANG=<code>` creates `po/<code>.po`.
2. A translator fills the `msgstr` entries (poedit, Weblate, or a text editor).
   The `msgid` is English; the `B<...>`/`I<...>` markers must be preserved.
3. `make -C man translate` regenerates `<code>/nabla.1` once the translation is
   at least 80% complete.
4. A native speaker reviews the rendered result; `make -C man check` and CI keep
   the artifacts in sync.  Commit `po/<code>.po` and `<code>/nabla.1` together.

## Status

| Locale | Region | Status |
|--------|--------|--------|
| `am` | Southeast Asia & Africa | draft |
| `ar` | Middle East & North Africa | draft |
| `bn` | South Asia | draft |
| `cs` | West & Central Europe | draft |
| `de` | West & Central Europe | draft |
| `el` | East & Southeast Europe | draft |
| `en_GB` | English | complete |
| `es` | West & Central Europe | draft |
| `fa` | Middle East & North Africa | draft |
| `fr` | West & Central Europe | draft |
| `hi` | South Asia | draft |
| `id` | Southeast Asia & Africa | draft |
| `it` | West & Central Europe | draft |
| `ja` | East Asia | draft |
| `ko` | East Asia | draft |
| `mr` | South Asia | draft |
| `nl` | West & Central Europe | draft |
| `pl` | West & Central Europe | draft |
| `pt` | West & Central Europe | draft |
| `ro` | East & Southeast Europe | draft |
| `ru` | East & Southeast Europe | draft |
| `ta` | South Asia | draft |
| `th` | Southeast Asia & Africa | draft |
| `tr` | Middle East & North Africa | draft |
| `uk` | East & Southeast Europe | draft |
| `ur` | South Asia | draft |
| `vi` | Southeast Asia & Africa | draft |
| `zh_CN` | East Asia | draft |
| `zh_TW` | East Asia | draft |

Except for `en_GB`, all translations are machine-assisted drafts pending
native-speaker review.

## Rendering notes

The English PDF/HTML are rendered with groff.  Latin (including `pl`, `cs`,
`ro`), Cyrillic (`ru`, `uk`), and Greek (`el`) scripts render in the PDF
without extra setup.  CJK (`zh_CN`, `zh_TW`, `ja`, `ko`), Devanagari (`hi`,
`mr`), Bengali (`bn`), Tamil (`ta`), Thai (`th`), and the right-to-left Arabic
scripts (`ar`, `fa`, `ur`) may require additional groff font configuration for
the PDF; the roff source and the HTML rendering are unaffected.
