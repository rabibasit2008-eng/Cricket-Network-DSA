# Six Degrees of Cricket

> A C++17 player-network analyzer built from hand-made data structures (`LinkedList`, `HashTable`, `Graph`, `Queue`, `MaxHeap`) with raw pointers, manual memory management, and **zero STL containers** in Components 1–4.

**Course:** CS-250 Data Structures & Algorithms · BSAI-2K25-A · Fall 2026 · SEECS, NUST  
**Domain:** Domain A — Social / Interest Network

---

## Table of Contents

- [Overview & Edge Definition](#overview--edge-definition)
- [Team & Roles](#team--roles)
- [System Architecture](#system-architecture)
- [Dataset & Fixtures](#dataset--fixtures)
- [Quick Start (Build, Test & Demo)](#quick-start-build-test--demo)
- [Interactive CLI & Demo Walkthrough](#interactive-cli--demo-walkthrough)
- [Complexity Summary](#complexity-summary)
- [Repository Layout](#repository-layout)
- [Coding Conventions](#coding-conventions)
- [Documentation & Tracking](#documentation--tracking)

---

## Overview & Edge Definition

**Six Degrees of Cricket** loads international cricketer records and match co-appearance relationships from CSV files, indexes them in memory without duplicating records, and answers console queries:

- **Player Lookup (`HashTable` vs `LinkedList`):** Resolve any player by ID in `O(1)` average time and verify pointer equality with the primary store.
- **Reachability (`Graph` + `BFS` / `DFS`):** Find every player connected to a starting player through chains of shared matches.
- **Shortest Chain (`Graph::shortestChain`):** Compute the minimum number of match links and the exact player-to-player path between two cricketers.
- **Top-K Leaderboard (`MaxHeap`):** Rank the most-capped ODI players using a bottom-up `O(n)` max-heap (ties broken deterministically by lower player ID).

**Edge Definition:** An undirected, unweighted edge joins two players if they appeared in the same listed match. Self-loops are rejected, and repeated edges between the same pair are reported and skipped on load.

---

## Team & Roles

| Role | Member | Ownership |
|---|---|---|
| **1. Storage** | Mohad Aamir Chaudhry | `LinkedList`, `CSVLoader`, unit tests (`test_linkedlist`) |
| **2. Validation & Lookup** | Muhammad Rabi Basit | `HashTable`, CSV validation counters, `tools/` timing benchmark, `test_hashtable` |
| **3. Smart Feature** | Fatima Tuz Zahra | `MaxHeap` (Track A), `test_heap`, feature complexity analysis |
| **4. Graph & Data** | Adeena | Real dataset (`players.csv`, `edges.csv`), `expected_answers.txt`, `Queue`, `Graph`, `test_queue`, `test_graph` |
| **5. Test & Integration** | Laiba Naeem | `test_loader`, `integration_test`, `main.cpp`, build verification, report & slides |

---

## System Architecture

All four data structures operate over **one shared record store**:

```text
data/players.csv ─┐
                  ├─► CSVLoader (validation) ─► LinkedList (sole owner of Node*)
data/edges.csv   ─┘                                  │
                                ┌────────────────────┼────────────────────┐
                                ▼                    ▼                    ▼
                            HashTable             MaxHeap               Graph
                         (Node* buckets)       (Node* array)     (vertex index adj)
                          hash = id % M      key = odiMatches       backed by Queue
```

- `LinkedList` allocates and owns every `Node` (`Record rec`, `int index`, `Node* next`) and frees them in `~LinkedList()`.
- `HashTable` (`autoResize = false` by default so `HashTable(3)` keeps forced collisions deterministic; enabled in `main.cpp` via `HashTable(79, true)` to rehash to the next prime when load factor exceeds `0.75`), `MaxHeap`, and `Graph` never copy `Record` structs and never `delete` list nodes.
- Copy constructors and assignment operators are `private` on every owning class to prevent accidental double-free bugs.

---

## Dataset & Fixtures

- **Real dataset (`data/players.csv`, `data/edges.csv`):** `39` international cricketers (`IDs 1–39`, verified against ESPNcricinfo on 7 December 2026) connected by `235` unique undirected edges across 6 real international matches:
  1. India vs Pakistan — ICC Champions Trophy ODI (23 Feb 2025, Dubai)
  2. India vs Pakistan — Men's T20 Asia Cup Super Four (21 Sep 2025, Dubai)
  3. India vs Sri Lanka — ICC Cricket World Cup Final (2 Apr 2011, Mumbai)
  4. Australia vs Sri Lanka — ICC Cricket World Cup Pool A (8 Mar 2015, Sydney)
  5. Australia vs England — ICC Cricket World Cup Semi-Final (11 Jul 2019, Birmingham)
  6. England vs New Zealand — ICC Cricket World Cup Final (14 Jul 2019, Lord's)
- **Reachability highlights:** From ID `7` (Babar Azam), `36` players (`IDs 1–36`) are reachable, with a 5-link shortest chain to ID `35` (Kane Williamson). IDs `37` (Wasim Akram), `38` (Brian Lara), and `39` (Rashid Khan) are isolated (`-1` unreachable).
- **Synthetic edge-case fixtures (`data/fixtures/`):**
  - `empty/` — header-only files (`0` players, `0` edges)
  - `single/` — `1` player, `0` edges
  - `triangle/` — `3` players forming a 3-cycle (`3` edges)
  - `bad_records/` — duplicate player ID rejection check
  - `bad_edges/` — unknown ID, self-loop, and repeated-edge checks

---

## Quick Start (Build, Test & Demo)

Run all commands from the repository root (`cricket-network`).

### Windows (PowerShell + `g++`)

```powershell
# Run STL check, compile cricket.exe + all 7 test suites, and run --demo
powershell -ExecutionPolicy Bypass -File scripts/verify.ps1

# Also build and run the -O2 HashTable vs LinkedList timing benchmark
powershell -ExecutionPolicy Bypass -File scripts/verify.ps1 -Bench
```

### Linux / WSL / MSYS2 (`make`)

```bash
make stl-check   # Must print only: stl-check: clean
make build       # Sanitizer build (-Wall -Wextra -fsanitize=address,undefined) -> ./cricket
make test        # Build and run all 7 unit/integration test suites with sanitizers
make bench       # -O2 build (no sanitizers) -> ./build/generate_data & ./build/benchmark
./build/benchmark
```

> **Note:** On Windows MinGW-W64 (`g++ 16.1.0`), `libasan`/`libubsan` are not bundled, so `scripts/verify.ps1` compiles with `-std=c++17 -Wall -Wextra -g` (zero warnings) while `Makefile` retains `-fsanitize=address,undefined` for Linux/WSL verification.

### Running Individual Executables (after building)

```powershell
.\build\test_linkedlist.exe    # 4/4 checks
.\build\test_hashtable.exe     # 5/5 checks (incl. forced collision & auto-resize)
.\build\test_queue.exe         # 4/4 checks
.\build\test_graph.exe         # 7/7 checks (incl. 200k-node iterative DFS & 30k-edge star)
.\build\test_heap.exe          # 5/5 checks
.\build\test_loader.exe        # 6/6 checks
.\build\integration_test.exe   # End-to-end checks against data/ and expected_answers.txt
```

---

## Interactive CLI & Demo Walkthrough

```powershell
.\build\cricket.exe --demo     # Run the full 5-minute demo non-interactively
.\build\cricket.exe            # Launch interactive console menu
.\build\cricket.exe --players data/fixtures/triangle/players.csv --edges data/fixtures/triangle/edges.csv
```

**Interactive menu options:**
1. Look up player by ID (`HashTable` vs `LinkedList` pointer check)
2. Forced hash collision demo (`HashTable(tableSize = 3)`)
3. Reachable players from a starting ID (`BFS` list + `DFS` count)
4. Shortest chain between two player IDs (`Graph::shortestChain`)
5. Top-`K` most-capped ODI players (`MaxHeap::topK`)
6. Validation demo (`data/fixtures/bad_records` & `bad_edges`)
7. Run full 5-minute demo
0. Exit

---

## Complexity Summary

| Component | Operation | Best | Average | Worst |
|---|---|---|---|---|
| **LinkedList** | `insertTail` / `findById` | `Θ(1)` / `Ω(1)` | `Θ(1)` / `Θ(n)` | `Θ(1)` / `O(n)` |
| **HashTable** | `insert` & `find` (`id % tableSize`) | `Ω(1)` | `Θ(1)` | `O(n)` |
| **Graph** | `bfs` / `dfs` / `shortestChain` | `O(V + E)` | `O(V + E)` | `O(V + E)` |
| **Graph** | `hasEdge` / `addEdge` | `Ω(1)` | `Θ(min(deg(a), deg(b)))` | `O(min(deg(a), deg(b)))` |
| **MaxHeap** | `buildFrom` / `extractMax` / `topK` | `Θ(n)` / `Ω(1)` / `O(n + K log n)` | `Θ(n)` / `O(log n)` / `O(n + K log n)` | `Θ(n)` / `O(log n)` / `O(n + K log n)` |

See [docs/report/report.md](docs/report/report.md) for full justifications, alternative trade-offs, and `-O2` empirical benchmark results (`1,000` to `16,000` records).

---

## Repository Layout

```text
cricket-network/
├── Makefile                        # Linux/WSL build, sanitizer tests, stl-check, bench
├── README.md                       # Project guide and coding conventions
├── data/
│   ├── players.csv                 # 39 real cricketers (columns follow src/record.h)
│   ├── edges.csv                   # 235 undirected match edges
│   └── fixtures/                   # 5 synthetic test sets (empty, single, triangle, bad_records, bad_edges)
├── docs/
│   ├── CHECKLIST.md                # Requirement & submission status tracker
│   ├── expected_answers.txt        # Hand-computed ground truth for tests
│   ├── report/report.md            # Design report, complexity, benchmark & attribution
│   └── slides/slides.md            # Presentation outline for demo/viva
├── scripts/
│   └── verify.ps1                  # One-command Windows build, STL check, test & demo runner
├── src/
│   ├── record.h                    # Shared Record struct
│   ├── LinkedList.h / .cpp         # Component 1: primary record store
│   ├── CSVLoader.h / .cpp          # CSV parser (BOM/CRLF/quotes) & LoadReport validator
│   ├── HashTable.h / .cpp          # Component 2: separate-chaining Node* index
│   ├── Queue.h / .cpp              # Hand-built linked queue for BFS
│   ├── Graph.h / .cpp              # Component 3: adjacency list + BFS/DFS/shortestChain
│   ├── MaxHeap.h / .cpp            # Component 4 (Track A): bottom-up max-heap of Node*
│   └── main.cpp                    # CLI menu & --demo driver
├── tests/
│   ├── test_linkedlist.cpp         # 4 unit tests
│   ├── test_hashtable.cpp          # 5 unit tests (incl. forced collision & auto-resize)
│   ├── test_queue.cpp              # 4 unit tests
│   ├── test_graph.cpp              # 7 unit tests (incl. 200k-node DFS & 30k-edge star)
│   ├── test_heap.cpp               # 5 unit tests (incl. tie-break & non-destructive topK)
│   ├── test_loader.cpp             # 6 fixture & malformed/BOM/quoted CSV tests
│   └── integration_test.cpp        # End-to-end verification on real dataset
└── tools/
    ├── generate_data.cpp           # Synthetic CSV generator (N = 1000..16000)
    └── benchmark.cpp               # HashTable vs LinkedList lookup timing comparison
```

---

## Coding Conventions

- **Standard & warnings:** C++17 compiled with `-std=c++17 -Wall -Wextra` (zero warnings, verified clean under `-Wpedantic -Wshadow`).
- **No STL containers in Components 1–4:** `std::string` and standard streams (`iostream`, `fstream`, `sstream`) are allowed; `vector`, `list`, `forward_list`, `deque`, `stack`, `queue`, `priority_queue`, `map`, `multimap`, `unordered_map`, `unordered_multimap`, `set`, `multiset`, `unordered_set`, `unordered_multiset`, `array`, `bitset`, `valarray`, `flat_map`, `flat_set`, and `span` are all blocked by `stl-check` inside `src/`.
- **Naming & formatting:** `PascalCase` for class files/names (`LinkedList.h`/`.cpp`), lowercase `record.h` for the shared struct, `camelCase` for methods and variables, `ALL_CAPS` `#ifndef` header guards, and 4-space indentation.
- **Memory hygiene:** Raw pointers only; every `new` / `new[]` is paired with `delete` / `delete[]` in the owning destructor or local scope. Never commit binaries or `build/`.

---

## Documentation & Tracking

- **Design Report:** [docs/report/report.md](docs/report/report.md)
- **Presentation Slides:** [docs/slides/slides.md](docs/slides/slides.md)
- **Hand-Computed Expected Answers:** [docs/expected_answers.txt](docs/expected_answers.txt)
- **Submission & Viva Tracker:** [docs/CHECKLIST.md](docs/CHECKLIST.md)
