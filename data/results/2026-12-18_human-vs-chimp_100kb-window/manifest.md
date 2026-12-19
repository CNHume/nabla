# Human-vs-chimp chr21 — 100 Kbp clean window

Run date **2026-12-18** · host 15 GB / 8 cores · nabla 1.6.6.  Cited by
`Doc/Papers/Nabla Announcement.md` §4.2 (dispatch), §4.3 (RickTime vs RickSpace),
§4.4 (hard CIGAR).

## Inputs

Source fixture (tracked): `data/fixtures/chr21_human_chimp_100kb.fna`.

| Strand | FASTA defline | Coordinates | Length |
|---|---|---|---|
| reference (s1, human) | `>hg38 chr21:34450001-34550000` | hg38 `chr21:34,450,001-34,550,000` | 100,000 bp |
| query (s2, chimp) | `>panTro6 chr21:21027455-21127206` | panTro6 `chr21:21,027,455-21,127,206` | 99,752 bp |

The two records are the block-walking liftOver images of the human coordinates
(derivation in `data/README.md` → Human-vs-chimp comparison).  Each record was
extracted to header-free plain text with **no trailing newline** before running.

## Commands and captured files

`h.seq` and `c.seq` denote those two extracted sequences.

| File | Command | Captures |
|---|---|---|
| `rickspace.cigar` | `nabla64 -T -As -G -X -v h.seq c.seq` | the hard CIGAR |
| `rickspace.stderr` | (same) | `LCS Length = 98,282`, RickSpace duration |
| `rickspace.time` | `/usr/bin/time -v` wrapper | peak RSS + wall time |
| `ricktime.stderr` | `nabla64 -T -At -G -X -v h.seq c.seq` | `LCS Length = 98,282`, RickTime duration |
| `ricktime.time` | `/usr/bin/time -v` wrapper | peak RSS + wall time |
| `auto-dispatch.stderr` | `nabla64 -T -Aa -G -X -v h.seq c.seq` | dispatch decision |
| `cigar-300bp.txt` | `nabla64 -T -As -G -X h[:300] c[:300]` | 300 bp CIGAR sample |

## Headline results

- **LCS length p = 98,282**; edit distance
  `D = m + n − 2p = 100,000 + 99,752 − 2·98,282 = 3,188`.
- **Dispatch** (`-Aa`): 2,531,797,080 matches → dense → **RickSpace**.
- **RickSpace** (`-As`): peak RSS **25,752 KB (25.2 MB)**, wall **1.54 s**.
- **RickTime** (`-At`): peak RSS **825,340 KB (806 MB)**, wall **1.93 s**.
- The 300 bp CIGAR (`cigar-300bp.txt`) parses to `=` + `D` = `=` + `I` = 300:
  294 matches, 6 deletions, 6 insertions.

The wall-clock figures were recorded while the 5 Mbp window run (same host,
`2026-12-18_human-vs-chimp_5mbp-window/`) was in progress; memory is
load-independent, timing is not.
