# LCS Algorithm Selection

`nabla` ships four LCS algorithms, each with a regime where it is fastest
(see `LCS Algorithms.md`).  They are four representations of one object — the
antichain decomposition of `LCS Overview.md` — and the dispatch below routes to
whichever representation is cheap.  The `-Aa` switch (Automatic, the default)
picks among them at run time.  This documents the dispatch.

## The three metrics

Three independent quantities decide which algorithm wins:

| Metric | Definition | Favors |
|---|---|---|
| Edit distance `D` | `m + n − 2p` | Myers (`O(ND)`) when `D` is small |
| Match count `r` | matched position pairs | Hunt–Szymanski (`O((r+n) log n)`) when `r` is sparse |
| Alphabet size `s` | distinct symbols | the Rick engines' `O(ns)` tables and RickTime's recording budget |

`r` is a function of `s`, the lengths, and the symbol *distribution*: uniform
symbols give `r ≈ n²/s`, but a skewed distribution keeps `r` high even at large
`s`.  The three metrics are therefore genuinely independent.  The normalized
form is the match density `η = r/(mn)`, in the closed interval `[0,1]`: `η → 0`
is sparse, `η → Θ(1)` is dense.

## Affix Trimming

Before the dispatch — and before any of the four algorithms — nabla strips the
maximal common prefix and suffix (the *affixes*) of the two inputs.  Affix
symbols are forced members of every LCS, so the algorithm runs on the remaining
middle only, and the affixes are restored to the result afterward.

The trim leaves the edit distance `D` unchanged (`D = m + n − 2p`, and the
prefix and suffix reduce `m`, `n`, and `p` equally), so the Myers probe reaches
the same verdict.  What shrinks is the work, in proportion to the affix
fraction: `m + n` for Myers' `O(ND)` sweep, `r` for Hunt-Szymanski's
`O((r + n) log n)`, and `n` for the Rick `O(ns)` tables.  Disable the first
pass with `-X`.

## The dispatch

`-Aa` runs a cheap pre-analysis and routes the workload, in order:

1. **Myers probe** — run Myers' length-only D-path sweep capped at the
   per-phase threshold: `Analysis::FindThreshold` (= 500,000) for a length-only
   find, `Analysis::EditThreshold` (= 2,000) for a reconstruction.  If the sweep
   reaches the end within the cap (`D ≤ threshold`), use Myers.  This is an
   *exact* test of the near-identical regime, not an estimate; the earlier
   composition bound (`m + n − 2·Σ min(count1, count2)`) was abandoned because
   it collapses to ~0 on balanced alphabets like DNA and never let the
   dispatcher leave Myers.  The two caps differ because Myers' `O(D²)` history
   is only materialized for a reconstruction, so a length-only find tolerates
   far more divergence before handing off.

2. **Sparse check** — if Myers bails and the match count is low
   (`r ≤ Analysis::SparseMatchCount · min(m, n)`, where `SparseMatchCount` =
   100), use Hunt–Szymanski.

3. **Dense, by phase** — otherwise the matches are dense and the Rick engines
   apply.  The choice depends on whether reconstruction is requested:

   - **Length-only** (`-l`): RickTime — its single diagonal sweep is the
     fastest findLength, and it records nothing, so no memory budget applies.
     This branch is only reached at `D > 500,000`; below that the Myers probe
     absorbs the dense case.
   - **Interval reconstruction**: RickSpace — RickTime's `O(d log d)`
     dominant-match sort is more expensive than RickSpace's divide-and-conquer
     once the sequences diverge, so reconstruction goes straight to linear
     space.

An explicit `-As` or `-At` with `-l` defers to this findLength dispatch: the
Rick engines' own length-only pass is superseded by Myers (dense) and
Hunt–Szymanski (sparse), so `-As -l` and `-At -l` measure the dispatch, not the
Rick engine.  The Myers and Hunt–Szymanski branches are decided up front from
the metrics; the RickTime/RickSpace branch is the only part that depends on the
output phase.

## Thresholds

`lib/lcs/algorithms/Analysis.h` names the knobs:

```
EditThreshold    = 2000    // Myers probe cap for a reconstruction
FindThreshold    = 500000  // Myers probe cap for a length-only find
FindBudget       = 1000000 // explicit -Ad length-only cap (bails beyond it)
SparseMatchCount = 100     // r / min(m,n) below which Hunt-Szymanski is sparse
RecordingBudget(m, n, s)   // RickTime's dominant-match budget, RAM-derived
```

`RecordingBudget` is `(0.75 · available RAM − 4·s·(m+n+4) − rank headers) / 16`
— the number of dominant matches whose `byRank` recording fits within a safety
margin of available memory.  This is the alphabet-size term: on a small alphabet
the dense tables are cheap and the budget is wide, so RickTime fits easily.

## Status

`-A` selects the algorithm (`-Aa` Automatic, `-Ad` Myers, `-Am` Hunt–Szymanski,
`-As` RickSpace, `-At` RickTime).  `-Aa` implements the tree above; `-v`
reports the choice and its reason.  An explicit `-At` *reconstruction* that
overflows its recording budget aborts with a diagnostic pointing at `-As`;
under `-Aa` the same overflow is avoided because reconstruction routes to
RickSpace.  (An explicit `-At` or `-As` with `-l` defers to the findLength
dispatch instead of running the Rick length-only pass.)

For the measured crossover points and the two output phases, see
`LCS Performance.md`.
