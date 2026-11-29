# Translation roadmap

The nabla manual page (`nabla.1`) is localized with po4a; see `README.md` for
the tooling and workflow.  This file records the target locales, their
priority, and the status of each translation.

Canonical English is the source and needs no `.po` file.

## Target locales

The following 21 named locales are in scope; Chinese splits into two scripts,
so the total is 22 `.po` files.

| Code | Language | Notes |
|------|----------|-------|
| `en_GB` | English (British) | spelling-only variant of the source |
| `zh_CN` | Chinese (Simplified) | mainland |
| `zh_TW` | Chinese (Traditional) | Taiwan / Hong Kong |
| `ja` | Japanese | |
| `ko` | Korean | |
| `de` | German | |
| `fr` | French | |
| `es` | Spanish | |
| `pt` | Portuguese | Brazil + Portugal |
| `it` | Italian | |
| `nl` | Dutch | |
| `ru` | Russian | Cyrillic |
| `el` | Greek | |
| `fa` | Persian | right-to-left |
| `ar` | Arabic | right-to-left |
| `hi` | Hindi | Devanagari |
| `cs` | Czech | |
| `tr` | Turkish | |
| `uk` | Ukrainian | Cyrillic |
| `id` | Indonesian | |
| `th` | Thai | |
| `vi` | Vietnamese | |

Two corrections to the source list: the ISO 639-1 code for Turkish is `tr`
(not `tu`), and Chinese is represented as `zh_CN` (simplified) and `zh_TW`
(traditional).  po4a accepts region codes, so these work with the existing
`[po_directory]` configuration.

## Priority tiers

Priority reflects the size and local-language documentation culture of each
language's bioinformatics community, plus the practical likelihood of finding
a volunteer translator.

### Tier 0 — Immediate (author, near-zero effort)

- `en_GB` — spelling-only; done in-repo to prove the workflow end-to-end.

### Tier 1 — First wave (largest communities with local-language documentation)

- `zh_CN` (Simplified Chinese) — China's sequencing ecosystem (BGI and peers).
- `ja` (Japanese) — DDBJ, KEGG, and a deep Japanese genomics tradition.
- `ko` (Korean) — KOBIC and a strong Korean genomics community.
- `de` (German) — European bioinformatics hubs.
- `fr` (French) — Institut Pasteur, INRAE, and Francophone research.
- `es` (Spanish) — Spain and Latin America.
- `pt` (Portuguese) — Brazil (Fiocruz, LNCC) in particular.

### Tier 2 — Second wave

- `ru` (Russian), `it` (Italian), `nl` (Dutch), `zh_TW` (Traditional Chinese),
  `fa` (Persian).

### Tier 3 — Regional / growing

- `hi` (Hindi), `ar` (Arabic), `tr` (Turkish), `id` (Indonesian), `th` (Thai),
  `vi` (Vietnamese).

### Tier 4 — Smaller, opportunistic

- `uk` (Ukrainian), `cs` (Czech), `el` (Greek).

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
| `en_GB` | 0 | not started |
| `zh_CN` | 1 | not started |
| `zh_TW` | 2 | not started |
| `ja` | 1 | not started |
| `ko` | 1 | not started |
| `de` | 1 | not started |
| `fr` | 1 | not started |
| `es` | 1 | not started |
| `pt` | 1 | not started |
| `it` | 2 | not started |
| `nl` | 2 | not started |
| `ru` | 2 | not started |
| `fa` | 2 | not started |
| `hi` | 3 | not started |
| `ar` | 3 | not started |
| `tr` | 3 | not started |
| `id` | 3 | not started |
| `th` | 3 | not started |
| `vi` | 3 | not started |
| `uk` | 4 | not started |
| `cs` | 4 | not started |
| `el` | 4 | not started |

## Rendering notes

The English PDF/HTML are rendered with groff.  Latin, Cyrillic (`ru`, `uk`),
and Greek (`el`) scripts render in the PDF without extra setup.  CJK (`zh_CN`,
`zh_TW`, `ja`, `ko`), Devanagari (`hi`), Thai (`th`), and the right-to-left
Arabic scripts (`ar`, `fa`) may require additional groff font configuration for
the PDF; the roff source and the HTML rendering are unaffected.
