# Makefile for the nabla manual page and its translations.
#
# nabla.1 (hand-authored roff) is the single source of truth and is never
# modified.  po4a.cfg drives po4a: it extracts po/nabla.pot and, for each
# po/<lang>.po, regenerates <lang>/nabla.1.  groff renders nabla.1 straight to
# PDF and HTML, so those artifacts preserve the hand-tuned roff style.
# SOURCE_DATE_EPOCH pins the PDF/HTML timestamps for byte-reproducible builds.
#
#   make pot               update po/nabla.pot only
#   make new-po LANG=de    start a translation: po/de.po from po/nabla.pot
#   make translate         update po/nabla.pot, every po/*.po, and <lang>/nabla.1
#   make pdf               render nabla.pdf  (groff -Tpdf  -man)
#   make html              render nabla.html (groff -Thtml -man)
#   make all               translate + pdf + html
#   make check             regenerate and fail if a committed artifact drifts
#   make clean             remove generated artifacts (keep nabla.1, po4a.cfg, po/)
#
# Requires po4a (Debian/Ubuntu: sudo apt install po4a), gettext (msginit), and
# groff.  A translation is registered simply by adding po/<lang>.po.

PO4A    ?= po4a
MSGINIT ?= msginit
GROFF   ?= groff

CFG    := po4a.cfg
SOURCE := nabla.1
PO     := $(sort $(wildcard po/*.po))
LANGS  := $(PO:po/%.po=%)
TRANS  := $(addsuffix /nabla.1,$(LANGS))

# Pin generated PDF/HTML timestamps to the last commit touching nabla.1, so
# regeneration is byte-identical (reproducible-builds convention).  Edit and
# commit nabla.1 first, then `make pdf html` and commit the regenerated files.
SOURCE_DATE_EPOCH ?= $(shell git log -1 --format=%ct -- $(SOURCE) 2>/dev/null || printf 0)
export SOURCE_DATE_EPOCH

.PHONY: all pot new-po translate pdf html check clean

all: translate pdf html

pot:
	$(PO4A) --no-translations $(CFG)

new-po: pot
	$(MSGINIT) --no-translator -i po/nabla.pot -l $(LANG) -o po/$(LANG).po

translate:
	$(PO4A) $(CFG)

pdf: nabla.pdf
nabla.pdf: $(SOURCE)
	$(GROFF) -Tpdf -man $(SOURCE) > $@

html: nabla.html
nabla.html: $(SOURCE)
	$(GROFF) -Thtml -man $(SOURCE) > $@

# Byte-check only the deterministic artifacts.  The .pot and .po files carry
# wall-clock POT-Creation-Date / PO-Revision-Date headers, so they are
# intentionally excluded (po4a refreshes them leniently).
check:
	$(MAKE) all
	@test -z "$$(git status --porcelain -- $(SOURCE) nabla.pdf nabla.html $(TRANS))"

clean:
	rm -f nabla.pdf nabla.html $(TRANS)
