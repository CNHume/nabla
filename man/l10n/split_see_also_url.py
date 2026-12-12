#!/usr/bin/env python3
"""Split the SEE ALSO URL onto its own literal message (one-time migration).

After the .br/.nh/.hy change to man/nabla.1, po4a extracts the "authoritative
list" paragraph and the URL as two messages.  This moves each locale's URL out
of paragraph 3 into the new literal paragraph 4, so translations stay aligned
with the reference and the URL is copied (never translated).
"""

from __future__ import annotations

import json

from common import REFERENCE_LOCALE, STORE, path_key, utcnow, write_store

P3 = [{"type": "section", "name": "see_also"}, {"type": "paragraph", "name": "3"}]
P4 = [{"type": "section", "name": "see_also"}, {"type": "paragraph", "name": "4"}]
URL = "E<.UR https://www.unicode.org/Public/UCD/latest/ucd/PropList.txt> E<.UE>"


def main() -> None:
    doc = json.load(open(STORE, encoding="utf-8"))
    now = utcnow()
    msgs = doc["messages"]
    locales = sorted({r["locale"] for r in msgs if r["locale"] != REFERENCE_LOCALE})
    en_p4 = next(r for r in msgs
                 if r["locale"] == REFERENCE_LOCALE and path_key(r["id"]["path"]) == path_key(P4))

    out = []
    stripped = 0
    for r in msgs:
        if (r["locale"] != REFERENCE_LOCALE
                and path_key(r["id"]["path"]) == path_key(P3)):
            assert URL in r["message"], f"{r['locale']} paragraph 3 lacks the URL"
            r = dict(r, message=r["message"].replace(URL, "").rstrip(),
                     updated=now, updatedBy="agent")
            stripped += 1
        out.append(r)
    for loc in locales:
        out.append(dict(en_p4, locale=loc, message=en_p4["message"],
                        updated=now, updatedBy="agent"))
    doc["messages"] = out
    write_store(doc)
    print(f"stripped the URL from {stripped} locale paragraph-3 records; "
          f"added paragraph-4 URL records for {len(locales)} locales")


if __name__ == "__main__":
    main()
