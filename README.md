# nabla

[![install with bioconda](https://img.shields.io/badge/install%20with-bioconda-brightgreen.svg?style=flat)](https://bioconda.github.io/recipes/nabla/README.html)
[![DOI](https://zenodo.org/badge/DOI/10.5281/zenodo.24474948.svg)](https://doi.org/10.5281/zenodo.24474948)

`nabla` finds the **Longest Common Subsequence (LCS)** of two input files.
It supports explicit choice among four LCS algorithms; and will select the fastest
algorithm automatically, based on analysis of the inputs.

| Algorithm | Switch | Regime |
|---|---|---|
| Myers (1986) | `-Ad` | near-identical input (small edit distance `D`) |
| Hunt-Szymanski (1977) | `-Am` | sparse matches (small match count `r`) |
| RickSpace (2000) | `-As` | linear-space fallback, never exhausts memory |
| RickTime (1995) | `-At` | dense match count, fastest find |
| Automatic | `-Aa` | the default; probes and routes to the winner |

Automatic dispatch: `D ≤ 2000 → Myers`; else `r ≤ 100·min(m,n) →
Hunt-Szymanski`; else dense and length-only → RickTime; else dense and
reconstruction → RickSpace.

`nabla` reads FASTA (`-F`) sequences, and emits SAM CIGAR alignments (`-G`);
so it works on nucleotide/protein sequences, in addition to text or records.

## Install

[Miniforge](https://github.com/conda-forge/miniforge) is the simple, direct way to get `conda`.  (Miniconda also works.)  Configure the channels, after installing it:

```
conda config --add channels conda-forge
conda config --add channels bioconda
conda config --set channel_priority strict
```

Then install:

```
conda install -c bioconda nabla
```

This installs both `nabla` and `nabla64`.  The localized man pages are installed
from the first release whose tarball ships them.

> **Platform:** bioconda builds only for Linux (`linux-64`) and macOS
> (`osx-64`/`osx-arm64`).  On Windows, install conda inside
> [WSL2](https://learn.microsoft.com/windows/wsl/install) and run the commands
> above there.

## Build

GNU make and a C++20 compiler:

```
make -C cli
```

The executable is `cli/build/nabla`.  A root-level `make` (or `make all`) builds
both variants: `cli/build/nabla` and `cli/build/nabla64`.

For inputs longer than 4,294,967,295 positions, a 64-bit variant is built, as follows:

```
make -C cli LENGTH_SIZE=64 BUILD_DIR=build64
```

which produces `cli/build64/nabla64`.  The 32-bit default handles up to 4,294,967,295 positions
(the human genome is ~3.1 billion); `nabla64` supports 64-bit positions, using twice the memory.

## Usage

```
nabla old.txt new.txt                  # line-by-line sequential output
nabla -t2 -W40 -y old.txt new.txt      # side-by-side parallel output
nabla -As -C -F a.fa b.fa              # FASTA genomes, linear space, matches
```

Run `nabla -h` for a usage synopsis, or read `man/nabla.1` — which is also
localized into 29 languages (see `man/README.md`).
Algorithm and performance details are presented in `Doc/`.

## Cite

> Hume, Christopher N. (2026). *nabla: Longest Common Subsequence (LCS) of two sequences or files*. Zenodo. https://doi.org/10.5281/zenodo.24474948

## License

LGPL-3.0-or-later.  See `LICENSE`.

## History

Originally maintained within [CNHume/Samples](https://github.com/CNHume/Samples) under `C++/LCS/`.
Beginning with v1.0.0 this repository is now the public home.
