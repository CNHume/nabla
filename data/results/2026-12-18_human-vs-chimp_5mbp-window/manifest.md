# Human-vs-chimp chr21 — 5 Mbp window

Run date **2026-12-18** · host 15 GB / 8 cores · nabla 1.6.6.  Cited by
`Doc/Papers/Nabla Announcement.md` §4.2 and §4.5 ("full potential" — RickSpace
holds linear space where RickTime's recording would exhaust RAM).

## Inputs

Derived by block-walking liftOver through `panTro6ToHg38.over.chain.gz`
(derivation in `data/README.md` → Sources).

| Strand | Coordinates | Length |
|---|---|---|
| reference (s1, human) | hg38 `chr21:32,000,000-37,000,000` | 5,000,000 bp |
| query (s2, chimp) | panTro6 `chr21:18,572,214-23,564,914` | ~4,992,700 bp |

## Command

```
nabla64 -T -As -X s1.seq s2.seq
```

The CIGAR text is intentionally **not** preserved (it would exceed the 100 KB
threshold for stored outputs and is not cited); only the timing and peak-RSS are
captured via `/usr/bin/time -v`.

## Headline results

- **RickSpace** (`-As -X`, full reconstruction): peak RSS **1,186,264 KB
  (1.13 GB)**, wall **2:32:35** (2 h 32 min 35 s).

The LCS length was not printed by this run (no `-v`), so `D` is not reported
here; the paper's §4.2 carries the ~100 K estimate from the window's ~1.3–4.4%
divergence.
