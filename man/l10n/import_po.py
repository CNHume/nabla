#!/usr/bin/env python3
"""Import the existing po4a translations into the JSON l10n store.

For each man/po/<lang>.po this copies its non-empty msgstr into the store as
<lang> records, matching each translation to its reference message by msgid.
Empty msgstr entries (untranslated) are skipped, so they surface as `missing`
in status.py rather than as an English fallback.

Locale reconciliation: en_GB is already present in the store as a copy, and the
legacy es.po is superseded by the store's es translation, so both are skipped;
every other po4a locale is imported under its own code.  Imported records are
stamped with
the import time, establishing a baseline from which future reference changes
are tracked.
"""

from __future__ import annotations

import glob
import json
import sys

from common import REFERENCE_LOCALE, STORE, utcnow, write_store
from extract import parse_po

PO_DIR = "man/po"

# po4a locale -> JSON locale (None = skip).
MAP: dict[str, str | None] = {
    "en_GB": None,   # already present as a copy
    "es": None,      # legacy es.po superseded by the store's es translation
}


def import_locale(doc: dict, lang: str) -> tuple[list[dict], int, int]:
    entries = parse_po(f"{PO_DIR}/{lang}.po")
    tr = {e["msgid"]: e["msgstr"] for e in entries if e["msgstr"]}
    now = utcnow()
    ref = [r for r in doc["messages"] if r["locale"] == REFERENCE_LOCALE]
    records: list[dict] = []
    missing = 0
    for r in ref:
        msg = tr.get(r["message"])
        if msg is None:
            missing += 1
            continue
        records.append(dict(r, locale=lang, message=msg,
                            updated=now, updatedBy="agent"))
    return records, len(records), missing


def main() -> None:
    argv = sys.argv[1:]
    locales = [a for a in argv if not a.startswith("-")]
    if not locales:
        locales = sorted(p.split("/")[-1][:-3] for p in glob.glob(f"{PO_DIR}/*.po"))

    doc = json.load(open(STORE, encoding="utf-8"))
    for lang in locales:
        target = MAP.get(lang, lang)
        if target is None:
            print(f"{lang}: skipped")
            continue
        records, imported, missing = import_locale(doc, lang)
        doc["messages"] = [r for r in doc["messages"] if r["locale"] != target] + records
        doc["locales"] = sorted(set(doc["locales"] + [target]))
        print(f"{lang} -> {target}: imported {imported}, missing {missing}")
    write_store(doc)
    print(f"locales ({len(doc['locales'])}): {', '.join(doc['locales'])}")


if __name__ == "__main__":
    main()
