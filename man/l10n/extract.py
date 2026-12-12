#!/usr/bin/env python3
"""Extract translatable messages from the man page into the JSON l10n store.

This is the pilot extractor for the JSON-based localization design.  It reads
the messages po4a already extracted into man/po/nabla.pot (which preserves the
inline markup as B<...>/I<...> markers), assigns each a structural ROFF path,
and (re)writes the reference locale (en_US) records.

The ROFF path is the address of a message in the man page's block nesting:

    ["th", "manual"]           the .TH "User Commands" field
    ["name"]                   the .SH NAME heading (text is translated)
    ["options", "b"]           the -b option description
    ["description", "record"]  the record-mode description in DESCRIPTION
    ["description", "p", "2"]  the 2nd plain paragraph in DESCRIPTION

Only the description/heading/paragraph text is a message; a .TP tag (B<-b>)
is structural code and never appears in the store, but a prose .TP tag (e.g.
the EXAMPLE captions) is itself a message at path [..., "entry", key, "tag"].

Re-extraction is change-aware: a path whose text is unchanged keeps its prior
`updated` timestamp (so a translation stays current), while a changed or new
path is stamped with the current time.  Non-reference records are preserved,
so extraction never drops translations; status.py reports the drift they now
have.
"""

from __future__ import annotations

import json
import os
import re

from common import (AUTHOR, REFERENCE_LOCALE, STORE, fmt_path, path_key, pos,
                    slugify, utcnow, write_store)

POT = "man/po/nabla.pot"

TH_FIELDS = ["name", "date", "source", "manual"]
TH_LITERAL = {"name", "source"}


def unquote(s: str) -> str:
    """Strip one .po source line of its surrounding quotes and unescape."""
    inner = s.strip().strip('"')
    out: list[str] = []
    i = 0
    while i < len(inner):
        if inner[i] == "\\" and i + 1 < len(inner):
            nxt = inner[i + 1]
            esc = {"n": "\n", "t": "\t", "r": "\r", '"': '"', "\\": "\\"}.get(nxt)
            if esc is not None:
                out.append(esc)
                i += 2
                continue
        out.append(inner[i])
        i += 1
    return "".join(out)


def parse_po(path: str) -> list[dict]:
    """Parse a .po/.pot file.  Entries are separated by blank lines; the
    leading gettext header entry (empty msgid) is skipped."""
    text = open(path, encoding="utf-8").read()
    entries: list[dict] = []
    for block in text.split("\n\n"):
        e: dict = {}
        msgid: list[str] = []
        msgstr: list[str] = []
        state = None
        for line in block.split("\n"):
            if line.startswith("#. type: "):
                e["type"] = line[9:].strip()
            elif line.startswith("#:"):
                e.setdefault("refs", []).append(line[3:].strip())
            elif line.startswith("#,"):
                e["flags"] = line[3:].strip()
            elif line.startswith("msgid "):
                msgid.append(unquote(line[6:]))
                state = "msgid"
            elif line.startswith("msgstr"):
                msgstr.append(unquote(line[7:]))
                state = "msgstr"
            elif line.startswith('"') and state == "msgid":
                msgid.append(unquote(line))
            elif line.startswith('"') and state == "msgstr":
                msgstr.append(unquote(line))
        e["msgid"] = "".join(msgid)
        e["msgstr"] = "".join(msgstr)
        if e["msgid"]:                      # skip the header (empty msgid)
            entries.append(e)
    return entries


def extract_key(tag: str) -> str:
    """Return the stable key of a .TP tag.

    A code tag (B<...> markup, e.g. B<-b>) yields its inner code ('b'); a prose
    tag (no markup) yields a slug of its reference text, e.g. 'Edit distance'
    -> 'edit-distance', so the key stays stable across locales.
    """
    m = re.search(r"B<([^>]*)>", tag)
    return m.group(1).lstrip("-") if m else slugify(tag)


def assign_paths(entries: list[dict]) -> list[dict]:
    records: list[dict] = []
    section = "preamble"           # current .SH section key (lowercased)
    pending_tp: str | None = None  # the .TP tag key awaiting its description
    para = 0
    th_i = 0

    for e in entries:
        t = e.get("type", "")
        msgid = e.get("msgid", "")
        if t == "TH":
            field = TH_FIELDS[min(th_i, len(TH_FIELDS) - 1)]
            th_i += 1
            records.append(_rec([pos("th", field)], field in TH_LITERAL, msgid))
        elif t == "SH":
            section = re.sub(r"\s+", "_", msgid.lower())
            para = 0
            pending_tp = None
            records.append(_rec([pos("section", section)], False, msgid))
        elif t == "TP":
            pending_tp = extract_key(msgid)
            if not re.search(r"B<", msgid):
                # A prose tag is itself a translatable message, distinct from
                # the description that follows it.  Code tags (B<...>) are
                # structural and never enter the store.
                records.append(_rec(
                    [pos("section", section), pos("entry", pending_tp),
                     pos("tag", "text")],
                    False, msgid))
        elif t == "Plain text":
            if pending_tp is not None:
                path = [pos("section", section), pos("entry", pending_tp)]
                records.append(_rec(path, is_literal_text(msgid), msgid))
                pending_tp = None
            else:
                para += 1
                path = [pos("section", section), pos("paragraph", str(para))]
                records.append(_rec(path, is_literal_text(msgid), msgid))
    return records


def _rec(path: list[dict], literal: bool, message: str) -> dict:
    return {
        "id": {"path": path},
        "isLiteral": literal,
        "locale": REFERENCE_LOCALE,
        "message": message,
        "updated": "",              # filled in main() (change-aware)
        "updatedBy": AUTHOR,
    }


def is_literal_text(message: str) -> bool:
    """True when a Plain text message is a bare hyperlink (URL/email), which is
    language-independent and must be copied, never translated."""
    return bool(re.fullmatch(r"E<\.(?:UR|MT) [^>]*> E<\.(?:UE|ME)>", message))


def check_unique(records: list[dict]) -> None:
    """Fail if two messages share a path (one path must identify one message)."""
    seen: dict[tuple, str] = {}
    for r in records:
        key = path_key(r["id"]["path"])
        if key in seen:
            raise ValueError(
                f"duplicate path {r['id']['path']!r}: collides with an earlier "
                f"message {seen[key]!r}")
        seen[key] = r["message"]


def main() -> None:
    old = json.load(open(STORE, encoding="utf-8")) if os.path.exists(STORE) else None
    old_en = {}
    old_locales = []
    if old:
        for r in old["messages"]:
            if r["locale"] == REFERENCE_LOCALE:
                old_en[path_key(r["id"]["path"])] = r
            else:
                old_locales.append(r)

    entries = parse_po(POT)
    records = assign_paths(entries)
    check_unique(records)

    now = utcnow()
    added = changed = unchanged = 0
    for r in records:
        key = path_key(r["id"]["path"])
        prev = old_en.get(key)
        if prev is None:
            r["updated"] = now
            added += 1
        elif prev["message"] != r["message"]:
            r["updated"] = now
            changed += 1
        else:
            r["updated"] = prev["updated"]
            r["updatedBy"] = prev.get("updatedBy", AUTHOR)
            unchanged += 1

    new_keys = {path_key(r["id"]["path"]) for r in records}
    removed = [old_en[k]["id"]["path"] for k in old_en if k not in new_keys]

    locales = sorted({REFERENCE_LOCALE} | {r["locale"] for r in old_locales})
    doc = {
        "schema": "nabla-l10n",
        "version": 1,
        "referenceLocale": REFERENCE_LOCALE,
        "locales": locales,
        "messages": records + old_locales,
    }
    write_store(doc)

    print(f"en_US: {len(records)} messages "
          f"({added} added, {changed} changed, {unchanged} unchanged, "
          f"{len(removed)} removed)")
    for p in sorted(removed, key=fmt_path):
        print(f"  removed: {fmt_path(p)}")
    if old_locales:
        print(f"preserved {len(old_locales)} records in "
              f"{', '.join(sorted({r['locale'] for r in old_locales}))}")


if __name__ == "__main__":
    main()
