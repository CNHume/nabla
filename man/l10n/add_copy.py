#!/usr/bin/env python3
"""Add (or refresh) a copy locale whose records duplicate the reference.

Usage: python3 man/l10n/add_copy.py <locale> [<locale> ...]

A copy locale inherits the reference text verbatim (en_GB, for example).  Its
records mirror the reference paths exactly, so a later reference change marks
the copies stale and they can be refreshed by re-running this script.
"""

from __future__ import annotations

import json
import sys

from common import REFERENCE_LOCALE, STORE, utcnow


def main() -> None:
    locales = sys.argv[1:]
    if not locales:
        raise SystemExit("usage: add_copy.py <locale> [<locale> ...]")

    doc = json.load(open(STORE, encoding="utf-8"))
    now = utcnow()
    ref = [r for r in doc["messages"] if r["locale"] == REFERENCE_LOCALE]
    copies = [dict(r, locale=loc, message=r["message"], updated=now, updatedBy="agent")
              for loc in locales for r in ref]
    doc["messages"] = [r for r in doc["messages"] if r["locale"] not in locales] + copies
    doc["locales"] = sorted(set(doc["locales"] + locales))
    json.dump(doc, open(STORE, "w", encoding="utf-8"), ensure_ascii=False, indent=2)
    for loc in locales:
        print(f"added {len(ref)} {loc} records")
    print(f"total {len(doc['messages'])} messages")


if __name__ == "__main__":
    main()
