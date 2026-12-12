#!/usr/bin/env python3
"""Generate a localized man page from the l10n JSON store (pilot).

Bridges to po4a for roff rendering: it writes a .po that covers every message
po4a extracts from the master (including the .TP tags, which are code kept
verbatim), with the translatable strings filled from the JSON store, then runs
po4a-translate.  A native roff-walking generator can replace this later.

Only fresh translations are rendered.  A stale message (the reference changed
after it was translated) or a missing one is rendered from the reference
instead, so the page never ships a translation known to be out of date; each
such message is reported on stderr.
"""

from __future__ import annotations

import json
import os
import subprocess
import sys
from collections import Counter

from extract import parse_po
from common import REFERENCE_LOCALE, fmt_path, path_key
from status import classify

STORE = "man/l10n/messages.json"
MASTER = "man/nabla.1"
POT = "man/po/nabla.pot"


def po_escape(s: str) -> str:
    return (s.replace("\\", "\\\\").replace('"', '\\"')
             .replace("\n", "\\n").replace("\t", "\\t").replace("\r", "\\r"))


def main() -> None:
    locale = sys.argv[1] if len(sys.argv) > 1 else "en_GB"
    doc = json.load(open(STORE, encoding="utf-8"))
    records = doc["messages"]

    en = {path_key(r["id"]["path"]): r
          for r in records if r["locale"] == REFERENCE_LOCALE}
    tr = {path_key(r["id"]["path"]): r["message"]
          for r in records if r["locale"] == locale}

    # Render only fresh translations; stale/missing fall back to the reference.
    trans: dict[str, str] = {}
    problems: list[tuple] = []
    for kind, rec in classify(en, records, locale):
        if kind == "ok":
            trans[rec["message"]] = tr[path_key(rec["id"]["path"])]
        elif kind in ("stale", "stale-literal", "missing", "orphan"):
            problems.append((kind, rec))
    if problems:
        for kind, rec in sorted(problems, key=lambda kv: fmt_path(kv[1]["id"]["path"])):
            print(f"  {kind:<13} {fmt_path(rec['id']['path'])}", file=sys.stderr)
        counts = Counter(k for k, _ in problems)
        print(f"{locale}: {len(problems)} problem message(s) "
              f"({', '.join(f'{k}={v}' for k, v in sorted(counts.items()))}); "
              f"stale/missing rendered from the reference", file=sys.stderr)

    po_path = f"man/l10n/{locale}.po"
    out_path = f"man/{locale}/nabla.1"
    with open(po_path, "w", encoding="utf-8") as f:
        f.write('msgid ""\nmsgstr ""\n'
                '"Content-Type: text/plain; charset=UTF-8\\n"\n\n')
        for e in parse_po(POT):
            msgid = e["msgid"]
            msgstr = trans.get(msgid, msgid)   # tags / unmapped stay verbatim
            f.write(f'msgid "{po_escape(msgid)}"\n'
                    f'msgstr "{po_escape(msgstr)}"\n\n')

    os.makedirs(os.path.dirname(out_path), exist_ok=True)
    subprocess.run(
        ["po4a-translate", "-f", "man", "-M", "UTF-8", "-L", "UTF-8",
         "-m", MASTER, "-p", po_path, "-l", out_path],
        check=True)
    print(f"generated {out_path}")


if __name__ == "__main__":
    main()
