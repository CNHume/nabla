# Bioinformatics Test Data

This directory holds genome-scale FASTA inputs used to exercise nabla's
`-F` (FASTA) path and to benchmark the algorithms.  The large data files are
generated locally and are **not** tracked by git (see `.gitignore`); the small
fixtures under `Test/` and the `makedata.cpp` generator are tracked.

## Sources

Two real, public-domain reference genomes:

| Local file | Sequence | FASTA header | Download |
|---|---|---|---|
| `chr21.fa.gz` | human chromosome 21, GRCh38 (≈ 46.7 Mb) | `>chr21` | <https://hgdownload.soe.ucsc.edu/goldenPath/hg38/chromosomes/chr21.fa.gz> |
| `ecoli_mg1655.fna` | *E. coli* str. K-12 MG1655, complete genome (≈ 4.64 Mb) | `>NC_000913.3 …` | <https://ftp.ncbi.nlm.nih.gov/genomes/all/GCF/000/005/845/GCF_000005845.2_ASM584v2/GCF_000005845.2_ASM584v2_genomic.fna.gz> |
| `external/ptr21_chr21.fa` | chimpanzee chromosome 21, panTro6 (33.2 Mb) | `>chr21` | UCSC API `getData/sequence?genome=panTro6;chrom=chr21;start=0;end=33232379` |
| `external/panTro6ToHg38.over.chain.gz` | chimp→human liftOver chain | — | <https://hgdownload.soe.ucsc.edu/goldenPath/panTro6/liftOver/panTro6ToHg38.over.chain.gz> |

If a URL moves, the accessions (`chr21` / `NC_000913.3`) are the authoritative
identifiers for locating the same sequence.

## Human-vs-chimp comparison

The paper's cross-species demonstration compares a 100 Kbp orthologous window of
human chr21 against chimp chr21 — in panTro6 the ortholog of human chr21 is
chimp *chr21* (the assembly numbers chromosomes to match human orthology).  The
window is committed as a small fixture:

| Fixture | Contents | Derivation |
|---|---|---|
| `fixtures/chr21_human_chimp_100kb.fna` | hg38 `chr21:34,450,001-34,550,000` ↔ panTro6 `chr21:21,027,455-21,127,206` | block-walking liftOver through `panTro6ToHg38.over.chain.gz` |

The window is single-copy euchromatin, ~1.4–2.6% divergent, with no
segmental-duplication breakpoints; its two FASTA records are the liftOver images
of the human coordinates above.  Full chromosomes are not committed — regenerate
them from the Sources table.

## Results

Run outputs that the paper cites are tracked under `results/`.  A folder is
named `<YYYY-MM-DD>_<comparison>_<scale>` so its content reads from the name;
each folder carries a `manifest.md` recording the exact inputs, command, and
headline numbers.  Outputs stay uncompressed unless they exceed ~100 KB, in
which case they are gzipped.

| Folder | Inputs | Command | Headline |
|---|---|---|---|
| `results/2026-12-18_human-vs-chimp_100kb-window/` | `fixtures/chr21_human_chimp_100kb.fna` (hg38 `chr21:34,450,001-34,550,000` ↔ panTro6 `chr21:21,027,455-21,127,206`) | `-As/-At/-Aa -G -X` | p = 98,282, D = 3,188; RickSpace 25.2 MB, RickTime 806 MB |
| `results/2026-12-18_human-vs-chimp_5mbp-window/` | hg38 `chr21:32,000,000-37,000,000` ↔ panTro6 `chr21:18,572,214-23,564,914` | `-As -X` (trace) and `-Ad -l` (find) | D = 235,524; RickSpace 1.13 GB, wall 2:32:35 |
| `results/2026-12-18_human-near-identical_full-chr21/` | `chr21.seq` vs itself minus one terminal base (D = 1) | `-Ad -G -X` | p = 46,709,982; 3.57 GB; CIGAR `46709982=1D` |
| `results/2026-12-18_human-assembly-gaps_110kb-window/` | hg38 `chr21:5,136,246-5,246,246` vs derived variants (gap-shifted / SNP / inversion) | `-l` ± `-R N` | D 50,000→0 (gap-shift), 10 (SNP), 7,182 (inversion) |
| `results/2026-12-20_human-vs-chimp_anchored-full-chr21/` | full chr21 (panTro6 chimp ↔ hg38 human), `external/chr21_panTro6ToHg38.chain` (713 chains) | `-F -l -i -c` | D = 15,513,832; 3:08; 204 MB (vs. ~22-day direct RickSpace) |

The `D` figures are derived from the reported LCS length `p` via
`D = m + n − 2p`; `m` and `n` are the two record lengths.

## Generating the derived files

`makedata.cpp` extracts a sequence from a FASTA (or plain) file and applies
reproducible (seeded) random substitutions:

```
g++ -std=c++20 -O2 -Wall -Wextra makedata.cpp -o makedata
./makedata ecoli_mg1655.fna ecoli_mg1655 100 1000 10000 999permil
```

This writes `ecoli_mg1655.seq` — the extracted sequence as a header-free plain
`.seq` (one line, uppercased) — and `ecoli_mg1655_variants.fna`, a multi-record
FASTA file: an unmutated `0` record followed by one record per argument.  Each
argument is a substitution count `K`, or a `Npermil` rate (N per mille identity,
e.g. `999permil` ≈ 99.9% identity).  Count records are named by their K; a
permil record is named by its rate.  Each mutant applies K distinct
substitutions — each changed to a *different* symbol drawn from the sequence's
own alphabet — and its defline records the source and the mutation parameters
(the substitution count and the xorshift32 seed).  The generator is reseeded
with the same fixed value for each argument, so every record is reproducible on
its own, a given input reproduces identical mutants on any platform, and each
larger K nests over the smaller K values.

## Naming convention

A `.seq` file is a header-free plain sequence; a `.fna` file is FASTA — a `>`
defline followed by the one-line sequence.  Files follow
`<name>[_<prefix>][_<mutant>]` with the matching extension:

- `<name>.seq` — the extracted sequence (one line, no defline).
- `<name>_16M.seq`, `_4M.seq`, `_100K.seq` — the first 16M / 4M / 100K symbols
  (a truncation of the `.seq`).
- `<name>_variants.fna` — the unmutated `0` record, one record per substitution
  count, and a `999permil` record (≈ 99.9% identity, about one symbol in 1,000
  changed), each defline recording the source and the mutation parameters.

`makedata.cpp` produces the base `.seq` and the `_variants.fna` file directly;
the prefix truncations are further simple steps over the base files.

## Example

```
nabla -As -C -F -q =100 ecoli_mg1655.seq ecoli_mg1655_variants.fna
```
