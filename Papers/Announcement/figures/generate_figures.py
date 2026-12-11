#!/usr/bin/env python3
"""Generate the four TikZ algorithm figures for the nabla manuscript.

Each figure is a standalone ``tikzpicture`` written to ``fig_*.tex`` under the
same directory; ``main.tex`` wraps them in ``figure`` environments with
captions.  The shared dot/pattern styles live in ``preamble.sty``
(``fdot``, ``hdot``, ``ring``, ``stripecell``).

The example is parameterised by ``A``/``B`` so a different running example is a
one-line change.  Ground truth (matches, ranks, dominant matches, LCS chain) is
recomputed here rather than hard-coded.
"""

from __future__ import annotations

import os
from collections import defaultdict

A = "UNDERESTIMATE"
B = "ADVERTISEMENT"

# --- ground truth ----------------------------------------------------------

def matches_of(a: str, b: str) -> set[tuple[int, int]]:
    return {(i, j) for i in range(len(a)) for j in range(len(b)) if a[i] == b[j]}

def forward_rank(a: str, b: str, M: set[tuple[int, int]]) -> dict[tuple[int, int], int]:
    rank: dict[tuple[int, int], int] = {}
    for (i, j) in sorted(M):
        best = 1
        for (i2, j2) in M:
            if i2 < i and j2 < j:
                best = max(best, rank[(i2, j2)] + 1)
        rank[(i, j)] = best
    return rank

def dominant(a: str, b: str, M, rank, *, maximal: bool) -> set[tuple[int, int]]:
    """Minimal (maximal=False) or maximal (maximal=True) elements of each rank class."""
    byrank = defaultdict(list)
    for m in M:
        byrank[rank[m]].append(m)
    out = set()
    for ms in byrank.values():
        for x in ms:
            dom = any(
                y != x
                and ((y[0] <= x[0] and y[1] <= x[1]) if not maximal
                     else (y[0] >= x[0] and y[1] >= x[1]))
                for y in ms)
            if not dom:
                out.add(x)
    return out

def reverse_rank(a: str, b: str, M) -> dict[tuple[int, int], int]:
    rank: dict[tuple[int, int], int] = {}
    for (i, j) in sorted(M, reverse=True):
        best = 1
        for (i2, j2) in M:
            if i2 > i and j2 > j:
                best = max(best, rank[(i2, j2)] + 1)
        rank[(i, j)] = best
    return rank

def one_lcs(M, rank) -> list[tuple[int, int]]:
    """Backtrack a single maximum chain (deterministic; 'DERTIME' here)."""
    start = max(M, key=lambda m: rank[m])
    chain = [start]
    while rank[chain[-1]] > 1:
        cur = chain[-1]
        pred = max((x for x in M if x[0] < cur[0] and x[1] < cur[1]
                    and rank[x] == rank[cur] - 1),
                   key=lambda x: (x[0], x[1]))
        chain.append(pred)
    chain.reverse()
    return chain

# --- tikz emission ---------------------------------------------------------

def _cells(n: int, marks: dict[tuple[int, int], str], stripe: set, snake_edges: list):
    """Emit the marks for one figure.

    ``marks`` maps (i,j) -> one of 'fdot','hdot','ring' (a dot to draw at the
    cell centre).  ``stripe`` is the set of cells whose background is hatched
    (odd-rank in RickTime).  ``snake_edges`` is a list of (i1,j1,i2,j2) diagonal
    segments to draw under the dots (Myers).
    """
    lines: list[str] = []
    for (i, j) in sorted(stripe):
        lines.append(f"  \\fill[stripecell] ({i},{j}) rectangle ({i+1},{j+1});")
    for (i1, j1, i2, j2) in snake_edges:
        lines.append(
            f"  \\draw[very thick] ({i1+0.5},{j1+0.5}) -- ({i2+0.5},{j2+0.5});")
    for (i, j), kind in sorted(marks.items(), key=lambda kv: (kv[0][1], kv[0][0])):
        lines.append(f"  \\node[{kind}] at ({i+0.5},{j+0.5}) {{}};")
    return "\n".join(lines)

def emit(name: str, marks: dict, stripe: set = (), snake_edges: list = ()) -> str:
    n = len(A)
    head = ["\\begin{tikzpicture}[x=0.34cm, y=-0.34cm]",
            f"  % A-axis (columns) = {A}",
            "  \\foreach \\i/\\c in {" +
            ", ".join(f"{i}/{c}" for i, c in enumerate(A)) + "}",
            "    \\node[font=\\ttfamily\\scriptsize] at (\\i+0.5, -0.6) {\\c};",
            f"  % B-axis (rows) = {B}",
            "  \\foreach \\j/\\c in {" +
            ", ".join(f"{j}/{c}" for j, c in enumerate(B)) + "}",
            "    \\node[font=\\ttfamily\\scriptsize, anchor=east] at (-0.6, \\j+0.5) {\\c};",
            f"  % box",
            f"  \\draw[thick] (0,0) rectangle ({n},{len(B)});",
            "  % marks"]
    body = _cells(n, marks, stripe, snake_edges)
    tail = ["\\end{tikzpicture}"]
    return "\n".join(head + [body] + tail)


def main() -> None:
    M = matches_of(A, B)
    fwd = forward_rank(A, B, M)
    rev = reverse_rank(A, B, M)
    p = max(fwd.values())
    chain = one_lcs(M, fwd)
    chain_set = set(chain)
    fdom = dominant(A, B, M, fwd, maximal=False)
    bdom = dominant(A, B, M, rev, maximal=True)

    out_dir = os.path.dirname(os.path.abspath(__file__))

    # Myers: the snake (path) matches only, with the length-2 snakes joined.
    myers_marks = {m: "fdot" for m in chain}
    snake_edges = []
    for (i, j) in chain:
        if (i + 1, j + 1) in chain_set:
            snake_edges.append((i, j, i + 1, j + 1))
    _write(os.path.join(out_dir, "fig_myers.tex"), emit("myers", myers_marks, snake_edges=snake_edges))

    # Hunt-Szymanski: chain (filled) vs off-chain (hollow).
    hs_marks = {m: ("fdot" if m in chain_set else "hdot") for m in M}
    _write(os.path.join(out_dir, "fig_hs.tex"), emit("hs", hs_marks))

    # RickTime: dominant (filled) vs non-dominant (hollow); odd ranks hatched.
    nondom = M - fdom
    rickt_marks = {m: ("fdot" if m in fdom else "hdot") for m in M}
    stripe = {m for m in M if fwd[m] % 2 == 1}
    _write(os.path.join(out_dir, "fig_ricktime.tex"),
           emit("ricktime", rickt_marks, stripe=stripe))

    # RickSpace: forward-dominant (filled), backward-dominant (hollow), the
    # LCS chain ringed at the meet.  Draft — the crossing visual is still open.
    ricks_marks = {}
    for m in M:
        if m in chain_set:
            ricks_marks[m] = "ring"
        elif m in fdom:
            ricks_marks[m] = "fdot"
        elif m in bdom:
            ricks_marks[m] = "hdot"
    _write(os.path.join(out_dir, "fig_rickspace.tex"), emit("rickspace", ricks_marks))

    print(f"A={A} B={B}")
    print(f"r={len(M)} p={p} D={len(A)+len(B)-2*p}")
    print(f"forward-dominant={len(fdom)} backward-dominant={len(bdom)}")
    print(f"LCS = {''.join(A[i] for i, _ in chain)}")
    print("wrote: fig_myers.tex, fig_hs.tex, fig_ricktime.tex, fig_rickspace.tex")


def _write(path: str, text: str) -> None:
    with open(path, "w", encoding="utf-8") as f:
        f.write(text + "\n")
    print(f"  -> {path}")


if __name__ == "__main__":
    main()
