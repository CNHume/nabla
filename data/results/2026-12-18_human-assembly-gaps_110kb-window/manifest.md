# Human chr21 assembly-gaps — 110 Kbp window

Run date **2026-12-18** · host 16 GB / 8 cores · nabla 1.6.6.  Cited by
`Doc/Papers/Nabla Announcement.md` §4.1 and §4.4 (`-R N` condenses gap length
to gap presence).

## Inputs

Reference: hg38 `chr21:5,136,246-5,246,246` (0-based half-open), **110,000 bp** —
a window around the first 50 Kbp assembly gap: a 30 Kbp non-`N` flank, the
50 Kbp `N`-run `chr21:5,166,246-5,216,246`, then a 30 Kbp non-`N` flank.

Three variants, each derived in-memory from `data/chr21.seq` (Sources in
`data/README.md`) and **not** committed:

| Variant | Construction | Length |
|---|---|---|
| gap-shifted | the 50 Kbp gap doubled to 100 Kbp; non-`N` sequence unchanged | 160,000 bp |
| SNP-only | 5 substitutions at non-`N` positions (Python `random`, seed 42; positions 1,639 / 7,296 / 18,024 / 91,905 / 98,598) | 110,000 bp |
| inversion | positions 0–10,000 (the non-`N` left flank) reversed | 110,000 bp |

## Command

```
nabla64 -T -l [-R N] ref.seq variant.seq
```

`-R N` (the condense-runs switch) collapses every `N`-run to a single `N`
before comparison, so gap *length* becomes gap *presence*.

## Headline results (`D = m + n − 2p`)

Raw capture in `results.txt`.

| variant | plain LCS | plain `D` | `-R N` LCS | `-R N` `D` |
|---|---|---|---|---|
| gap-shifted | 110,000 | **50,000** | 60,001 | **0** |
| SNP-only | 109,995 | **10** | 59,996 | **10** |
| inversion | 106,409 | **7,182** | 56,410 | **7,182** |

`-R N` collapses the gap-shifted pair's length change (50,000 → 0) while the
real differences — 5 SNPs (10) and the 10 Kbp reversal (7,182) — are unchanged.
