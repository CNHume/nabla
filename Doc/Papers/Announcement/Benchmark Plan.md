# Benchmark Plan — nabla performance case

Status: plan.  Companion to `Doc/LCS Performance.md` (existing synthetic
crossover data) and the LaTeX scaffold in `Doc/Papers/Announcement/`.

## 1. The claim to defend

> `-Aa` never runs a pathological algorithm: for every input, the automatic
> selector lands on the engine that is fastest (or memory-safe) for that input's
> difficulty $(D, r, s)$ and phase.

`Doc/LCS Performance.md` already makes this case on **synthetic** input across
three boundary conditions (divergence, match count, memory).  A bioinformatics
venue will require the same case on **real genomic data**, at **genomic scale**,
with **external baselines** and a **reproducible harness**.

## 2. What already exists

| Evidence | Input | Scale | Status |
|---|---|---|---|
| Boundary 1 (divergence `D`) | random DNA, 1–40% edit | 50 Kbp | measured |
| Boundary 2 (match count `r`) | random, `s` = 4…10,000 | 50 Kbp | measured |
| Boundary 3 (memory fallback) | random, divergent | 100–250 Kbp | measured |
| Affix trimming | random + fixed affixes | 50–250 Kbp | measured |

Gaps: (a) synthetic-only; (b) ≤ 250 Kbp, short of "genomic"; (c) no external
baseline; (d) no fixed hardware/seed/release provenance.

## 3. What a bioinformatics reviewer will ask for

1. **Real sequences, not random ones.**  Random DNA is adversarial for `r` but
   unrealistically uniform.  Real genomes have repeats, GC bias, and long
   conserved blocks that change the difficulty distribution.
2. **Scale.**  "Genomic scale" means chromosome-to-chromosome and
   genome-to-genome, not kilobases.
3. **External comparison.**  `-Aa` vs. each engine is necessary; `-Aa` vs. an
   established LCS/edit-distance tool is what makes it credible.
4. **Reproducibility.**  Fixed version (tag), hardware, seeds, and a one-command
   harness.

## 4. Proposed datasets

Real, public, no collaborator required (all fetchable from NCBI/Ensembl):

| Dataset | Purpose | Difficulty axis |
|---|---|---|
| Human chr1 vs. chimp chr1 (or chrY/MT) | near-identical, genome-scale | small `D`, large `n`, repeats |
| Human chr1 vs. chr2 (or shuffled) | divergent, same alphabet | large `D`, dense `r` |
| SARS-CoV-2 consensus vs. a divergent lineage | small genome, biological | small `n`, variable `D` |
| ONT/PacBio long reads vs. reference | long reads, error-prone | medium `D`, real skew |
| Repetitive microsatellite region vs. itself | worst-case dense | maximal `r`, low `s` |
| Protein (UniProt) pairs at varying identity | sparse matches, large `s` | Hunt–Szymanski regime |

Each real pair is mapped to its measured $(D, r, s)$ so it lands in the
difficulty box and the four regimes are exercised with *real* data, not just
synthetic sweeps.

## 5. Proposed baselines

- **Internal (primary):** the four engines `-Ad/-Am/-At/-As` vs. `-Aa` — the
  selector claim is about tracking the winner, so this is the load-bearing
  comparison.
- **External (credibility):**
  - the bit-vector LCS of Crochemore et al.~\cite{Crochemore2001} (exact LCS,
    the current "practical" reference algorithm);
  - `edlib` (Myers bit-parallel edit distance, widely used in bioinformatics);
  - GNU `diff` (reference Myers, for the near-identical regime).
- Record **wall time** and **peak RSS** (already the convention in
  `Doc/LCS Performance.md`), plus the metric `-Aa` actually read.

## 6. Experiments and figures

1. **Crossover heatmap** — sweep the difficulty box $(D, r)$ at a fixed shape
   $(m,n,s)$; color each cell by the winning engine; overlay the four regime
   boundaries.  This is the paper's centerpiece figure.
2. **Scaling curves** — wall time and RSS vs. $n$ (50 Kbp → chromosome → whole
   genome) at a few fixed $(D, r)$ points; show the asymptotics and the memory
   crossover where RickTime overflows and RickSpace stays flat.
3. **Real-data table** — one row per real pair above: measured $(D, r, s)$, the
   engine each baseline picks, `-Aa`'s choice, and the win ratio vs. the
   single-engine alternatives.
4. **Selector overhead** — the pre-analysis (Myers probe + match count) is cheap;
   show it is $\ll$ the chosen algorithm's runtime on every row.
5. **Memory-safety demo** — an explicit `-At` that would OOM aborts with the
   `-As` diagnostic, while `-Aa` routes around it.

## 7. Reproducibility

- Pin a release tag; record CPU, RAM, OS, compiler, and `-V` output per table.
- Reuse/upgrade `benchmark/benchmark.py` (already in the repo) so each table is
  one command with fixed seeds and a timeout.
- Ship a `Dockerfile`/bioconda recipe (already exists) so reviewers reproduce on
  one machine.

## 8. Venue notes

- **WABI**: lead with the dispatch idea + crossover heatmap; real data can be a
  single chromosome-scale case study.
- **Bioinformatics Advances / GigaScience**: expect a fuller real-data table and
  the scaling curves; external baselines become mandatory.
- **JOSS** (complementary): only the software existence claim — tests, docs,
  bioconda, releases — not these benchmarks.

## 9. Immediate next steps

1. Stand up the benchmark harness for real-data pairs (fetch + measure $(D,r,s)$
   + time/RSS).
2. Implement the external baselines (bit-vector, `edlib`) in the harness.
3. Produce the crossover heatmap data (synthetic sweep) to validate the regime
   boundaries before porting to real data.
