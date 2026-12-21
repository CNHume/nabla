# LCS Performance

This file shows how `-Aa` (Automatic) moves between the four LCS engines as
the input crosses each boundary condition.  Every table lists the engines plus
`-Aa`, so the reader can see that `-Aa` tracks the winner without any user
intervention.

Notation: `D` = edit distance, `r` = match count (matched position pairs),
`η = r/(mn)` = match density (matching efficiency, in `[0,1]`), `s` = alphabet
size (distinct symbols), `p` = LCS length.  Cells are `wall-time · peak-RSS`;
the `-Aa` cell also names the engine it selected in brackets.  `TIMEOUT` =
exceeded the timeout; `abort` = the engine bailed out on its own budget.

The dispatch is documented in `LCS Algorithm Selection.md`.  In one line it is a
Myers probe against a per-phase threshold, then a sparse/dense split on `r`:

```
findLength (length-only, -l)               findTrace (reconstruction)
  D ≤ 500,000            → Myers             D ≤ 2,000             → Myers
  else r ≤ 100·min(m,n)  → Hunt-Szymanski    else r ≤ 100·min(m,n) → Hunt-Szymanski
  else dense             → RickTime          else dense             → RickSpace
```

A length-only compare tolerates far more divergence than a reconstruction does,
because Myers' `O(D²)` history is only materialized when the trace is wanted —
hence the 500,000 vs 2,000 threshold split.  An explicit `-As` or `-At` with
`-l` **defers** to the findLength dispatch: the Rick engines' own length-only
pass is superseded by Myers (dense) and Hunt–Szymanski (sparse), so `-As -l`
and `-At -l` measure the dispatch, not the Rick engine.  The two Rick engines
are therefore compared in the reconstruction phase; their length-only pass
survives only as the dense `D > 500,000` fallback.

---

## Results

The boundary tables below measure the four engines plus `-Aa` on 50 Kbp test
inputs.  Each cell packs two numbers, and each engine has a memory *signature*
worth reading for.

**What a cell means.**  A cell is `wall-time · peak-RSS`.  The *wall-time* is
elapsed clock seconds for that single run; it is host-sensitive, so small deltas
are noise (RickSpace's flat memory is the reproducibility check that a run is
clean).  The *peak-RSS* is the maximum resident set size — the high-water mark
of physical RAM the process touched, as reported by `/usr/bin/time -v` — and it
is the number that predicts whether a run will exhaust RAM and be OOM-killed.
The `[engine]` tag on the `-Aa` cell names the engine the dispatcher chose.

**What the memory number means — four signatures.**  The memory column is four
curves, one per engine, and each curve *is* that algorithm's asymptotic
footprint:

| engine | memory scales with | why |
|---|---|---|
| Myers | `O(D²)` reconstructing, `O(D)` length-only | stores the edit history to trace back; length-only keeps only the frontier |
| Hunt–Szymanski | `O(r)` | materializes the match lists |
| RickSpace | `O(ns)` | input + symbol ids + occurrence index; nothing depends on `D` |
| RickTime | `O(ns + d)` | RickSpace's tables plus the recorded dominant matches |

Concretely, in the reconstruction table below, Myers grows 11 MB → 2.4 GB as `D`
climbs (its `O(D²)` history), RickSpace stays 11 MB throughout, and RickTime
grows 68 MB → 1.1 GB (its recorded dominant matches grow with `D`).  Reading a
row is reading each engine's signature; reading a column is reading how that
signature responds to the boundary.

---

### Boundary 1 — divergence (`D`)

The setup: take DNA (alphabet `s = 4`) and mutate it at escalating rates (1% →
40%).  Higher edit rate → larger edit distance `D`; the point is to watch `-Aa`
leave Myers as `D` crosses the threshold.  DNA is dense — `r ≈ n²/4 ≈ 626M` at
*every* edit rate — so Hunt–Szymanski is ineligible throughout (125× its sparse
threshold); run anyway, it needs ~26–30 s where the winner needs milliseconds.

#### Reconstruction (findTrace)

| rate | D | Myers `-Ad` | H-S `-Am` | RickSpace `-As` | RickTime `-At` | Auto `-Aa` |
|---|---|---|---|---|---|---|
| 1% | 851 | **0.01s** · 11MB | 26s · 102MB | 0.17s · 11MB | 0.10s · 68MB | **0.01s** · 11MB [Myers] |
| 5% | 3,695 | 0.06s · 60MB | 27s · 390MB | **0.65s** · 11MB | 0.69s · 240MB | **0.67s** · 11MB [RickSpace] |
| 10% | 7,557 | 0.32s · 226MB | 28s · 774MB | **1.40s** · 11MB | 1.44s · 449MB | **1.31s** · 11MB [RickSpace] |
| 20% | 14,712 | 1.29s · 834MB | 29s · 1.5GB | **2.64s** · 11MB | 3.31s · 761MB | **2.71s** · 11MB [RickSpace] |
| 40% | 25,373 | 4.21s · 2.4GB | 30s · 1.5GB | **5.08s** · 10MB | 7.35s · 1.1GB | **4.90s** · 10MB [RickSpace] |

The hand-off is at the `D = 2000` probe: at 1% (`D = 851`) `-Aa` picks Myers
instantly; from 5% up it stays on RickSpace, whose 11 MB is flat across the
whole range.  Myers, left to itself, balloons to 2.4 GB by 40% as its `O(D²)`
history grows; RickTime's `O(d log d)` dominant-match recording reaches 1.1 GB
and is slower than RickSpace's linear-space divide-and-conquer, which is why
`-Aa` routes reconstruction to RickSpace.  Hunt–Szymanski completes in 26–30 s
(`O((r+n) log n)` over `r ≈ 626M`), 25–500× slower than the winner, and its
memory climbs 102 MB → 1.5 GB as divergence scatters the matches it keeps — so
`-Aa` never picks it here.

#### Length-only (findLength)

Myers wins every row at this scale: the length-only threshold is `D = 500,000`,
and 50 Kbp caps `D` near 50,000 even when fully divergent, so the dispatch never
reaches RickTime.  `-As -l` and `-At -l` defer to the dispatch, so the measured
table collapses onto Myers (Hunt–Szymanski still needs ~26 s, flat 5 MB, over the
same `r ≈ 626M`):

| rate | D | `-Ad` | `-Am` | `-As -l` | `-At -l` | `-Aa` |
|---|---|---|---|---|---|---|
| 1% | 851 | **0.00s** · 5MB | 26s · 6MB | 0.00s · 5MB | 0.00s · 5MB | **0.00s** · 5MB [Myers] |
| 40% | 25,373 | 2.58s · 5MB | 27s · 5MB | 2.57s · 5MB | 2.64s · 5MB | **2.53s** · 5MB [Myers] |

RickTime's findLength is the dense `D > 500,000` fallback — reachable only at
longer inputs (roughly 1 Mbp at 40% edit) — and is discussed under
"Genome-scale memory" below.  The same input therefore picks a different engine
by phase: **Myers for findLength, RickSpace for findTrace**.

---

### Boundary 2 — match count (`r`)

The setup: fix divergence at 40% (so Myers is already out at `D ≈ 25–32 K >
2,000`), then grow the alphabet `s` from 4 to 10,000.  Larger alphabet → fewer
matches `r` (`r ≈ n²/s`), and the hand-off is at `r = 100·min(m,n) = 5M`: dense
(`s ≤ 100`) keeps `-Aa` on RickSpace, sparse (`s ≥ 1000`) moves it to
Hunt–Szymanski.  (The `r` split is only reached once Myers bails at `D > 2,000`,
so this boundary lives in the reconstruction phase; in the length-only phase
Myers absorbs it up to `D = 500,000`.)

| `s` | r | Myers `-Ad` | H-S `-Am` | RickSpace `-As` | RickTime `-At` | Auto `-Aa` |
|---|---|---|---|---|---|---|
| 4 | 624M | 4.68s · 2.4GB | 29s · 1.5GB | 4.67s · 11MB | 6.71s · 1.1GB | **4.81s** · 11MB [RickSpace] |
| 20 | 125M | 5.58s · 3.5GB | 6.37s · 774MB | 2.26s · 23MB | 1.51s · 369MB | **2.26s** · 23MB [RickSpace] |
| 100 | 25M | 7.31s · 3.8GB | 1.44s · 102MB | 1.12s · 84MB | **0.45s** · 132MB | **1.02s** · 84MB [RickSpace] |
| 1,000 | 2.5M | 4.91s · 3.8GB | **0.18s** · 18MB | 0.95s · 771MB | 0.52s · 401MB | **0.19s** · 19MB [Hunt-Szymanski] |
| 10,000 | 284K | 7.72s · 3.8GB | **0.04s** · 16MB | 2.88s · 174MB | 0.27s · 178MB | **0.04s** · 16MB [Hunt-Szymanski] |

The hand-off is at `r = 100·min(m,n)` (5M at this length): dense (`s ≤ 100`)
keeps `-Aa` on RickSpace, sparse (`s ≥ 1000`) moves it to Hunt–Szymanski.  The
memory column reads two `s`-curves at once — Hunt–Szymanski's tracks `r` (774 MB
at `s = 20`, down to 16 MB at `s = 10,000`), while RickSpace's tracks `s` (11 MB
at `s = 4`, up to 771 MB at `s = 1000`) and then *falls* to 174 MB at
`s = 10,000` as the tiered `OccurrenceIndex` demotes to the bit-packed BitVector
representation — it still finishes, but far slower than Hunt–Szymanski, so `-Aa`
switches to the match-list algorithm.

---

### Boundary 3 — memory (the linear-space fallback)

This boundary is not a measured table but the *guarantee* behind the memory
column: every branch `-Aa` can pick has bounded memory, so `-Aa` never OOMs.
RickSpace is the only engine with flat memory, so the choices are memory-safe by
construction:

- **findLength** → Myers needs no history (memory `O(N)` input-only); the dense
  `D > 500,000` fallback is RickTime, whose tiered index records nothing (memory
  `O(ns)`), so it never overflows.
- **findTrace** → RickSpace is `O(ns)` linear space, so it never overflows
  either.

The only overflow left is an *explicit* `-At` reconstruction on a large,
divergent input: its `O(d)` dominant-match recording grows past
`Analysis::RecordingBudget` (0.75× available RAM), and it aborts with "use `-As`
(RickSpace)" rather than OOMing.  Measured at 40% edit: RickTime's recording is
3.9 GB at 100 Kbp and overflows at ~150 Kbp (on a host with 9.7 GB available;
the point scales with available RAM) — the point at which `-As` is mandatory.

---

## Genome-scale memory

The Rick engines' memory is linear in the input, so genome scale is a question of
the *constant* — bytes per base pair — not the algorithm.  Three representations
set that constant, and `v1.6.4` narrowed each one:

- **Input code points** (`F3`): decoded text is one byte per code point when
  every point is `< 256`, instead of 32-bit `char32_t`.
- **Symbol ids** (`F2`): RickSpace's per-position `rowId`/`colId` are one byte
  when the alphabet has `< 256` symbols, instead of `Index` (8 bytes under
  nabla64).
- **Normalization copy** (`F1`): no second, normalized copy is materialized when
  no `-i`/`-b`/`-B` option is set.

The narrowing was measured at 46 Mbp on the pre-deferral length-only path
(build `d82f5ec` vs `v1.6.4`), where the occurrence tables were still built:

| engine | before | after | reduction |
|---|---|---|---|
| Myers (input only) | 706 MB · 2.0s | 156 MB · 1.6s | 4.5× |
| RickSpace (input + tables) | 1836 MB · 13.4s | 608 MB · 12.8s | 3.0× |

The wall time is unchanged — in fact slightly faster, since the narrow arrays move
less memory.  The ~1.2 GB saved on RickSpace breaks down across the three
narrowings above; no algorithm logic changed.  Today that same near-identical
46 Mbp compare runs Myers (findLength defers before any occurrence table is
built), so the table cost is paid only by reconstruction or by the dense
`D > 500,000` findLength fallback — both of which still use the narrowed
representations above.

### RickTime folded in

RickTime's findLength originally built **dense** `Index`-width next-occurrence
tables (`s × (m + n) × 8 bytes` under nabla64), making it the memory outlier:
~5 GB at 46 Mbp (versus RickSpace's 608 MB) and OOM past ~100 Mbp on a 12 GB
host.  It now builds the same tiered Dense→BitVector→BitPlane `OccurrenceIndex`
as RickSpace, and narrows its per-position symbol ids to one byte for small
alphabets, so its footprint tracks RickSpace's instead of diverging.  A
next-only flag (`needPrev = false`) further halves the Dense tier, since the
forward-only sweep never queries `prev`.  What remains is the `DenseIndex`
representation itself (still a vector-of-vectors; see Future Work) and the CIPR
bit-vector engine as a candidate to replace the findLength sweep outright.

---

## Affix Trimming

Every table above uses random input, whose common prefix and suffix are
negligible, so the Affix Trimming first pass costs only its `O(m + n)` scan
there and `-X` (Compare All) reproduces the same numbers.  Its payoff is on
inputs that do share affixes — versioned files, assembled genomes, repeated
headers.

The table below keeps a 100 Kbp prefix and a 100 Kbp suffix (200 Kbp of
affixes) fixed and mutates only the middle 50 Kbp at 1% (`D = 855`), then runs
each engine with Affix Trimming (default) and without it (`-X`):

| phase | engine | trimmed | `-X` (Compare All) |
|---|---|---|---|
| reconstruction | Myers | 0.01s · 13MB | 0.04s · 28MB |
| reconstruction | RickSpace | 0.31s · 14MB | 0.18s · 42MB |
| reconstruction | RickTime | 0.43s · 71MB | 0.73s · 348MB |
| reconstruction | Auto | 0.01s · 13MB [Myers] | 0.03s · 28MB [Myers] |

(The length-only rows are omitted: `-As -l`/`-At -l` defer to the dispatch,
which selects Myers here, so length-only trims to the same `0.01s · 7MB` as
Myers whether or not `-X` is set.)

Hunt–Szymanski times out in both columns (its `r` is ≈ 15.7B on DNA at
250 Kbp).  The `-X` cost is the whole affix length fed to the algorithm.  It is
largest for RickTime — the reconstruction recording grows 71 MB → 348 MB — and
for Myers reconstruction, which slows ~4× (0.01s → 0.04s) while doubling memory
(13 MB → 28 MB).  RickSpace's `O(ns)` tables grow ~3× (14 MB → 42 MB) because
`-X` tables the full 250 Kbp instead of the 50 Kbp middle.  Trimming strips the
200 Kbp of affixes first, so the algorithm sees `N = m + n` = 100 K instead of
500 K at the same `D`.

The same applies to the sparse-match regime, where Hunt–Szymanski is at home.
With a 40 Kbp prefix and 40 Kbp suffix around a 10 Kbp middle over `s = 1000`,
`-X` feeds the full 50 Kbp, so Hunt–Szymanski's `O((r + n) log n)` sees ~25×
the matches (~2.55M instead of ~100K) and slows from ~instant to 0.15s:

| engine (10% edit) | trimmed | `-X` (Compare All) |
|---|---|---|
| Hunt-Szymanski | 0.00s · 5MB | 0.15s · 6MB |
| RickSpace | 0.15s · 157MB | 0.79s · 768MB |
| RickTime | 0.09s · 81MB | 0.26s · 387MB |
| Myers | 0.00s · 5MB | 0.00s · 5MB |

Myers is the exception: its initial snake skips the common prefix and `D` is
unchanged, so it is barely affected.  At 40% edit `-Aa` still picks
Hunt–Szymanski, but the run slows from 0.01s to 0.16s.  Net: Affix Trimming
buys roughly the affix fraction for every engine — Myers' `O(ND)` sweep,
Hunt–Szymanski's `O((r + n) log n)` match list, and the Rick `O(ns)` tables —
so the win scales with the affix fraction, not with the algorithm.

---

## Genomic Applications — assembly gaps

Genome assemblies mark unsequenced or low-confidence regions with runs of `N`
(IUPAC "any base").  These runs are gaps, not sequence: human chr21 is 14.2% N —
a 5 Mbp leading run plus 50 internal runs up to 150 Kbp — and a gap's *length*
is the least reproducible property of an assembly, because it depends on the
assembler, not the biology.

`-R N` condenses each run to a single instance before the comparison, so the LCS
treats a gap shared by both inputs as **one** match however long it is, and a gap
present on only one side as one full-span difference.  Gap *presence* is the
signal; gap *length* is noise.  This is an LCS-level (match-count) notion,
expressed through `-l` and the textual difference/correspondence views, and it is
deliberately excluded from `-G` (CIGAR): a CIGAR must span the original bases, so
an alignment tool scores `N` (minimap2's `--score-N` discounts it) rather than
collapsing it.

The genome-scale effect is twofold.  Semantically, `-R N -l` yields a
gap-length-insensitive similarity score — the quantity that varies least between
two assemblies of the same genome.  Mechanically, condensing shrinks `m + n` and
the match count `r`, so the algorithms and the `-Aa` dispatch see realistic
input, and the feasibility benchmark no longer has to `lstrip("N")` chr21 by
hand to keep its 5 Mbp leading run from skewing the numbers.

---

## Chain-anchored comparison

The dispatch and the memory narrowings get a *single* comparison to genome
scale; the cross-species case does not.  Human chr21 vs. chimp chr21 (33 Mbp vs.
47 Mbp, ~1.5% point divergence) sits far past the `D = 500,000` findLength
threshold, so the Rick engines face `O(p(n−p))` ≈ 4.6 × 10¹⁴ — the ~22-day
regime in the dispatch table.  The liftOver chain solves it by *localizing* the
comparison, and `-c` consumes that skeleton directly.

### The chain, and where it comes from

A UCSC chain file is a run of **blocks** separated by **gaps**.  The liftOver
pipeline produces it: **LASTZ**, a seed-and-extend aligner, finds short seed
matches and extends each into a maximal *gapless* local alignment — a
**high-scoring segment pair (HSP)** — and **axtChain** then stitches a colinear,
non-overlapping run of HSPs into a chain, recording the coordinate deltas between
consecutive blocks as the gaps.  A block is therefore **gapless but not
identical**: an HSP tolerates substitutions, so a block may still hold point
differences even though it admits no indels.

### The `-c` decomposition

`-c chainfile` anchors the comparison on that skeleton and splits it three ways:

- **Blocks** are compared position-by-position — their LCS contribution is their
  *matching* positions, not their length, so the within-block substitutions
  (1.47% on chr21) still count as differences.
- **Gaps** run the automatic dispatch exactly as in the tables above.
- **Uncovered** regions — sequence no chain reaches — are non-homologous and
  contribute their full span to `D`.

`-i` folds case so soft-masked (lowercase-repeat) FASTA anchors correctly, and
`-G` reconstructs the full CIGAR from the stitched block and gap matches.

### The result

Anchoring the panTro6→hg38 chain (713 chains, 55,748 blocks, 32.4 Mbp aligned)
turns one `O(p(n−p))` problem into ~55 K small subproblems.  The full
human-vs-chimp chr21 comparison completes in **3:08 at 204 MB**, computing
`D = 15,513,832` — a ~10,000× reduction from the ~22-day direct estimate.  The
value is exact under the chain's gapless-block decomposition; a window comparison
places the residual block-boundary granularity at ~2.8% of `D`.  (The run and
its inputs are recorded under
`data/results/2026-12-20_human-vs-chimp_anchored-full-chr21/`.)

---

## Summary

`-Aa` never runs a pathological algorithm.  Each boundary condition — divergence
(`D`), match count (`r = 100·min`), and the output phase (length-only vs
reconstruction) — is tested up front or routed by phase, and `-Aa` lands on the
winner every time:

- near-identical (findLength or findTrace) → **Myers**;
- divergent but sparse → **Hunt–Szymanski**;
- divergent and dense, findLength → **RickTime**;
- divergent and dense, findTrace → **RickSpace**.

The two Myers thresholds — `D = 500,000` for findLength, `D = 2,000` for
findTrace — are what keep the `O(D²)` reconstruction history out of the
length-only path.  Because the two Rick engines are parameterized by LCS length
and alphabet size rather than edit distance or match count, there is no input
for which all four engines are pathological — and `-Aa` finds the one that is
not.
