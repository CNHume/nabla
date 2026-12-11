# Announcement — nabla paper

Working manuscript: **nabla: automatic algorithm selection for the longest
common subsequence problem at genomic scale**.  Target venues under
consideration: *Bioinformatics Advances*, *GigaScience*, or *WABI*.

## Layout — upstream inputs vs. generated payload

Only hand-authored sources belong in version control as "inputs"; everything a
tool can reproduce is "payload", committed so the paper is readable without a
TeX install.

| Kind | Files | How to reproduce |
|---|---|---|
| Authored (upstream) | `main.tex`, `preamble.sty`, `references.bib`, `Benchmark Plan.md`, `figures/generate_figures.py` | edited by hand |
| Generated (payload) | `figures/fig_*.tex`, `Announcement.pdf` | see commands below |
| Environment (not in git) | `.texlive/` (TinyTeX) at repo root | `git log` records the install |

The upstream inputs *for the figures* are the two example strings in
`figures/generate_figures.py`; the `fig_*.tex` files are derived from them.

## Regenerate the figures

```sh
python3 figures/generate_figures.py
```

Switch the running example by editing `A`/`B` at the top of the script.

## Build the PDF

Requires the TinyTeX install described below (or any TeX Live with `pgf`).

```sh
PATH="$PWD/../../../.texlive/bin/x86_64-linux:$PATH" latexmk -pdf -jobname=Announcement -interaction=nonstopmode main.tex
```

The surfaced output is `Announcement.pdf` (alongside this README).

## Toolchain (recorded here for reproducibility; see `git log` for the pin)

TinyTeX-1 is installed to `.texlive/` at the repo root (gitignored), because this
container has no `sudo` and `$HOME` is read-only:

```sh
wget -qO /tmp/TinyTeX-1.tar.xz \
  https://github.com/rstudio/tinytex-releases/releases/download/daily/TinyTeX-1-linux-x86_64.tar.xz
mkdir -p .texlive && tar -xf /tmp/TinyTeX-1.tar.xz -C .texlive --strip-components=1
"$PWD/.texlive/bin/x86_64-linux/tlmgr" install \
  booktabs mathtools pgf hyperref microtype lm amsfonts latexmk
```

The package list is the exact closure this manuscript needs; full TeX Live is
unnecessary.
