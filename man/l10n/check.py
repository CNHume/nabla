#!/usr/bin/env python3
"""Verify the Localizer has no drift (invoked by `make check`).

Regenerates the en_US reference (extract.py) and every localized page
(generate.py) from the store, then fails if the store or any page differs from
what is committed.  The legacy man/po/*.po files are no longer the source of
truth and are not checked here.
"""

from __future__ import annotations

import json
import subprocess
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent      # man/l10n
ROOT = HERE.parent.parent                    # repository root
STORE = HERE / "messages.json"


def main() -> None:
    subprocess.run([sys.executable, str(HERE / "extract.py")],
                   cwd=ROOT, check=True)
    doc = json.load(open(STORE, encoding="utf-8"))
    locales = sorted({r["locale"] for r in doc["messages"]
                      if r["locale"] != doc["referenceLocale"]})
    for loc in locales:
        subprocess.run([sys.executable, str(HERE / "generate.py"), loc],
                       cwd=ROOT, check=True)
    tracked = ["man/l10n/messages.json"] + [f"man/{loc}/nabla.1" for loc in locales]
    out = subprocess.run(["git", "status", "--porcelain", "--", *tracked],
                         cwd=ROOT, capture_output=True, text=True)
    if out.stdout.strip():
        print("Localizer drift:", out.stdout, file=sys.stderr)
        sys.exit(1)
    print(f"Localizer clean: {len(locales)} locales, no drift")


if __name__ == "__main__":
    main()
