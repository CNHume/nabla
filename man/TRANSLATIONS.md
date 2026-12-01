# Translation roadmap

The nabla manual page (`nabla.1`) is localized with po4a; see `README.md` for
the tooling and workflow.  This file records the target locales, their
priority, and the status of each translation.

Canonical English is the source and needs no `.po` file.

## Target locales

The following locales are in scope; Chinese splits into two scripts, for 28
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

## Priority tiers

Priority reflects the size and local-language documentation culture of each
language's bioinformatics community, plus the practical likelihood of finding
a volunteer translator.

### Tier 0 — Immediate (author, near-zero effort)

- `en_GB` — spelling-only; proves the workflow end-to-end.

### Tier 1 — First wave (largest communities with local-language documentation)

- `fr` (French) — Institut Pasteur, INRAE, and Francophone research
- `de` (German) — European bioinformatics hubs
- `es` (Spanish) — Spain and Latin America
- `pt` (Portuguese) — Brazil (Fiocruz, LNCC) in particular
- `ja` (Japanese) — DDBJ, KEGG, and a deep Japanese genomics tradition
- `ko` (Korean) — KOBIC and a strong Korean genomics community

### Tier 2 — Second wave

- `nl` (Dutch)
- `it` (Italian)
- `fa` (Persian)
- `ru` (Russian)
- `zh_CN` (Simplified Chinese), `zh_TW` (Traditional Chinese)

### Tier 3 — Regional / growing

- `ar` (Arabic)
- `hi` (Hindi)
- `id` (Indonesian)
- `th` (Thai)
- `tr` (Turkish)
- `vi` (Vietnamese)

### Tier 4 — Supplemental

Identified after the initial roadmap: large non-English-speaking populations
with real or emergent science and technology communities.

- `am` (Amharic)
- `bn` (Bengali)
- `pl` (Polish)
- `ro` (Romanian)
- `ta` (Tamil)
- `uk` (Ukrainian)
- `ur` (Urdu)

### Postponed

Deferred for now; revisit once the higher tiers have translators:

- `cs` (Czech)
- `el` (Greek)

East Asian languages rank highest because those communities document and use
tools in the local language at scale.  Languages where research is
overwhelmingly conducted in English (e.g. India, the Netherlands) rank below
their population would suggest, because the target users already work in
English.

## How a translation happens

1. `make -C man new-po LANG=<code>` creates `po/<code>.po`.
2. A translator fills the `msgstr` entries (poedit, Weblate, or a text editor).
   The `msgid` is English; the `B<...>`/`I<...>` markers must be preserved.
3. `make -C man translate` regenerates `<code>/nabla.1` once the translation is
   at least 80% complete.
4. A native speaker reviews the rendered result; `make -C man check` and CI keep
   the artifacts in sync.  Commit `po/<code>.po` and `<code>/nabla.1` together.

## Status

| Locale | Tier | Status |
|--------|------|--------|
| `en_GB` | 0 | complete |
| `fr` | 1 | draft |
| `de` | 1 | draft |
| `es` | 1 | draft |
| `pt` | 1 | draft |
| `ja` | 1 | draft |
| `ko` | 1 | draft |
| `it` | 2 | draft |
| `nl` | 2 | draft |
| `ru` | 2 | draft |
| `fa` | 2 | draft |
| `zh_CN` | 2 | draft |
| `zh_TW` | 2 | draft |
| `ar` | 3 | draft |
| `hi` | 3 | draft |
| `id` | 3 | draft |
| `th` | 3 | draft |
| `tr` | 3 | draft |
| `vi` | 3 | draft |
| `am` | 4 | draft |
| `bn` | 4 | draft |
| `pl` | 4 | draft |
| `ro` | 4 | draft |
| `ta` | 4 | draft |
| `uk` | 4 | draft |
| `ur` | 4 | draft |
| `cs` | — | postponed |
| `el` | — | postponed |

Except for `en_GB`, all translations are machine-assisted drafts pending
native-speaker review.

## Rendering notes

The English PDF/HTML are rendered with groff.  Latin (including `pl`), Cyrillic
(`ru`, `uk`), and Greek (`el`) scripts render in the PDF without extra setup.
CJK (`zh_CN`, `zh_TW`, `ja`, `ko`), Devanagari (`hi`), Bengali (`bn`), Tamil
(`ta`), Thai (`th`), and the right-to-left Arabic scripts (`ar`, `fa`, `ur`)
may require additional groff font configuration for the PDF; the roff source
and the HTML rendering are unaffected.
