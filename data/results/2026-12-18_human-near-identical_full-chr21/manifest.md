# Human chr21 near-identical — full chromosome

Run date **2026-12-18** · host 15 GB / 8 cores · nabla 1.6.6.  Cited by
`Doc/Papers/Nabla Announcement.md` §4.2 (Myers at full-chromosome near-identical)
and §4.4 (the easy CIGAR).

## Inputs

Derived from `data/chr21.seq` (human chromosome 21, GRCh38, 46,709,983 bp; the
file's single trailing newline is stripped first).

| Strand | Sequence | Length |
|---|---|---|
| reference (s1) | `chr21.seq` with trailing newline removed | 46,709,983 bp |
| query (s2) | s1 with one terminal base deleted | 46,709,982 bp |

The query is a single 1-bp deletion of the reference, so `D = 1`: a
near-identical pair that is not the trivial identical case.

## Commands and captured files

| File | Command | Captures |
|---|---|---|
| `myers.cigar` | `nabla64 -T -Ad -G -X -v s1.seq s2.seq` | the easy CIGAR |
| `myers.stderr` | (same) | `LCS Length = 46,709,982`, Myers duration |
| `myers.time` | `/usr/bin/time -v` wrapper | peak RSS + wall time |

## Headline results

- **LCS length p = 46,709,982**; `D = 1`.
- **CIGAR**: `46709982=1D` — one 46.7 Mbp match run plus the single deletion.
- **Myers** (`-Ad`): peak RSS **3,745,608 KB (3.57 GB)**, wall **7.86 s**
  (6.401 s compute).

Peak RSS matches the paper's 3.57 GB; the wall time (7.86 s) is slightly under
the draft's 8.89 s and was recorded while the 5 Mbp window run was in progress.
