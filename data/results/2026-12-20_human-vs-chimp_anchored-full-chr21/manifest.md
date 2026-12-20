# Human-vs-chimp chr21 — full chromosome, anchored on the liftOver chain

Run date **2026-12-20** · host 16 GB / 8 cores · nabla 1.6.6.  This is the
in-tool `-c` (chain) counterpart of the paper's §4.5 "full potential": the same
full-chr21 pair that RickSpace reaches only at ~22 days now completes in ~3 min
by anchoring on the panTro6→hg38 liftOver chain.

## Inputs

Regenerate from `data/README.md` → Sources (all external, not tracked):

| Role | File | Length |
|---|---|---|
| reference (s1, chimp) = chain target | `data/external/ptr21_chr21.fa` | 33,232,379 bp |
| query (s2, human) = chain query | `data/external/chr21_hg38.fa` (gunzipped `chr21.fa.gz`) | 46,709,983 bp |
| chain (t=panTro6, q=hg38) | `data/external/chr21_panTro6ToHg38.chain` | 713 chains / 55,748 blocks |

`chr21_panTro6ToHg38.chain` is `panTro6ToHg38.over.chain.gz` filtered to
`tName == chr21 && qName == chr21`.  The chain's target is panTro6 (chimp), so
the chimp FASTA is file1.  Both FASTA files are soft-masked (lowercase repeats),
so `-i` (ignore case) folds case; the blocks are compared position-by-position
(an ungapped chain block may still hold substitutions).

## Command

```
nabla64 -F -l -i -v -c chr21_panTro6ToHg38.chain ptr21_chr21.fa chr21_hg38.fa
```

`-F` FASTA · `-l` length only · `-i` ignore case · `-v` verbose · `-c` chain.

## Headline results

- **Anchored**: 713 chains, 32.4 Mbp aligned; 18,393 bp chimp / 12,906,917 bp
  human uncovered (treated as non-homologous).
- **LCS length p = 32,214,265**; edit distance
  `D = m + n − 2p = 33,232,379 + 46,709,983 − 2·32,214,265 = 15,513,832`.
- **Wall 3:08.3 · peak RSS 208,836 KB (204 MB)** — vs. the ~22-day direct
  RickSpace estimate, a ~10,000× wall-clock reduction.
- Within-block substitutions (475,958, 1.47% of aligned bases) are counted as
  differences; the paper's 16.2 M prototype figure is ~0.69 M higher because it
  anchored only the single dominant chain (713 vs. 1).
