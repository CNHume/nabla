# The Localizer

A JSON-based replacement for po4a's gettext sources, piloted on the man page.
The key idea is to give every message a **stable structural path** instead of
using the English text (the `msgid`) as its identity.  An English edit then
changes a message's *text* without changing its *path*, so drift can be tracked
exactly: *same path, new text ⇒ the translation is stale*.

## Files

| File | Role |
|------|------|
| `common.py`    | shared helpers: `path_key`, `slugify`, `fmt_path`, `parse_ts`, `utcnow`, `write_store` |
| `extract.py`   | parse `man/po/nabla.pot`, assign typed paths, rewrite the `en_US` records (change-aware) |
| `status.py`    | report per-locale drift: ok / stale / missing / orphan |
| `generate.py`  | render a locale man page via a po4a bridge; renders only fresh translations and falls back to the reference (with a warning) for stale/missing (msgid-keyed; to be replaced by a path-keyed roff walker) |
| `import_po.py` | bulk-import the legacy `man/po/*.po` translations into the store (empty `msgstr` stays missing) |
| `add_copy.py`  | add a locale whose records copy the reference verbatim (e.g. `en_GB`) |
| `add_es.py`    | the `es` translation table and importer |
| `messages.json`| the store |

## Store format

`messages.json` holds flat records:

```json
{
  "id":        { "path": [ { "type": "options", "name": "entry" }, { "type": "entry", "name": "B" } ] },
  "isLiteral": false,
  "locale":    "es",
  "message":   "Ignora los 25 puntos de código White_Space de Unicode. ...",
  "updated":   "2026-12-12T05:47:28.076596+00:00",
  "updatedBy": "agent"
}
```

- **`id.path`** is the cross-reference: the same path ties the same message to
  its record in every locale.  Each position has a `type` and a `name`; the
  path has no implicit order (the roff supplies the reading order).
- **`updated`** means different things by locale.  For `en_US` it is *when the
  reference text last changed*; for a translation it is *when it was last
  (re)translated*.  `en_US.updated > locale.updated` ⇒ stale.
- **`isLiteral`** marks text that must be copied, never translated (e.g. the
  `.TH` name/source fields).
- **`updatedBy`** is a user id or `"agent"`.

## Path vocabulary

| Position | Meaning |
|----------|---------|
| `th` (`name`/`date`/`source`/`manual`) | a `.TH` field |
| `section` (`<name>`)                   | a `.SH` heading |
| `entry` (`<key>`)                      | a `.TP` description; `key` is the code tag (`b`) or a slug of a prose tag (`edit-distance`) |
| `entry`/`tag` (`text`)                 | a prose `.TP` tag itself (EXAMPLE captions, ALGORITHM labels) |
| `paragraph` (`1`, `2`, …)              | a `.PP` paragraph |

Code `.TP` tags (`B<-b>`, `B<record>`) are structural and never stored; prose
`.TP` tags are messages in their own right.

## Workflow

```sh
python3 man/l10n/extract.py        # update en_US after an edit to man/nabla.1
python3 man/l10n/status.py         # see what drifted; exit 1 when actionable
python3 man/l10n/add_es.py         # (re)translate Spanish
python3 man/l10n/add_copy.py en_GB # refresh a copy locale
python3 man/l10n/generate.py es   # render the page (po4a bridge)
python3 man/l10n/status.py         # confirm: all ok
```

`import_po.py` migrates the legacy `man/po/*.po` translations into the store.
It imports every non-empty `msgstr` (empty ones stay `missing`), skips `en_GB`
(already a copy) and `es` (the legacy po, superseded by the store's `es`
translation), and stamps imported records
with the import time as the baseline for future drift tracking.

`status.py` classifies each reference message per locale:

- **ok** — the translation is at least as fresh as the reference.
- **stale** — the reference text changed after the translation; needs re-translation.
- **stale-literal** — stale, but `isLiteral`; just copy the reference.
- **missing** — no record yet; needs a first translation.
- **orphan** — a locale record whose path no longer exists in the reference.

`generate.py` consults the same classification: it renders an `ok` translation,
but for `stale` / `stale-literal` / `missing` it emits the reference text
instead (never a translation known to be out of date) and reports each such
path on stderr.  `orphan` records are simply not rendered.
