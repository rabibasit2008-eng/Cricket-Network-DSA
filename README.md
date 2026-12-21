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

**Input files (handout §6):**

| File | Header / columns |
|---|---|
| `data/players.csv` | `id,name,country,role,odiMatches,odiRuns,battingAvg,odiWickets` (same order as `src/record.h`) |
| `data/edges.csv` | `source_id,target_id[,weight]` (weight optional and ignored: unweighted graph) |

On load, the program **rejects and reports** (on stderr, with line numbers, and as counts in the summary) duplicate record IDs, edges to unknown IDs, self-loops, repeated edges and malformed rows.

---

## Team & Roles

| Role | Member | Reg. No | Ownership |
|---|---|---|---|
| **1. Storage** | Mohad Aamir Chaudhry | 569717 | `LinkedList`, `CSVLoader`, unit tests (`test_linkedlist`) |
| **2. Validation & Lookup** | Muhammad Rabi Basit | 572945 | `HashTable`, CSV validation counters, `tools/` timing benchmark, `test_hashtable` |
| **3. Smart Feature** | Fatima Tuz Zahra | 548819 | `MaxHeap` (Track A), `test_heap`, feature complexity analysis |
| **4. Graph & Data** | Adeena | 545474 | Real dataset (`players.csv`, `edges.csv`), `expected_answers.txt`, `Queue`, `Graph`, `test_queue`, `test_graph` |
| **5. Test & Integration** | Laiba Naeem | 552001 | `test_loader`, `integration_test`, `main.cpp`, build verification, report & slides |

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

- **Real dataset (`data/players.csv`, `data/edges.csv`, `data/matches.csv`):** `60` international cricketers connected by `429` unique undirected edges across 7 real international matches. `IDs 1–39` were verified against ESPNcricinfo on 7 December 2026; `IDs 40–60` and match 7 were added on 21 December 2026 using Wikipedia career stats and published scorecards.
  1. India vs Pakistan — ICC Champions Trophy ODI (23 Feb 2025, Dubai)
  2. India vs Pakistan — Men's T20 Asia Cup Super Four (21 Sep 2025, Dubai)
  3. India vs Sri Lanka — ICC Cricket World Cup Final (2 Apr 2011, Mumbai)
  4. Australia vs Sri Lanka — ICC Cricket World Cup Pool A (8 Mar 2015, Sydney)
  5. Australia vs England — ICC Cricket World Cup Semi-Final (11 Jul 2019, Birmingham)
  6. England vs New Zealand — ICC Cricket World Cup Final (14 Jul 2019, Lord's)
  7. New Zealand vs South Africa — ICC Cricket World Cup Semi-Final (24 Mar 2015, Auckland)
- **Match list (`data/matches.csv`):** `match_id,title,date,venue,player_ids` (IDs separated by spaces). It is only used to say which match links two players; the graph still comes from `edges.csv`. `integration_test` checks that the two files agree on every pair.
- **Reachability highlights:** From ID `7` (Babar Azam), `57` players (`IDs 1–36` and `40–60`) are reachable, with a 5-link shortest chain to ID `35` (Kane Williamson) and a 6-link chain to ID `54` (AB de Villiers). IDs `37` (Wasim Akram), `38` (Brian Lara), and `39` (Rashid Khan) are isolated (`-1` unreachable).
- **Synthetic edge-case fixtures (`data/fixtures/`):**
  - `empty/` — header-only files (`0` players, `0` edges)
  - `single/` — `1` player, `0` edges
  - `triangle/` — `3` players forming a 3-cycle (`3` edges)
  - `bad_records/` — duplicate player ID rejection check
  - `bad_edges/` — unknown ID, self-loop, and repeated-edge checks

---

## Quick Start (Build, Test & Demo)

Run all commands from the repository root (the folder containing this README).

### Windows (PowerShell + `g++`)

```powershell
# STL check, -Wall -Wextra -Werror build of cricket.exe + all 8 test suites, and --demo
powershell -ExecutionPolicy Bypass -File scripts/verify.ps1

# Everything: also the ASan/UBSan/LSan build + tests in WSL, and the -O2 timing benchmark
powershell -ExecutionPolicy Bypass -File scripts/verify.ps1 -Sanitize -Bench
```

### Linux / WSL / MSYS2 (`make`)

```bash
make all         # stl-check + sanitizer build + all 8 test suites + --demo (the full self-check)
make stl-check   # Must print only: stl-check: clean
make build       # -Wall -Wextra -fsanitize=address,undefined -fno-sanitize-recover=all -> ./cricket
make test        # Build and run all 8 test suites with sanitizers (any ASan/UBSan/LSan error fails)
make bench       # -O2 build (no sanitizers) -> ./build/generate_data & ./build/benchmark
./build/benchmark
```

> **Note:** MinGW-W64 on Windows does not ship `libasan`/`libubsan`, so the native Windows build uses `-Wall -Wextra -Werror`, and `verify.ps1 -Sanitize` runs the Makefile's sanitizer pipeline inside WSL (Ubuntu) on a scratch copy of the repo. Last result: 8/8 suites and `--demo` pass with no ASan, UBSan or LeakSanitizer reports.

### Running Individual Executables (after building)

```powershell
.\build\test_linkedlist.exe    # 4/4 checks
.\build\test_hashtable.exe     # 6/6 checks (incl. forced collision & auto-resize)
.\build\test_queue.exe         # 4/4 checks
.\build\test_graph.exe         # 9/9 checks (incl. hand-computed BFS set, isolated vertex, 200k-node DFS)
.\build\test_heap.exe          # 6/6 checks (incl. hand-computed Top-5)
.\build\test_loader.exe        # 8/8 checks (incl. real dataset counts and the match list)
.\build\test_edge_cases.exe    # the 5 required edge cases (handout §9), end-to-end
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
1. List all players (`LinkedList` traversal)
2. Look up player by ID (`HashTable` vs `LinkedList` pointer check)
3. Forced hash collision demo (`HashTable(tableSize = 3)`, prints each bucket)
4. Reachable players from a starting ID (BFS order + DFS order)
5. Shortest chain between two player IDs (`Graph::shortestChain`, BFS parent pointers), naming the match behind each link
6. Top-`K` most-capped ODI players (`MaxHeap::topK`)
7. Validation demo (`data/fixtures/bad_records` & `bad_edges`)
8. Run full 5-minute demo
0. Exit

**5-minute demo script (project plan §8):**

| Step | Shows | Role |
|---|---|---|
| 1 | Load `players.csv` + `edges.csv`, then `bad_records` / `bad_edges`; each rejection is reported | 2 |
| 2 | The list holds all 60 players; a lookup by ID through the hash returns the same node as the list | 1, 2 |
| 3 | Forced collision in `HashTable(3)`: IDs 1, 4, 7, 10 in bucket 1, all retrievable | 2 |
| 4 | Top-5 most-capped players | 3 |
| 5 | BFS reachable set from Babar Azam (7), shortest chains 7 → 35 and 7 → 54 with the match behind each link, and 7 → 37 unreachable | 4 |
| 6 | Test suite under the sanitizer build: `powershell -ExecutionPolicy Bypass -File scripts/verify.ps1 -Sanitize -SkipDemo` | 5 |

Steps 1–5 are `cricket.exe --demo` (or menu option 8).

---

## Complexity Summary

| Component | Operation | Best | Average | Worst |
|---|---|---|---|---|
| **LinkedList** | `insertTail` / `findById` | `Θ(1)` / `Θ(1)` | `Θ(1)` / `Θ(n)` | `Θ(1)` / `Θ(n)` |
| **HashTable** | `insert` & `find` (`id % tableSize`) | `Θ(1)` | `Θ(1 + α)` | `Θ(n)` (all keys in one chain) |
| **Graph** | `bfs` / `dfs` / `shortestChain` | `Θ(V)` | `Θ(V + E)` | `Θ(V + E)` |
| **Graph** | `hasEdge` / `addEdge` | `Θ(1)` | `Θ(min(deg(a), deg(b)))` | `Θ(min(deg(a), deg(b)))` |
| **MaxHeap** | `buildFrom` / `extractMax` / `topK` | `Θ(n)` / `Θ(1)` / `Θ(n)` | `Θ(n)` / `Θ(log n)` / `Θ(n + K log n)` | `Θ(n)` / `Θ(log n)` / `Θ(n + K log n)` |

See [docs/report/report.md](docs/report/report.md) for full justifications, alternative trade-offs, and `-O2` empirical benchmark results (`1,000` to `16,000` records).

---

## Repository Layout

```text
Cricket-Network-DSA/
├── Makefile                        # Linux/WSL build, sanitizer tests, stl-check, bench
├── README.md                       # Project guide and coding conventions
├── data/
│   ├── players.csv                 # 60 real cricketers (columns follow src/record.h)
│   ├── edges.csv                   # 429 undirected match edges (source_id,target_id)
│   ├── matches.csv                 # 7 real matches and who played in them (explains each link)
│   └── fixtures/                   # 5 synthetic test sets (empty, single, triangle, bad_records, bad_edges)
├── docs/
│   ├── CHECKLIST.md                # Requirement & submission status tracker
│   ├── expected_answers.txt        # Hand-computed ground truth for tests
│   ├── report/report.md, report.pdf # Design report, complexity, benchmark & attribution
│   └── slides/slides.pptx, slides.pdf # Presentation slides (pptx for presenting, pdf for submission)
├── scripts/
│   └── verify.ps1                  # One-command Windows build, STL check, tests, demo (+ -Sanitize via WSL, -Bench)
├── src/
│   ├── record.h                    # Shared Record struct
│   ├── LinkedList.h / .cpp         # Component 1: primary record store
│   ├── CSVLoader.h / .cpp          # CSV parser (BOM/CRLF/quotes) & LoadReport validator
│   ├── HashTable.h / .cpp          # Component 2: separate-chaining Node* index
│   ├── Queue.h / .cpp              # Hand-built linked queue for BFS
│   ├── Graph.h / .cpp              # Component 3: adjacency list + BFS/DFS/shortestChain
│   ├── MatchList.h / .cpp          # Hand-built list of matches: which match links two players
│   ├── MaxHeap.h / .cpp            # Component 4 (Track A): bottom-up max-heap of Node*
│   └── main.cpp                    # CLI menu & --demo driver
├── tests/
│   ├── check.h                     # CHECK macro (never compiled out, prints failing expression)
│   ├── test_linkedlist.cpp         # 4 unit tests
│   ├── test_hashtable.cpp          # 6 unit tests (incl. forced collision & auto-resize)
│   ├── test_queue.cpp              # 4 unit tests
│   ├── test_graph.cpp              # 9 unit tests (incl. hand-computed BFS, isolated vertex, 200k-node DFS)
│   ├── test_heap.cpp               # 6 unit tests (incl. hand Top-5, tie-break, non-destructive topK)
│   ├── test_loader.cpp             # 8 tests: fixtures, real dataset counts, match list, malformed/BOM/quoted CSV
│   ├── test_edge_cases.cpp         # the 5 required §9 edge cases across all components
│   └── integration_test.cpp        # End-to-end verification on real dataset
└── tools/
    ├── synthetic.h                 # The one synthetic-record generator (shared)
    ├── generate_data.cpp           # Writes N synthetic records as CSV
    └── benchmark.cpp               # 10,000 near-worst-case lookups: hash vs list scan, N = 1000..16000
```

---

## Coding Conventions

- **Standard & warnings:** C++17 compiled with `-std=c++17 -Wall -Wextra` (zero warnings; also clean under `-Wpedantic -Wshadow`), plus `-fsanitize=address,undefined` on Linux/WSL.
- **Tests:** every component owner writes unit tests for their own code using `CHECK(...)` from `tests/check.h`; each check states its known expected value. The project plan's tests T1–T17 are labelled `Plan Tn` in the test sources (map in report §5.1).
- **No STL containers in Components 1–4:** `std::string` and standard streams (`iostream`, `fstream`, `sstream`) are allowed; `vector`, `list`, `forward_list`, `deque`, `stack`, `queue`, `priority_queue`, `map`, `multimap`, `unordered_map`, `unordered_multimap`, `set`, `multiset`, `unordered_set`, `unordered_multiset`, `array`, `bitset`, `valarray`, `flat_map`, `flat_set`, and `span` are all blocked by `stl-check` inside `src/`.
- **Naming & formatting:** `PascalCase` for class files/names (`LinkedList.h`/`.cpp`), lowercase `record.h` for the shared struct, `camelCase` for methods and variables, `ALL_CAPS` `#ifndef` header guards, and 4-space indentation.
- **Memory hygiene:** Raw pointers only; every `new` / `new[]` is paired with `delete` / `delete[]` in the owning destructor or local scope. Never commit binaries or `build/`.

---

## Documentation & Tracking

- **Design Report:** [docs/report/report.md](docs/report/report.md) ([PDF](docs/report/report.pdf))
- **Presentation Slides:** [docs/slides/slides.pptx](docs/slides/slides.pptx) ([PDF](docs/slides/slides.pdf)); speaker outline in [docs/slides/slides.md](docs/slides/slides.md)
- **Hand-Computed Expected Answers:** [docs/expected_answers.txt](docs/expected_answers.txt)
- **Submission & Viva Tracker:** [docs/CHECKLIST.md](docs/CHECKLIST.md)
