# Translation roadmap

The nabla manual page (`nabla.1`) is localized with the Localizer; see
`README.md` and `l10n/README.md` for the tooling and workflow.  This file
records the target locales, their region, and the status of each translation.

Canonical English (`en_US`) is the reference locale.

## Target locales

The following locales are in scope; Chinese splits into two scripts, for 29
translations total.

| Code | Language | Notes |
|------|----------|-------|
| `am` | Amharic | |
| `ar` | Arabic | right-to-left |
| `bn` | Bengali | |
| `cs` | Czech | |
| `de` | German | |
| `el` | Greek | |
| `en_GB` | English (British) | spelling-only variant of the source |
| `es` | Spanish | all Spanish-speaking regions |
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

Chinese is represented as `zh_CN` (simplified) and `zh_TW` (traditional); the
Localizer accepts region codes as locale identifiers.

## Regional categories

Locales are grouped by broad region rather than by priority.

- **English:** `en` (source), `en_GB` (British spelling)
- **East Asia:** `ja` (Japanese), `ko` (Korean), `zh_CN` (Simplified Chinese), `zh_TW` (Traditional Chinese)
- **South Asia:** `bn` (Bengali), `hi` (Hindi), `mr` (Marathi), `ta` (Tamil), `ur` (Urdu)
- **West Europe:** `cs` (Czech), `de` (German), `es` (Spanish), `fr` (French), `it` (Italian), `nl` (Dutch), `pl` (Polish), `pt` (Portuguese)
- **East Europe:** `el` (Greek), `ro` (Romanian), `ru` (Russian), `uk` (Ukrainian)
- **Middle East & Africa:** `am` (Amharic), `ar` (Arabic), `fa` (Persian), `tr` (Turkish)
- **Southeast Asia:** `id` (Indonesian), `th` (Thai), `vi` (Vietnamese)

## How a translation happens

1. Edit `nabla.1`, then `make -C man pot` and `python3 man/l10n/extract.py`
   refresh the template and the `en_US` reference records.
2. `python3 man/l10n/status.py` lists which messages are stale or missing per
   locale.
3. A translator fills the `message` fields in `l10n/messages.json` (or an
   importer script); the `B<...>`/`I<...>`/`E<...>` markers must be preserved.
4. `python3 man/l10n/generate.py <code>` regenerates `<code>/nabla.1`.
5. A native speaker reviews the rendered result; `make -C man check` and CI keep
   the artifacts in sync.  Commit `l10n/messages.json` and `<code>/nabla.1`
   together.

## Status

| Locale | Region | Status |
|--------|--------|--------|
| `am` | Middle East & Africa | draft |
| `ar` | Middle East & Africa | draft |
| `bn` | South Asia | draft |
| `cs` | West Europe | draft |
| `de` | West Europe | draft |
| `el` | East Europe | draft |
| `en_GB` | English | complete |
| `es` | West Europe | draft |
| `fa` | Middle East & Africa | draft |
| `fr` | West Europe | draft |
| `hi` | South Asia | draft |
| `id` | Southeast Asia | draft |
| `it` | West Europe | draft |
| `ja` | East Asia | draft |
| `ko` | East Asia | draft |
| `mr` | South Asia | draft |
| `nl` | West Europe | draft |
| `pl` | West Europe | draft |
| `pt` | West Europe | draft |
| `ro` | East Europe | draft |
| `ru` | East Europe | draft |
| `ta` | South Asia | draft |
| `th` | Southeast Asia | draft |
| `tr` | Middle East & Africa | draft |
| `uk` | East Europe | draft |
| `ur` | South Asia | draft |
| `vi` | Southeast Asia | draft |
| `zh_CN` | East Asia | draft |
| `zh_TW` | East Asia | draft |

Except for `en_GB`, all translations are machine-assisted drafts pending
native-speaker review.

## Rendering notes

The English PDF/HTML are rendered with groff.  Latin (including `cs`, `pl`,
`ro`), Cyrillic (`ru`, `uk`), and Greek (`el`) scripts render in the PDF
without extra setup.  CJK (`zh_CN`, `zh_TW`, `ja`, `ko`), Devanagari (`hi`,
`mr`), Bengali (`bn`), Tamil (`ta`), Thai (`th`), and the right-to-left Arabic
scripts (`ar`, `fa`, `ur`) may require additional groff font configuration for
the PDF; the roff source and the HTML rendering are unaffected.
