# nabla: automatic algorithm selection for the longest common subsequence problem at genomic scale

*Working title — draft manuscript.  Christopher N. Hume.*

> **Scratchpad.**  This file is the drafting layer.  The camera-ready version is
> `Announcement/main.tex`, built to `Announcement/Announcement.pdf`.  §3 Methods
> is maintained there; §§1, 2, 4 and 5 are drafted here first, then ported.
> Supporting material: `Doc/LCS Performance.md`, `Doc/LCS Overview.md`,
> `Announcement/Benchmark Plan.md`.

## 1. Introduction

*Placeholder.*

## 2. Background and related work

*Placeholder — the chain/antichain lineage is documented in `Doc/LCS Overview.md`.*

## 3. Methods

### 3.1 Notation and the partial-order formulation

Let `A = A[0…m−1]` and `B = B[0…n−1]`, `m ≤ n`, be sequences over an alphabet
`Σ` of `s` distinct symbols.  A **match** is an ordered pair `(i, j)` with
`A[i] = B[j]`; the match set is `M = { (i, j) : A[i] = B[j] }`, of size `r`.

The non-strict **product order** `(i₁, j₁) ≤ (i₂, j₂) ⟺ i₁ ≤ i₂ ∧ j₁ ≤ j₂`
makes `M` a poset.  Two matches are **comparable** when one is `≤` the other, and
**incomparable** otherwise (i.e. `i₁ < i₂` and `j₂ < j₁`, or the reverse).  The
strict order is `(i₁, j₁) < (i₂, j₂) ⟺ i₁ < i₂ ∧ j₁ < j₂`.

A **chain** is a subset of `M` any two of whose elements are comparable; an
**antichain** is a subset any two of whose elements are incomparable.  A common
subsequence of length `q` is a chain of `q` matches, so an LCS is a maximum
chain, of cardinality `p`.  A chain can be visualized as a strictly increasing
curve that passes through its matches `(i, j)` in the `m·n` coordinate space of
`M[i, j]`.  By Dilworth's theorem, `p` is also the minimum
number of antichains into which `M` can be decomposed.

Matches are classified by **rank** — the length of the longest chain ending at
them.  The forward **contour** `FC[k]` is the antichain of rank-`k` matches that
are **dominant**: minimal under `≤` among the rank-`k` matches (the meet/⋀ of
the contour).  Reverse contours `RC[k]` are the symmetric (maximal) notion.
The LCS length `p` is at once the number of non-empty contours and the length of
a longest chain.

**Diagonals.**  The **offset** of a match is `δ(i, j) = j − i`.  Matches of a
common offset form a **diagonal** `D_δ = { (i, j) ∈ M : j − i = δ }`.  Because
the offset is fixed, `i₁ < i₂` forces `j₁ < j₂` on `D_δ`, so the product order
is total there: every diagonal is a chain.  Two matches are **adjacent** when
one is the immediate successor of the other under the unit step `(+1, +1)`.

**Shape and difficulty.**  An instance is described at two granularities.  Its
**shape** is `(m, n, s)`; its **difficulty** is `(D, r, s)`, the pair `(D, r)`
being measured and `s` shared.  For a fixed shape the **box** is the set of
reachable difficulties, and a **regime** is the region of the box over which
one algorithm is fastest; §3.3 partitions the box into four regimes by reading
the difficulty.  These terms follow the glossary in `Doc/LCS Overview.md`.

### 3.2 The four algorithms

The four engines compute the same object — the antichain decomposition of the
match poset, the contours `FC[1..p]` of §3.1 — and differ only in how each
represents a contour.  That representation choice is what sets each engine's
time, space, and the regime where it wins: Hunt–Szymanski keeps one scalar per
rank (the threshold `T[k]`, the leftmost dominant match), Myers one
farthest-reaching point per diagonal (the same frontier re-indexed by edit
count), RickTime two per-rank thresholds, and RickSpace the full antichain.  It
is this representation trade-off — not the asymptotic bound alone — that the
selector of §3.3 exploits.

#### Myers (1986) — the edit-distance wavefront

Myers computes a shortest edit script (insertions + deletions) between the two
sequences.  The walk alternates **off-diagonal steps** (an insertion or a
deletion, one edit each) with **snakes** (zero edits).

A **snake** is the chain-theoretic form of the free diagonal motion: a maximal
contiguous sub-chain of a diagonal — a set
`{ (i, j), (i+1, j+1), …, (i+L−1, j+L−1) } ⊆ D_δ`, `L ≥ 1`, maximal in that
neither `(i−1, j−1)` nor `(i+L, j+L)` lies in `M`.  Each element is obtained
from its predecessor by the unit step, so a snake is a chain whose consecutive
pairs are adjacent.

In the running example the wavefront consumes the seven snake positions (●) for
free along the diagonal; the twelve off-diagonal steps between them are the edit
distance `D = m + n − 2p = 12`:

```
A:  U N D E R E S T I M A T E
B: ┌──────────────────────────┐
A  │                          │
D  │    ●                     │
V  │                          │
E  │      ●                   │
R  │        ●                 │
T  │              ●           │
I  │                ●         │  D = 12
S  │                          │
E  │                          │
M  │                  ●       │
E  │                        ● │
N  │                          │
T  │                          │
   └──────────────────────────┘
```

- **Signature dependency: `D`.**  Time `O(ND)`, reconstruction history `O(D²)`,
  where `D = m + n − 2p` is the edit distance — the number of off-diagonal
  steps, the snakes having consumed the `p` matched positions for free.
- **Fastest** when `D` is small (near-identical); **degrades** to quadratic
  time and memory as `D` grows.

A snake is a *chain* object — the dense, local structure.  A contour is an
*antichain* object — the sparse frontier.  Dilworth's theorem joins the two
descriptions, and the two families of algorithms divide along it.

#### Hunt–Szymanski (1977) — a chain through the matches

Builds the match lists — for each position `i` of `A`, the sorted positions `j`
of `B` with the same symbol — then walks the `r` matches maintaining a threshold
array `T[k]`, the smallest column at which a length-`k` subsequence has been
seen.  Each match is examined once and either extends a chain or opens one, by
binary search over `T`.  In the running example (`A = UNDERESTIMATE`,
`B = ADVERTISEMENT`), the twenty matches form a forest; the LCS — the chain
`DERTIME` — is the strictly increasing curve that threads seven of them (●),
while the remaining thirteen (○) lie off it:

```
A: UNDERESTIMATE
B: ADVERTISEMENT

A:  U N D E R E S T I M A T E
B: ┌──────────────────────────┐
A  │                    ○     │
D  │    ●                     │
V  │                          │
E  │      ●   ○             ○ │
R  │        ●                 │
T  │              ●       ○   │
I  │                ●         │
S  │            ○             │
E  │      ○   ○             ○ │
M  │                  ●       │
E  │      ○   ○             ● │
N  │  ○                       │
T  │              ○       ○   │
   └──────────────────────────┘
```

- **Signature dependency: `r`.**  Time `O((r+n) log n)`, space `O(r)`.
- **Fastest** when matches are sparse (large alphabet, few `·`); **degrades**
  to worse than quadratic as matches densify (`r ≈ n²/s` for uniform symbols).

`T[k]` is the threshold-array form of the contour `FC[k]`'s dominant match, so
Hunt–Szymanski is the first algorithm to trade the whole contour for its
dominant elements alone.

#### RickTime (1995) — one forward pass over the contours

A forward-only pass that finds the dominant matches of successive contours
`FC[k]`: at diagonal `l` it processes row `l` and column `l` together, with two
threshold arrays (`rowThresh[k]` and `colThresh[k]`).  A completed class is
never revisited, capping each class's work at `~ n−p` steps — the source of the
`p(n−p)` side of the bound.

The fourteen dominant matches (●) sit against the six non-dominant (○); the
TikZ rendering hatches the odd-rank cells, so the antichain stripes alternate
down the ranks:

```
A:  U N D E R E S T I M A T E
B: ┌──────────────────────────┐
A  │                    ●     │
D  │    ●                     │
V  │                          │
E  │      ●   ○             ○ │
R  │        ●                 │
T  │              ●       ○   │
I  │                ●         │
S  │            ●             │
E  │      ○   ●             ● │
M  │                  ●       │
E  │      ○   ○             ● │
N  │  ●                       │
T  │              ●       ●   │
   └──────────────────────────┘
```

- **Signature dependencies: `s`, `p`, `d`** (dominant matches).  Time
  `O(ns + min{pm, p(n−p)})`, space `O(ns + d)`.
- **Fastest** at the dense, length-only *find* — the fastest find, reached by
  the selector only at `D > 500,000` (§3.3).
  **Degrades** on divergent reconstruction, where recording the `d` dominant
  matches overflows its RAM budget.

#### RickSpace (2000) — meet in the middle, then split

Forward and backward contours advance toward each other until they cross; the
crossing fixes an LCS element, and Hirschberg recursion splits the prefix and
suffix around it.  Only the two newest contours of each direction are retained.

Forward- and backward-dominant matches advance from opposite corners and cross
on the LCS chain.  (● = the chain — the meet; ○ = forward-dominant off the
chain; ◇ = backward-dominant only; blank = neither.  Draft — the crossing visual
is still open in the TikZ figure.)

```
A:  U N D E R E S T I M A T E
B: ┌──────────────────────────┐
A  │                    ○     │
D  │    ●                     │
V  │                          │
E  │      ●   ◇               │
R  │        ●                 │
T  │              ●       ◇   │
I  │                ●         │
S  │            ○             │
E  │          ○             ○ │
M  │                  ●       │
E  │          ◇             ● │
N  │  ○                       │
T  │              ○       ○   │
   └──────────────────────────┘
```

- **Signature dependencies: `s`, `p`.**  Same time bound as RickTime, but space
  `O(ns)` — linear, so it never exhausts memory.
- **The linear-space fallback**: chosen wherever RickTime degrades (dense
  reconstruction); slightly slower than RickTime on the pure find.

### 3.3 Automatic selection

`-Aa` reads the right metric in order, so it never runs a pathological
algorithm:

```
  input
    │
    ├─ Myers probe (cap: 500,000 for find, 2,000 for reconstruct)
    │     └─ D ≤ cap ────────────────────── Myers         (near-identical)
    │
    └─ if Myers bails
          │
          ├─ r ≤ 100·min(m,n) ───────────── Hunt–Szymanski (sparse matches)
          │
          └─ dense
                ├─ find (length-only) ───── RickTime       (fastest find)
                └─ reconstruct ──────────── RickSpace      (linear space)
```

An explicit `-As` or `-At` with `-l` defers to this findLength dispatch: the
Rick engines' own length-only pass is superseded by Myers (dense) and
Hunt–Szymanski (sparse), so `-As -l` and `-At -l` measure the dispatch, not the
Rick engine.

| Algorithm | Reads | Signature dependency |
|---|---|---|
| Myers | `D` | edit distance |
| Hunt–Szymanski | `r` | match count |
| RickTime | `s`, `p`, `d` | alphabet + dominant matches |
| RickSpace | `s`, `p` | alphabet + LCS length (never OOM) |

Myers and Hunt–Szymanski are each governed by a single metric — distance and
match count — so each degrades sharply when that metric turns unfavorable.
The two Rick engines trade that for a shared
`O(ns)` table cost, which keeps them bounded across the similarity spectrum; the
selector only has to split them by phase and memory.

## 4. Results

*Placeholder — the benchmark plan is `Announcement/Benchmark Plan.md`; the
measured crossover tables currently live in `Doc/LCS Performance.md`.*

## 5. Discussion

*Placeholder.*

## References

*Placeholder.*
