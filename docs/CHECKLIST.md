# Six Degrees of Cricket — Project Completion & Submission Tracker

Quick tracking sheet mapping the CS-250 project handout requirements (§1–§12) to files and verification commands.

## Quick Verification Command
Run everything (STL check, `cricket.exe`, all 7 unit/integration tests, `--demo`, and `-O2` benchmark) from the repository root:
```powershell
powershell -ExecutionPolicy Bypass -File scripts/verify.ps1 -Bench
```
On Linux / WSL (with ASan + UBSan):
```bash
make stl-check && make build && make test && make bench && ./build/benchmark
```

---

## Self-Check Status (Handout §12)

| # | Requirement | Status | Where / Evidence |
|---:|---|---|---|
| 1 | Compiles cleanly with `-Wall -Wextra` (plus `-fsanitize=address,undefined` on Linux) | Partial (Windows) | `g++ -Wall -Wextra` passes with 0 warnings locally; ASan/UBSan flags remain in `Makefile` for Linux/WSL verification (MinGW-W64 16.1.0 lacks `libasan`/`libubsan`). |
| 2 | Shared `Record` struct, interfaces, and README coding conventions | Done | `src/record.h`, `src/*.h`, `README.md` (Coding conventions section) |
| 3 | Zero STL containers in Components 1–4 (`src/*`) | Done | `stl-check: clean` verified by `scripts/verify.ps1` and `Makefile` |
| 4 | Duplicate record ID rejected & reported on load | Done | `CSVLoader::loadPlayers`, `data/fixtures/bad_records/`, `test_loader` |
| 5 | Edge to unknown ID rejected & reported on load | Done | `CSVLoader::loadEdges`, `data/fixtures/bad_edges/`, `test_loader` |
| 6 | Deliberately forced hash-table collision handled correctly | Done | `test_hashtable` (`tableSize = 3`, IDs `1,4,7`), `main.cpp` option 2 (`--demo`) |
| 7 | Hash lookup & linked-list traversal return identical data/pointer | Done | `integration_test.cpp` (all 39 players), `main.cpp` option 1 (`--demo`) |
| 8 | BFS/DFS reachable set matches hand-computed answer | Done | `docs/expected_answers.txt`, `integration_test.cpp` (36 reachable from ID 7; 37–39 unreachable) |
| 9 | Smart feature (`MaxHeap` Top-K) matches hand-computed answer | Done | `docs/expected_answers.txt`, `test_heap.cpp`, `integration_test.cpp` (IDs `22,25,24,37,23`) |
| 10 | Complexity table with Big-O / $\Omega$ / $\Theta$ & justification for all 4 components | Done | `docs/report/report.md` §3 |
| 11 | Exactly one timing comparison (hash vs linear scan, 5 sizes) | Done | `tools/benchmark.cpp`, `docs/report/report.md` §4 (`N = 1000..16000`) |
| 12 | Trade-off discussion per component against alternatives | Done | `docs/report/report.md` §3 |
| 13 | Honest "what does not work / not tested" section | Done | `docs/report/report.md` §6 |
| 14 | Reused lab code, lab changes, teammates' code, and AI use acknowledged | Done | `docs/report/report.md` §7 |
| 15 | Every member has an individual contribution paragraph matching kickoff role | Done | `docs/report/report.md` §7 |
| 16 | Presentation slides & live demo walkthrough ready for viva | Done | `docs/slides/slides.md`, `./build/cricket.exe --demo` |
| 17 | Optional bonus policy (no unrequested bonus claimed) | N/A | Only required Components 1–4 implemented |
| 18 | No excluded items (no GUI, DB, hosting, or unrequested algorithms) | Done | Console CLI + CSV files only |

---

## Component & Test Inventory

| Component | Files | Unit Tests | Status |
|---|---|---|---|
| **1. Storage & Loader** | `src/LinkedList.{h,cpp}`, `src/CSVLoader.{h,cpp}`, `src/record.h` | `tests/test_linkedlist.cpp` (4/4), `tests/test_loader.cpp` (6/6) | Passing |
| **2. Hash Index & Timing** | `src/HashTable.{h,cpp}`, `tools/generate_data.cpp`, `tools/benchmark.cpp` | `tests/test_hashtable.cpp` (5/5) | Passing |
| **3. Graph, Queue & Traversal** | `src/Queue.{h,cpp}`, `src/Graph.{h,cpp}` | `tests/test_queue.cpp` (4/4), `tests/test_graph.cpp` (7/7) | Passing |
| **4. Smart Feature (Track A)** | `src/MaxHeap.{h,cpp}` | `tests/test_heap.cpp` (5/5) | Passing |
| **Integration & CLI** | `src/main.cpp` | `tests/integration_test.cpp` + `--demo` smoke run | Passing |
