# LCS Contours

The two Rick algorithms — RickSpace (2000) and RickTime (1995) — are the
centerpiece of `nabla`: of the four shipped algorithms they are the only two
that stay bounded across the whole similarity spectrum.  This document explains
*how they work*, at the level of the contour scan itself.  It presupposes the
definitions in `LCS Overview.md` (match, rank, dominance, contour, Dilworth) and
the per-algorithm summaries in `LCS Algorithms.md`; here we show the machinery
that advances a contour to its successor, how the forward and backward scans
are interleaved, how the crossing test fixes the LCS length and a midpoint, and
how Hirschberg's recursion reconstructs the result in linear space.

## Notation

As in `LCS Overview.md`: `A, B` are the inputs of lengths `m ≤ n`; `p` is the
LCS length; a **match** is an ordered pair `(i, j)` with `A[i] = B[j]`; `r` is
the match count; `s` the alphabet size; `d` the number of dominant matches.
Positions `i` are *rows* and positions `j` are *columns*; in the code `s1` is
the row string and `s2` the column string.

## Definitions (recap)

A match `(i1, j1)` **dominates** `(i2, j2)` when `i1 ≤ i2` and `j1 ≤ j2` and
they differ.  A match has **forward rank** `k` when the longest common prefix
ending at it has length `k`, and **backward rank** `k` when the longest common
suffix beginning at it has length `k`.

The `k`-th **forward contour** `FC[k]` is the antichain of *dominant* (minimal)
rank-`k` matches; the `k`-th **backward contour** `BC[k]` is the symmetric
antichain of maximal rank-`k` matches.  (`BC[k]` is the dominant subset of
`LCS Overview.md`'s reverse contour `RC[k]`.)  A contour is stored sorted by
ascending row, which forces descending column — so a contour is a "staircase"
of pairwise-incomparable matches, and the dominant matches alone suffice to
compute the next contour.

By Dilworth's theorem the LCS length `p` is at once the longest chain and the
minimum number of antichains covering the match set, so `p` is exactly the
number of non-empty forward contours.

## The occurrence tables

Every step of a contour scan asks, for a given row, "where is the first (or
last) occurrence of this row's symbol at/after (or at/before) some bound?".
Dense occurrence tables answer that in `O(1)` — the `O(ns)` "LeftPos/TopPos"
preprocessing behind the time bound.  Symbols are compressed to dense ids;
`rowId[i]` is the symbol id of `s1[i]` and `colId[j]` that of `s2[j]`.

| Table | Over | Meaning | Sentinel when none |
|---|---|---|---|
| `next[id][j]`  | `s2` | smallest column `≥ j` holding `id` | `n` |
| `prev[id][j]`  | `s2` | largest column `≤ j` holding `id` | `NoIndex` |
| `next1[id][i]` | `s1` | smallest row `≥ i` holding `id` | `m` |
| `prev1[id][i]` | `s1` | largest row `≤ i` holding `id` | `NoIndex` |

Each row of a table is a successor/predecessor pointer for one symbol, built by
one monotonic sweep over that symbol's sorted positions: for `next[id][j]`
advance a cursor while `position < j` and store the current one (`n` past the
end); `prev[id][j]` keeps the most recent position `≤ j`.  The `s1` tables are a
running carry over `rowId`.  For `s2 = "abac"` with symbol `a` at `{0, 2}`:

```text
next[a] = [0, 2, 2, 4, 4]      # j = 0..4  (4 = n = "none")
prev[a] = [0, 0, 2, 2]         # j = 0..3
```

Two build paths exist.  The **character path** (`-T -As`) builds the tables
directly from code points in `O(s·(m+n))`, never materializing match lists, so
it stays feasible even when `r` would be quadratic.  The **record path** (`-As`)
reuses the shared `Match()` output, compressing symbols by match-list pointer
identity; tables cost `O(s·(m+n) + r)`.

## The forward scan

`NextForward` computes `FC[k+1]` from `FC[k]` — the set of dominant matches
strictly bottom-right of some `FC[k]` match.  It is Rick's *dual diagonal
sweep*, which walks the sub-problem `[row0, row1) × [column0, column1)` along
its diagonal and, at each diagonal cell, runs two sweeps that together cover
every candidate:

- **Row sweep** (horizontal stripe `column − column0 ≥ row − row0`): for the
  diagonal row `i`, probe `column = next[rowId[i]][lower]`, where `lower` is the
  first admissible column — the diagonal column, or one past the predecessor's
  column.  This yields the *first* match `(i, j)` at/right of the bound in one
  array read.
- **Column sweep** (vertical stripe `row − row0 > column − column0`): for the
  diagonal column `c`, probe `row = next1[colId[c]][lower]` — the first match
  `(i, c)` at/below the bound.

A candidate is emitted only if it is *dominant* — it beats both running
thresholds: `column < rowThresh` (leftmost column emitted so far) and
`row < colThresh` (topmost row emitted so far).  The row-swept matches come out
in ascending row order and the column-swept matches in descending row order, so
reversing the latter and merging (rather than sorting) yields the next contour.
The **completeness test** stops the sweep as soon as a dominant match has both
components within the current diagonal, capping each contour's work at
`O(min{m, n−p})`.

## The backward scan and the alternation

`NextBackward` is the mirror image: it computes `BC[k+1]` from `BC[k]` as the
dominant matches strictly top-left of some `BC[k]` match, walking the
anti-diagonal and probing `prev`/`prev1` (last occurrence at/before a bound)
instead of `next`/`next1`.  Forward contours need `next`, backward contours need
`prev` — which is why RickSpace builds all four tables.

`FindMidpoint` interleaves the two directions, computing

```text
FC[1], BC[1], FC[2], BC[2], …
```

so that `|fCount − bCount| ≤ 1` always holds, and retains only the two most
recent contours of each direction — the source of the linear-space property
(`O(|fc| + |bc|)` rather than `O(p·m)`).  A **Lemma-5 cut** (`CutForward` /
`CutBackward`) first discards any source match already *covered* by a match of
the opposite direction, so each contour is extended only from the sources that
can still contribute; the cut is a single merged scan, `O(|fc| + |bc|)`.

## Crossing and the midpoint

The alternation stops when the two newest contours **cross**: `Crossed` returns
true when no forward match has a backward match strictly below-right of it.  At
that moment

```text
p = fCount + bCount − 1
```

is the LCS length, and `Midpoint` picks the first forward match that has a
backward match *non-strictly* below-right of it — a match that must lie on some
LCS.  Both `Crossed` and `Midpoint` are merged linear scans, not quadratic
products.

## Hirschberg recursion

`Solve` splits into two cases:

- **Length-only** (`pairs == nullptr`): one `FindMidpoint` call suffices — the
  crossing test already yields `p`, so the recursion is skipped entirely.
- **Reconstruction** (`pairs != nullptr`): `Hirschberg` runs over the occurrence
  table and emits the matched positions.

`Hirschberg` first trims the common prefix and suffix (the on-diagonal matches
at the ends), emits them directly, and recurses on the remaining middle.  Each
`HirschbergCore` step calls `FindMidpoint` to fix `p` and a midpoint, emits that
midpoint, and recurses on the prefix and suffix separated by it.  **Rick's early
termination** prunes the tree: when a sub-problem's LCS length equals its
shorter string's length, every position of that string lies on the LCS, so the
greedy leftmost (or topmost) matches are emitted directly instead of recursing
— which drops the `O(log m)` factor on near-identical inputs.

## RickTime: the forward-only diagonal sweep

RickTime (1995) is the time-optimal sibling: the same dominant-match/contour
idea, but a *single forward pass* with no backward contours, so it keeps only
the `next1`/`next2` tables (no `prev`).  It slides down the diagonal
`l = 0…m−1` and at each `l` processes **row `l`** (matches `(l, j)`, `j ≥ l`)
and **column `l`** (matches `(i, l)`, `i > l`) together.

Instead of alternating forward/backward contours it keeps **two threshold
arrays** — `rowThresh[k]`, the leftmost column of a dominant k-match, and
`colThresh[k]`, the topmost row of one — plus a `low` index tracking the
smallest class not yet complete.  A class is detected complete when its
threshold reaches the diagonal, after which it is never examined again, capping
each class's work at `~ n−p` steps — the source of the `p(n−p)` side of the
bound.  Length-only skips recording entirely (`O(ns)`); reconstruction records
each dominant match with its rank (`byRank`) under a RAM-derived budget and
walks back, since each rank's dominant matches form an antichain.

## Examples

### Occurrence tables and one forward contour

Take `A = "ab"`, `B = "ba"` (`m = n = 2`).  The matches are `(0,1)` and `(1,0)`
— the two symbols cross, so both are minimal and `FC[1]` is the antichain
`{(0,1), (1,0)}`, and the LCS is length `1` (`"a"` or `"b"`).

Symbols `a→0`, `b→1`; `rowId = [0, 1]`, `colId = [1, 0]`.  The tables:

```text
next  (over s2="ba"):  next[a] = [1,1,2]      next[b] = [0,2,2]
prev  (over s2):       prev[a] = [-,1]        prev[b] = [0,0]
next1 (over s1="ab"):  next1[a]= [0,2,2]      next1[b]= [1,1,2]
prev1 (over s1):       prev1[a]= [0,0]        prev1[b]= [-,1]
```

`NextForward` on the empty contour, over `[0,2) × [0,2)` (`diagonalCount = 2`):

- **Diagonal 0** (`row 0`, `column 0`):
  - *Row sweep*: `rowId[0] = a`; `column = next[a][0] = 1` → candidate `(0,1)`;
    `1 < rowThresh` and `0 < colThresh`, so it is emitted; `rowThresh = 1`.
  - *Column sweep*: `colId[0] = b`; `row = next1[b][1] = 1` → candidate `(1,0)`;
    `1 < colThresh` and `0 < rowThresh`, so it is emitted; `colThresh = 1`.
- **Diagonal 1** (`row 1`, `column 1`): neither sweep yields a match, and the
  completeness test fires (`rowThresh ≤ column`), so the sweep stops.

Merging the two halves gives `FC[1] = {(0,1), (1,0)}`.

`FirstBackward` is the mirror, producing the same antichain `BC[1] = {(0,1),
(1,0)}`.  `Crossed` then finds no forward match with a backward match strictly
below-right, so `p = 1 + 1 − 1 = 1`, and `Midpoint` returns `(0,1)` — the
`"a"` of the LCS.

### The cross, midpoints, and the two tables in one picture

For a slightly larger instance, the two tables answer the two distinct
questions the sweep asks — `next` for "first column at/right of the bound" and
`prev` for "last column at/before the bound" — and the alternation
`FC[1], BC[1], FC[2], …` is what lets one `FindMidpoint` call both *find* the
length and *split* the problem, without ever keeping more than the two newest
contours of each direction.  That, in miniature, is the whole design: the
occurrence tables make each sweep step `O(1)`, the dual diagonal sweep makes
each contour `O(min{m, n−p})`, the alternation makes the search linear-space,
and Hirschberg turns the midpoint into the reconstructed LCS.

## References

- Claus Rick, "A new flexible algorithm for the longest common subsequence
  problem", *Proc. CPM'95*, LNCS 937, Springer, 1995, pp. 340–351.  Also in
  *Nordic Journal of Computing* 2 (1995), pp. 444–461.
- Claus Rick, "Simple and fast linear space computation of longest common
  subsequences", *Information Processing Letters* 75 (2000), pp. 275–281.
- D. S. Hirschberg, "Algorithms for the longest common subsequence problem",
  *Journal of the ACM* 24(4), 1977, pp. 664–675.
- A. Apostolico, C. Guerra, "A fast linear space algorithm for computing longest
  common subsequences", *Proc. 23rd Allerton Conference*, 1985, pp. 76–84.
- A. Apostolico, S. Browne, C. Guerra, "Fast linear-space computations of longest
  common subsequences", *Theoretical Computer Science* 92 (1992), pp. 3–17.
- R. P. Dilworth, "A Decomposition Theorem for Partially Ordered Sets", *Annals
  of Mathematics* 51 (1950), pp. 161–166.
