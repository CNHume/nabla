#!/usr/bin/env python3
"""Map nabla's genome-scale feasibility boundary.

For each (build, algorithm, length) in the product of --builds, --algos, and
--lengths, generate a near-identical pair (a single midpoint substitution when
--rate 0, otherwise a mutation at --rate) and measure peak RSS and wall time.

Every run uses -X (Compare All, so the full sequence is tabled) and -l
(length-only).  Each nabla process is wrapped in `ulimit -v <mem-limit>` so
that exceeding the memory budget fails cleanly (malloc fails -> abort) instead
of invoking the OOM killer; such a run is reported as "OOM".  A sweep that
does not finish within --timeout is reported as "TIMEOUT".

A cell of "ok" is therefore feasible within the given memory and time budgets.
"""
import argparse
import os
import random
import subprocess
import time

BUILDS = {"32": "cli/build/nabla", "64": "cli/build64/nabla64"}
ALGOS = {"Ad": "Myers", "As": "RickSpace", "At": "RickTime", "Aa": "Auto"}
DEVNULL = subprocess.DEVNULL


def load_base(path, n):
    with open(path) as f:
        seq = "".join(line.strip().upper() for line in f if not line.startswith(">"))
    # Skip a leading gap (chr21.seq begins with a 5 Mbp run of N); a
    # single-symbol base would make the substitution mutation ill-defined.
    seq = seq.lstrip("N")
    return (seq * ((n + len(seq) - 1) // len(seq)))[:n]


def mutate(seq, rate, rng):
    alphabet = sorted(set(seq)) or list("ACGT")
    out = bytearray()
    for ch in seq:
        if rng.random() < rate:
            op = rng.random()
            if op < 0.6:                              # substitution
                out.append(ord(rng.choice([c for c in alphabet if c != ch])))
            elif op < 0.8:                            # deletion
                continue
            else:                                     # insertion
                out.append(ord(rng.choice(alphabet)))
                out.append(ord(ch))
        else:
            out.append(ord(ch))
    return out.decode()


def measure(nabla, flag, fa, fb, timeout, mem_limit_gb):
    cmd = ["bash", "-c",
           f"ulimit -v {int(mem_limit_gb * 1024 * 1024)}; exec \"$@\"",
           "--", nabla, "-T", flag, "-X", "-l", fa, fb]
    p = subprocess.Popen(cmd, stdout=DEVNULL, stderr=DEVNULL)
    peak = 0
    t0 = time.time()
    status = "ok"
    while True:
        time.sleep(0.2)
        try:
            with open(f"/proc/{p.pid}/status") as f:
                for line in f:
                    if line.startswith("VmHWM:"):
                        peak = max(peak, int(line.split()[1]))
                        break
        except (FileNotFoundError, ProcessLookupError):
            break
        rc = p.poll()
        if rc is not None:
            if rc != 0:
                status = "OOM"
            break
        if time.time() - t0 > timeout:
            p.terminate()
            status = "TIMEOUT"
            break
    p.wait()
    return peak // 1024, time.time() - t0, status


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--lengths", type=int, nargs="+",
                    default=[1_000_000, 4_000_000, 16_000_000, 46_000_000,
                             100_000_000, 250_000_000, 500_000_000, 1_000_000_000])
    ap.add_argument("--builds", nargs="+", choices=["32", "64"], default=["32", "64"])
    ap.add_argument("--algos", nargs="+", choices=list(ALGOS), default=list(ALGOS))
    ap.add_argument("--rate", type=float, default=0.0,
                    help="0 = single substitution (memory ceiling); >0 = edit rate (time envelope)")
    ap.add_argument("--timeout", type=float, default=120.0)
    ap.add_argument("--mem-limit", type=float, default=12.0,
                    help="memory budget in GiB (ulimit -v); OOM beyond this")
    ap.add_argument("--base", default="data/ecoli_mg1655.seq")
    args = ap.parse_args()

    for build in args.builds:
        nabla = os.path.abspath(BUILDS[build])
        print(f"\n=== {build}-bit  rate={args.rate}  mem-limit={args.mem_limit:.0f}GiB  "
              f"timeout={args.timeout:.0f}s ===")
        print("length".ljust(12) + "".join(ALGOS[a].ljust(18) for a in args.algos))
        for n in args.lengths:
            rng = random.Random(7)
            base = load_base(args.base, n)
            if args.rate == 0:
                mid = n // 2
                rep = "C" if base[mid] != "C" else "G"
                mutated = base[:mid] + rep + base[mid + 1:]
            else:
                mutated = mutate(base, args.rate, rng)
            fa = "/tmp/base.fa"
            fb = "/tmp/mut.fa"
            with open(fa, "w") as f:
                f.write(base)
            with open(fb, "w") as f:
                f.write(mutated)
            cells = []
            for a in args.algos:
                peak, wall, status = measure(
                    nabla, "-" + a, fa, fb, args.timeout, args.mem_limit)
                cells.append(f"{peak:5d}M {wall:5.0f}s {status}".ljust(18))
            print(f"{n:>11,}".ljust(12) + "".join(cells))
            del base, mutated


if __name__ == "__main__":
    main()
