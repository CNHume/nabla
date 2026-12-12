# Makefile for the nabla manual page and its localizations.
#
# nabla.1 (hand-authored roff) is the single source of truth and is never
# modified.  po4a.cfg drives po4a to extract po/nabla.pot (the message template
# the Localizer reads); the Localizer (../man/l10n) then assigns structural
# paths to those messages, stores every locale's translation in
# l10n/messages.json, and regenerates <lang>/nabla.1 from that store.  groff
# renders nabla.1 straight to PDF and HTML, so those artifacts preserve the
# hand-tuned roff style.  SOURCE_DATE_EPOCH pins the PDF/HTML timestamps for
# byte-reproducible builds.
#
#   make pot               update po/nabla.pot only              [po4a]
#   make pdf               render nabla.pdf  (groff -Tpdf  -man)
#   make html              render nabla.html (groff -Thtml -man)
#   make view [LANG=de]    render a page to the terminal (groff -K utf8 -Tutf8 | pager)
#   make all               pdf + html (groff only)
#   make check             regenerate and fail if a committed artifact drifts
#   make clean             remove generated artifacts (keep nabla.1, po4a.cfg, po/)
#
# The legacy gettext .po files are gone: translations live in the Localizer
# store (l10n/messages.json), so `make pot` (po4a) extracts only the template.
# groff renders the English page; po4a is required solely by `make pot` (and
# `check`), and python3 is required by the Localizer targets.

PO4A    ?= po4a
GROFF   ?= groff
PAGER   ?= less -R

CFG    := po4a.cfg
SOURCE := nabla.1

# Detect whether po4a is available so the pot target can report a clear error
# rather than a bare "command not found".
PO4A_BIN := $(shell command -v $(PO4A) 2>/dev/null)

# Pin generated PDF/HTML timestamps to the last commit touching nabla.1, so
# regeneration is byte-identical (reproducible-builds convention).  Edit and
# commit nabla.1 first, then `make pdf html` and commit the regenerated files.
SOURCE_DATE_EPOCH ?= $(shell git log -1 --format=%ct -- $(SOURCE) 2>/dev/null || printf 0)
export SOURCE_DATE_EPOCH

.PHONY: all pot pdf html view check clean

all: pdf html

ifeq ($(PO4A_BIN),)

pot:
	@echo "error: po4a is not installed, which is required for translations." >&2
	@echo "Install it first:  sudo apt install po4a" >&2
	@exit 1

else

pot:
	$(PO4A) --no-translations $(CFG)

endif

pdf: nabla.pdf
nabla.pdf: $(SOURCE)
	$(GROFF) -Tpdf -man $(SOURCE) > $@

html: nabla.html
nabla.html: $(SOURCE)
	$(GROFF) -Thtml -man $(SOURCE) > $@

# Render a page to the terminal.  `LANG` must be passed on the command line
# (e.g. `make view LANG=de`); the shell's exported LANG is ignored, so a bare
# `make view` shows the English source.  The pager runs under C.UTF-8 so that
# non-ASCII text renders correctly even when the shell locale is not UTF-8.
view:
	@if [ "$(origin LANG)" = "command line" ] && [ "$(LANG)" != "en" ]; then \
		page="$(LANG)/nabla.1"; \
	else \
		page="$(SOURCE)"; \
	fi; \
	if [ ! -f "$$page" ]; then echo "view: no such page: $$page" >&2; exit 1; fi; \
	$(GROFF) -K utf8 -man -Tutf8 "$$page" | LC_ALL=C.UTF-8 $(PAGER)

# Byte-check only the deterministic artifacts.  po/nabla.pot carries a
# wall-clock POT-Creation-Date header, so it is intentionally excluded; the
# Localizer (l10n/check.py) regenerates the store and every localized page and
# fails if any drifts.
check: pot pdf html
	@cd .. && python3 man/l10n/check.py
	@test -z "$$(git status --porcelain -- $(SOURCE) nabla.pdf nabla.html)"

clean:
	rm -f nabla.pdf nabla.html
