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
| query (s2, chimp) | panTro6 `chr21:18,572,214-23,564,914` | 4,992,700 bp |

## Commands and captured files

| File | Command | Captures |
|---|---|---|
| `myers-findlength.stderr` | `nabla64 -T -Ad -l -v s1.seq s2.seq` | `LCS Length = 4,878,588`, Myers duration |
| `myers-findlength.time` | `/usr/bin/time -v` wrapper | peak RSS + wall time |

The full reconstruction (`nabla64 -T -As -X s1.seq s2.seq`) CIGAR text is
intentionally **not** preserved — it would exceed the 100 KB threshold for
stored outputs and is not cited — so only its timing and peak-RSS were captured.

## Headline results

- **LCS length p = 4,878,588**; edit distance
  `D = m + n − 2p = 5,000,000 + 4,992,700 − 2·4,878,588 = 235,524` (2.4%
  divergent), measured by the Myers length-only find.
- **Length-only find** (Myers `-Ad -l`): peak RSS **35,492 KB (34.7 MB)**, wall
  **3:39.98**.
- **Full reconstruction** (RickSpace `-As -X`): peak RSS **1,186,264 KB
  (1.13 GB)**, wall **2:32:35** (2 h 32 min 35 s).
