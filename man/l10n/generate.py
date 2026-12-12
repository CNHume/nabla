#!/usr/bin/env python3
"""Generate a localized man page from the l10n JSON store (pilot).

Bridges to po4a for roff rendering: it writes a .po that covers every message
po4a extracts from the master (including the .TP tags, which are code kept
verbatim), with the translatable strings filled from the JSON store, then runs
po4a-translate.  A native roff-walking generator can replace this later.
"""

from __future__ import annotations

import json
import os
import subprocess
import sys

from extract import parse_po

STORE = "man/l10n/messages.json"
MASTER = "man/nabla.1"
POT = "man/po/nabla.pot"


def po_escape(s: str) -> str:
    return (s.replace("\\", "\\\\").replace('"', '\\"')
             .replace("\n", "\\n").replace("\t", "\\t").replace("\r", "\\r"))


def id_key(id_obj: dict) -> str:
    return json.dumps(id_obj, sort_keys=True)


def main() -> None:
    locale = sys.argv[1] if len(sys.argv) > 1 else "en_GB"
    doc = json.load(open(STORE, encoding="utf-8"))
    records = doc["messages"]

    # Map en_US text (the msgid) -> target-locale text.
    en_by_id = {id_key(r["id"]): r["message"] for r in records if r["locale"] == "en_US"}
    tr_by_id = {id_key(r["id"]): r["message"] for r in records if r["locale"] == locale}
    trans = {en: tr_by_id.get(k, en) for k, en in en_by_id.items()}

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
