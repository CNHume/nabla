#!/usr/bin/env python3
# anchored_lcs.py — Anchored LCS of human-vs-chimp chr21 via the liftOver chain.
#
# The full human-vs-chimp chr21 comparison is O(p(n-p)) ~ 4.6e14 (~22 days) for
# the Rick engines because p ~ 33 M and n-p ~ 13.5 M — and (n-p) is dominated by
# the raw length difference (human chr21 is ~13.5 Mbp longer than chimp chr21),
# not by the ~1.2% point divergence.
#
# The panTro6ToHg38 liftOver chain already localizes that difference: it splits
# chr21 into 54,207 near-exact ungapped blocks (32.3 Mbp aligned) separated by
# gaps (the indels).  Anchoring on the chain therefore turns one O(p(n-p))
# problem into ~54 K small near-identical subproblems:
#
#   p = sum(block matches) + sum(gap LCS)   ;   D = m + n - 2p
#
# Blocks are ungapped equal-length alignments, so their LCS is just the number
# of matching positions (direct comparison).  Gaps are the divergent regions
# and are computed exactly (small gaps via a Python Myers; large ones via nabla
# -Ad -l).
#
# Requires the (gitignored) external data: data/external/ptr21_chr21.fa and
# data/external/chains_chr21.pkl (see data/README.md -> Sources).  chr21.seq is
# the header-free human chr21 (regenerated from the Sources table).
#
# Result (unflanked, 2026-12-18, 16 GB / 8-core host): D = 16,200,128 in ~4 min.
# The ~2.8% over-count vs. a direct window measurement is the chain's
# block/gap boundary granularity; a flanking margin would reduce it toward 0.

import pickle
import re
import subprocess
import sys
import time


def lcs_dp(a, b):
    """Exact LCS length for small segments (rolling-row DP)."""
    if not a or not b:
        return 0
    if len(a) < len(b):
        a, b = b, a
    prev = [0] * (len(b) + 1)
    for ca in a:
        cur = [0] * (len(b) + 1)
        p = prev
        for j, cb in enumerate(b):
            cur[j + 1] = p[j] + 1 if ca == cb else (p[j + 1] if p[j + 1] >= cur[j] else cur[j])
        prev = cur
    return prev[-1]


def nabla_lcs(a, b):
    """Exact LCS length via nabla Myers length-only."""
    with open('/tmp/anchored_a.seq', 'w') as f:
        f.write(a)
    with open('/tmp/anchored_b.seq', 'w') as f:
        f.write(b)
    r = subprocess.run(
        ['cli/build64/nabla64', '-T', '-Ad', '-l', '/tmp/anchored_a.seq', '/tmp/anchored_b.seq'],
        capture_output=True, text=True, timeout=600)
    m = re.search(r'LCS Length = ([0-9,]+)', r.stderr + r.stdout)
    if not m:
        sys.exit('nabla LCS parse failed: ' + r.stderr)
    return int(m.group(1).replace(',',))


def main():
    human = open('data/chr21.seq').read().strip().upper()
    chimp = ''.join(l for l in open('data/external/ptr21_chr21.fa').read().splitlines()
                    if not l.startswith('>')).upper()
    chains = pickle.load(open('data/external/chains_chr21.pkl', 'rb'))
    # In this pickle (as used by the block-walking lift): t = chimp, q = human.
    dom = max(chains, key=lambda c: c[2] - c[1])
    (tN, tS, tE, strand, qN, qS, qE, blocks) = dom

    t0 = time.time()
    p = 0
    hp, cp = qS, tS                      # human pos, chimp pos
    for (size, dt, dq) in blocks:
        # block: human[hp:hp+size] vs chimp[cp:cp+size] (ungapped equal length)
        a = human[hp:hp + size]
        b = chimp[cp:cp + size]
        p += sum(1 for x, y in zip(a, b) if x == y)
        hp += size
        cp += size
        # gap: human[hp:hp+dq] vs chimp[cp:cp+dt]
        hg = human[hp:hp + dq]
        cg = chimp[cp:cp + dt]
        if hg and cg:
            p += lcs_dp(hg, cg) if len(hg) * len(cg) <= 2_000_000 else nabla_lcs(hg, cg)
        hp += dq
        cp += dt

    m, n = len(human), len(chimp)
    print(f'FULL chr21 (anchored): p = {p:,}  D = {m + n - 2 * p:,}')
    print(f'  (m = {m:,}, n = {n:,})  elapsed {time.time() - t0:.1f}s')


if __name__ == '__main__':
    main()
