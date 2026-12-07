# Six Degrees of Cricket
CS-250 semester project (Domain A), BSAI-2K25-A, Fall 2026, SEECS NUST.
A player-network analyzer in C++ built from hand-made data structures (raw pointers, no STL containers in Components 1-4).

## Team and roles
| Role | Name | Owns |
|---|---|---|
| 1 Storage | Mohad Aamir Chaudhry | LinkedList, CSVLoader |
| 2 Validation and lookup | Muhammad Rabi Basit | HashTable, validation, timing |
| 3 Smart feature | Fatima Tuz Zahra | MaxHeap, feature report section |
| 4 Graph and data | Adeena | dataset, Graph, Queue, BFS/DFS |
| 5 Test and integration | Laiba Naeem | tests/, sanitizer builds, report |

## Edge definition (write once, do not change)
An undirected, unweighted edge joins two players who took part in the same listed match. No self-loops. A repeated edge between the same pair is reported and skipped (team convention).

## Layout
- `src/` components (`.h` + `.cpp` each) and `main.cpp`
- `tests/` unit tests (one file per component, plus `test_loader.cpp`) and `integration_test.cpp`
- `data/players.csv`, `data/edges.csv`: the real dataset (columns follow `src/record.h`)
- `data/fixtures/<name>/players.csv` + `edges.csv`: edge-case sets (`empty`, `single`, `triangle`, `bad_records`, `bad_edges`). Synthetic players only.
- `tools/` data generator and timing benchmark
- `docs/` expected answers, `report/`, `slides/`

## Build and test
```
make build       # sanitizer build -> ./cricket
make test        # all tests, sanitizer build
make stl-check   # must print only "stl-check: clean"
make bench       # -O2, NO sanitizers, for the timing comparison
```
Never commit binaries or `build/`.

## Branches and tags
One branch per role, merged by reviewed pull request. Tags: kickoff, checkpoint-1, checkpoint-2, checkpoint-3, final-submission.
