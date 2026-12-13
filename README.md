# Hubbard encoding: checker-verified mappings

The official task evaluates `L = 8` and `L = 16`. Only `submission/` is checker input.

| L | Qubits | JW baseline | Built-in record | Prior record (#43) | Submitted |
|---|---:|---:|---:|---:|---:|
| 8 | 128 | 2720 | 2127 | 2108 | **2108** |
| 16 | 512 | 19264 | 10336 | 10094 | **10084** |

The unmodified official checker returns `valid: true`, `L3`, score `35.275` (`check_output.txt`), matching #43 at `L = 8` (`2108`) and reducing `L = 16` by 10 Pauli weight units (`10094` → `10084`).

## Replay

Run in this directory with Python 3 and a C++17 compiler (`clang++` by default, or set `CXX`). No external Python packages are needed. Set `CHECKER` to the path of the official `hubbard-encoding-cost/tests/check.py`:

```sh
export CHECKER=/path/to/hubbard-encoding-cost/tests/check.py
python3 verify.py --jw
python3 generate.py
python3 verify.py
```

`generate.py` builds in a temporary directory and regenerates both files from the retained single-spin tree checkpoints `seed8.txt` and `seed16.txt`. It reflects the cheaper half at `L = 16`, doubles the spin block with parity, and searches the full tableau. The recorded files were reproduced with Apple clang 21.0.0 on arm64.

## Further search

```sh
mkdir -p scratch
clang++ -std=c++17 -O3 -pthread trees.cpp -o scratch/trees
clang++ -std=c++17 -O3 -pthread cliff.cpp -o scratch/cliff
scratch/trees 2 301 7 31
python3 mirror.py seed16.txt
ANNEAL=1 scratch/cliff 8 1 seed8.txt scratch/block8 1000 311
scratch/cliff 8 2 scratch/block8 scratch/full8 20 17
python3 junctions.py seed8.txt | SIX=1 scratch/cliff 8 1 seed8.txt scratch/six8 0 1
```

`trees` takes the number of workers for L=8, cycles, total workers (at most eight), and last seed. The other workers handle L=16. Seeds start at 11. Set `STAR=1` to initialize four quadrants. `cliff` takes L, spin count, single-block input, output, sweep count, and RNG seed. `FOUR=1` and `FIVE=1` add exact local searches on selected groups. `SIX=1` reads six-index groups for a single L=8 block. `combine.py` is an experimental L=8 half recombiner; `nonlocal.cpp` scans four-Majorana transvections on a single L=8 block. Verify any new final pair independently.

See `Proof.md` for the validity argument and `log.md` for the search history.
