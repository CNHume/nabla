#!/usr/bin/env python3
"""Report translation drift against the reference locale.

For each translation locale this classifies every reference message as:

    ok             the translation is at least as fresh as the reference
    stale          the reference text changed after the translation was made
    stale-literal  same, but the message isLiteral (copy, never translate)
    missing        no record for this reference path yet
    orphan         a locale record whose path no longer exists in the reference

Exits non-zero when any locale has actionable drift, so it can gate make check.
"""

from __future__ import annotations

import json
import sys
from collections import Counter

from common import REFERENCE_LOCALE, STORE, fmt_path, parse_ts, path_key

ACTIONABLE = {"stale", "stale-literal", "missing", "orphan"}


def classify(en: dict, msgs: list[dict], locale: str) -> list[tuple]:
    """Classify one locale.  Returns (kind, record) pairs, where record is the
    reference record for ok/stale/missing and the locale record for orphan."""
    loc = {path_key(r["id"]["path"]): r for r in msgs if r["locale"] == locale}
    items: list[tuple] = []
    for key, ref in en.items():
        tr = loc.pop(key, None)
        if tr is None:
            items.append(("missing", ref))
        elif parse_ts(ref["updated"]) > parse_ts(tr["updated"]):
            items.append(("stale-literal" if ref["isLiteral"] else "stale", ref))
        else:
            items.append(("ok", ref))
    items.extend(("orphan", tr) for tr in loc.values())
    return items


def main() -> None:
    argv = sys.argv[1:]
    verbose = "-v" in argv or "--verbose" in argv
    targets = [a for a in argv if not a.startswith("-")]

    doc = json.load(open(STORE, encoding="utf-8"))
    ref = doc.get("referenceLocale", REFERENCE_LOCALE)
    msgs = doc["messages"]
    en = {path_key(r["id"]["path"]): r for r in msgs if r["locale"] == ref}
    locales = targets or sorted({r["locale"] for r in msgs if r["locale"] != ref})

    exit_code = 0
    for loc in locales:
        items = classify(en, msgs, loc)
        counts = Counter(kind for kind, _ in items)
        print(f"{loc}:")
        for kind, rec in sorted(items, key=lambda kv: fmt_path(kv[1]["id"]["path"])):
            if kind == "ok" and not verbose:
                continue
            print(f"  {kind:<13} {fmt_path(rec['id']['path'])}")
            if kind in ("missing", "stale", "stale-literal"):
                print(f"                 ref: {rec['message'][:72]!r}")
        summary = ", ".join(f"{k}={v}" for k, v in sorted(counts.items()))
        print(f"  -- {len(en)} reference paths: {summary}")
        if counts.keys() & ACTIONABLE:
            exit_code = 1
    sys.exit(exit_code)


if __name__ == "__main__":
    main()
