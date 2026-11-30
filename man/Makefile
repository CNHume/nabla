# Makefile for the nabla manual page and its translations.
#
# nabla.1 (hand-authored roff) is the single source of truth and is never
# modified.  po4a.cfg drives po4a: it extracts po/nabla.pot and, for each
# po/<lang>.po, regenerates <lang>/nabla.1.  groff renders nabla.1 straight to
# PDF and HTML, so those artifacts preserve the hand-tuned roff style.
# SOURCE_DATE_EPOCH pins the PDF/HTML timestamps for byte-reproducible builds.
#
#   make pot               update po/nabla.pot only              [po4a]
#   make new-po LANG=de    start a translation: po/de.po         [po4a]
#   make translate         update po/nabla.pot, every po/*.po,
#                          and <lang>/nabla.1                    [po4a]
#   make pdf               render nabla.pdf  (groff -Tpdf  -man)
#   make html              render nabla.html (groff -Thtml -man)
#   make view [LANG=de]    render a page to the terminal (groff -K utf8 -Tutf8 | pager)
#   make all               pdf + html (groff only)
#   make check             regenerate and fail if a committed artifact drifts
#                                                                 [po4a]
#   make clean             remove generated artifacts (keep nabla.1, po4a.cfg, po/)
#
# Rendering the English page needs only groff; po4a is required solely by the
# translation targets (pot, new-po, translate) and by check.  When po4a is not
# installed, those targets fail with an install hint instead of "command not
# found".  Requires groff, and po4a (Debian/Ubuntu: sudo apt install po4a) plus
# gettext (msginit) for the translation targets.  A translation is registered
# simply by adding po/<lang>.po.

PO4A    ?= po4a
MSGINIT ?= msginit
GROFF   ?= groff
PAGER   ?= less -R

CFG    := po4a.cfg
SOURCE := nabla.1
PO     := $(sort $(wildcard po/*.po))
LANGS  := $(PO:po/%.po=%)
TRANS  := $(addsuffix /nabla.1,$(LANGS))

# Detect whether po4a is available so the translation targets can report a
# clear error rather than a bare "command not found".
PO4A_BIN := $(shell command -v $(PO4A) 2>/dev/null)

# Pin generated PDF/HTML timestamps to the last commit touching nabla.1, so
# regeneration is byte-identical (reproducible-builds convention).  Edit and
# commit nabla.1 first, then `make pdf html` and commit the regenerated files.
SOURCE_DATE_EPOCH ?= $(shell git log -1 --format=%ct -- $(SOURCE) 2>/dev/null || printf 0)
export SOURCE_DATE_EPOCH

.PHONY: all pot new-po translate pdf html view check clean

all: pdf html

ifeq ($(PO4A_BIN),)

pot new-po translate:
	@echo "error: po4a is not installed, which is required for translations." >&2
	@echo "Install it first:  sudo apt install po4a" >&2
	@exit 1

else

pot:
	$(PO4A) --no-translations $(CFG)

new-po: pot
	$(MSGINIT) --no-translator -i po/nabla.pot -l $(LANG) -o po/$(LANG).po

translate:
	$(PO4A) $(CFG)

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

# Byte-check only the deterministic artifacts.  The .pot and .po files carry
# wall-clock POT-Creation-Date / PO-Revision-Date headers, so they are
# intentionally excluded (po4a refreshes them leniently).
check: translate pdf html
	@test -z "$$(git status --porcelain -- $(SOURCE) nabla.pdf nabla.html $(TRANS))"

clean:
	rm -f nabla.pdf nabla.html $(TRANS)
