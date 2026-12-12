#!/usr/bin/env python3
"""Shared helpers for the nabla Localizer tools.

One path identifies one message: each position carries a type and a name, and
the whole path is the cross-reference that ties the same message to the same
record in every locale.  path_key() is the canonical (order-free) form used to
align locales and enforce uniqueness; the roff, not the path order, supplies
the reading order.
"""

from __future__ import annotations

import json
import os
import re
from datetime import datetime, timezone

STORE = "man/l10n/messages.json"
REFERENCE_LOCALE = "en_US"
AUTHOR = "cnhume"


def slugify(s: str) -> str:
    """Lowercase and reduce non-alphanumerics to single hyphens."""
    return re.sub(r"[^a-z0-9]+", "-", s.lower()).strip("-")


def pos(type: str, name: str) -> dict:
    """Build one path position (each position needs a type and a name)."""
    return {"type": type, "name": name}


def path_key(path: list[dict]) -> tuple:
    """Canonical, order-free key for a path."""
    return tuple((p["type"], p["name"]) for p in path)


def fmt_path(path: list[dict]) -> str:
    """Human-readable path, e.g. options/entry/B."""
    return "/".join(f"{p['type']}:{p['name']}" for p in path)


def utcnow() -> str:
    return datetime.now(timezone.utc).isoformat()


def parse_ts(s: str) -> datetime:
    """Parse an ISO-8601 timestamp (with offset) into an aware datetime."""
    return datetime.fromisoformat(s)


def write_store(doc: dict) -> None:
    """Write the store canonically (sorted-less JSON, one record per field,
    trailing newline) so every tool produces byte-identical output."""
    os.makedirs(os.path.dirname(STORE), exist_ok=True)
    with open(STORE, "w", encoding="utf-8") as f:
        json.dump(doc, f, ensure_ascii=False, indent=2)
        f.write("\n")
