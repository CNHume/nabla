#!/usr/bin/env python3
"""Measure nabla64 peak RSS and wall time on large inputs.

Generates a near-identical pair of length `--length` (a single base
substitution at the midpoint), runs each requested algorithm with -X
(Compare All, so the full sequence is tabled) in length-only mode, and
reports peak RSS (VmHWM) and wall time.  The near-identical input keeps the
O(p(n-p)) sweep trivial, so the run finishes at genome scale and the peak
RSS reflects the input + symbol-id + occurrence-index footprint.
"""
import argparse
import os
import subprocess
import time

ALGOS = [("-Ad", "Myers"), ("-As", "RickSpace"), ("-At", "RickTime"), ("-Aa", "Auto")]


def repeated(path, n):
    with open(path) as f:
        seq = "".join(line.strip().upper() for line in f if not line.startswith(">"))
    return (seq * ((n + len(seq) - 1) // len(seq)))[:n]


def measure(cmd, timeout):
    p = subprocess.Popen(cmd, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
    peak = 0
    t0 = time.time()
    finished = False
    while True:
        time.sleep(0.2)
        try:
            with open(f"/proc/{p.pid}/status") as f:
                for line in f:
                    if line.startswith("VmHWM:"):
                        peak = max(peak, int(line.split()[1]))
                        break
        except (FileNotFoundError, ProcessLookupError):
            finished = True
            break
        if p.poll() is not None:
            finished = True
            break
        if time.time() - t0 > timeout:
            p.terminate()
            break
    p.wait()
    return peak // 1024, time.time() - t0, finished


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--length", type=int, required=True)
    ap.add_argument("--base", default="data/chr21.seq")
    ap.add_argument("--nabla", default="cli/build64/nabla64")
    ap.add_argument("--timeout", type=float, default=60.0)
    ap.add_argument("--no-ricktime", action="store_true",
                    help="skip RickTime (its dense Index-width tables OOM beyond ~100 Mbp)")
    args = ap.parse_args()

    base = repeated(args.base, args.length)
    mid = args.length // 2
    rep = "C" if base[mid] != "C" else "G"
    mutated = base[:mid] + rep + base[mid + 1:]

    fa = "/tmp/base.fa"
    fb = "/tmp/mut.fa"
    with open(fa, "w") as f:
        f.write(base)
    with open(fb, "w") as f:
        f.write(mutated)

    algos = [a for a in ALGOS if not (args.no_ricktime and a[0] == "-At")]
    print(f"length={args.length:,}  (input pair {2 * args.length // (1024*1024):,} MB narrow)")
    for flag, name in algos:
        peak, wall, finished = measure(
            [args.nabla, "-T", flag, "-X", "-l", fa, fb], args.timeout)
        status = "ok" if finished else "TIMEOUT"
        print(f"  {name:10s} {flag:4s} peak={peak:6d} MB  wall={wall:8.1f}s  {status}")


if __name__ == "__main__":
    main()
