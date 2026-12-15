# Six Degrees of Cricket — Design Report

**Course:** CS-250 Data Structures and Algorithms, BSAI-2K25-A, Fall 2026, SEECS NUST  
**Instructor:** Mr. Saud Kamran  
**Domain:** A — Social / interest network · **Smart feature:** Track A (max-heap leaderboard)  
**Dataset verification source and date:** ESPNcricinfo scorecards and player profiles, 7 December 2026

The report follows the outline in the project plan (§9): domain and dataset, design per component, complexity, timing, testing, limitations, attribution, contributions.

---

## 1. Domain and Dataset

**Why cricket and Domain A:** cricketers form a natural social network. "Six degrees" questions (how many matches separate two players?) map directly onto reachability (BFS/DFS) and shortest chains. A "most-capped players" leaderboard is a ranking that uses a field stored in every record.

**Edge definition (fixed at kickoff, also in the README):** an *undirected, unweighted* edge joins two players if **both took part in the same listed match** (either XI). Cycles are normal (each match is a clique). Self-loops are rejected. A repeated edge between the same pair is reported and skipped; this last rule is our own convention.

**Input files (handout §6):**

| File | Columns |
|---|---|
| `data/players.csv` (records) | `id,name,country,role,odiMatches,odiRuns,battingAvg,odiWickets`, in the same order as `src/record.h`; `name` is the label |
| `data/edges.csv` (edges) | `source_id,target_id[,weight]`; an optional weight is accepted and ignored (unweighted graph) |

**Real dataset:** 39 cricketers (IDs 1–39) from 8 countries, and 235 unique edges from 6 real matches:

1. India vs Pakistan — ICC Champions Trophy ODI (23 Feb 2025, Dubai)
2. India vs Pakistan — Men's T20 Asia Cup Super Four (21 Sep 2025, Dubai)
3. India vs Sri Lanka — ICC Cricket World Cup Final (2 Apr 2011, Mumbai)
4. Australia vs Sri Lanka — ICC Cricket World Cup Pool A (8 Mar 2015, Sydney)
5. Australia vs England — ICC Cricket World Cup Semi-Final (11 Jul 2019, Birmingham)
6. England vs New Zealand — ICC Cricket World Cup Final (14 Jul 2019, Lord's)

The matches form a chain (IND–PAK → IND–SL → SL–AUS → AUS–ENG → ENG–NZ), so some shortest chains need 5 hops: Babar Azam (7) → Kane Williamson (35). Three players (37 Wasim Akram, 38 Brian Lara, 39 Rashid Khan) share no listed match with anyone, so they test unreachable results. Two players tie on the ranking key (Dhoni and Muralitharan, 350 ODIs each), which tests the tie-break. Hand-computed answers were written in `docs/expected_answers.txt` before the tests that check them.

**Fixtures (`data/fixtures/<name>/players.csv + edges.csv`):** `empty` (edge case 1), `single` (edge case 2), `bad_records` (duplicate ID, edge case 3), `bad_edges` (unknown ID, self-loop, repeated edge), `triangle` (cycle termination).

**Differences from the project plan, stated openly:**

- The plan's draft defined edges as *teammates in the same XI* (including franchise matches) and a record of `debutYear, intlMatches`.
- The implemented dataset uses *same match* and ODI statistics instead. We kept the dataset already collected and verified at Checkpoint 1, rather than replace verified facts with a new, unverified set late in the project.
- Consequences:
  - The heap ranks by `odiMatches` instead of all-format `intlMatches`.
  - Opponents in a listed match are linked, as well as teammates.
  - Files are named `players.csv` / per-fixture folders instead of `records.csv` / `empty.csv` etc.
- The ranking key is still a stored field, so the heap runs on the list alone (Checkpoint 2), exactly as the plan requires.

---

## 2. Design per Component

All four components share **one store**. The loader fills the linked list once. The hash table and the heap hold pointers to the same list nodes, and the graph uses each node's `index` as its vertex number. Typed IDs are turned into nodes through the hash index. Nothing is copied.

```text
players.csv ─┐
             ├─► CSVLoader (validation, LoadReport) ─► LinkedList (owns every Node)
edges.csv   ─┘                                            │
                ┌─────────────────────────────────────────┼──────────────────────┐
                ▼                                         ▼                      ▼
           HashTable                                   MaxHeap                 Graph
    Bucket chains of Node*                     array of Node*          adjacency list over Node::index
    hash = id mod tableSize                    key odiMatches,         + hand-built Queue (BFS)
                                               tie → lower id          + hand-built IntStack (DFS)
```

Every owning class makes its copy constructor and assignment `private`, so an accidental copy (and double `delete`) is a compile error. No STL container appears in `src/`; `make stl-check` and `verify.ps1` grep for 21 container names and headers. Only `std::string` and stream I/O are used in `src/`. `std::chrono` is used only in `tools/benchmark.cpp`.

### 2.1 Component 1 — Record store (Role 1)

- **Structure:** singly linked list with `head` and `tail`. A `Node` holds `Record rec`, `int index` (its position, used as the graph vertex) and `Node* next`.
- **Started from:** Lab 3 (singly linked list).
- **What changed:**
  - `Node` now stores the project `Record` plus `index`.
  - Added a `tail` pointer for O(1) append.
  - Copying is disabled (single owner).
  - Added `CSVLoader` with validation counters.
- **Interface:** `insertTail(rec)`, `findById(id)` (scan), `size()`, `first()` (head for traversal). The destructor frees every node.
- **Loader rules (handout §6–7):**
  - **Rejected and reported:** duplicate ID; edge to an unknown ID; self-loop; repeated edge.
  - **Rejected as malformed:** wrong column count, bad or non-positive ID, empty text field, bad or negative number, unterminated quote.
  - **Accepted:** UTF-8 BOM, CRLF line endings and quoted fields.
  - Each problem prints a stderr message with the line number and is counted in `LoadReport`.
- **Trade-off vs. a dynamic array:**
  - An array gives O(1) access by position, better cache behaviour (§4 shows this) and binary search when sorted.
  - However, growing it copies every record and moves elements. That would invalidate the `Node*` held by the hash, heap and graph.
  - The list keeps every address stable and grows cheaply. In exchange it cannot jump to position *k*, search is a scan, and it spends a pointer and an allocation per record.

### 2.2 Component 2 — Hash index (Role 2)

- **Structure:** array of bucket chains (separate chaining) holding `Node*` into the list; `hash = id mod tableSize`.
- **Started from:** Lab 13.
- **What changed:**
  - Buckets point at list nodes instead of owning record copies.
  - The table size is a constructor argument, so a collision can be forced with `HashTable(3)`.
  - `insert` rejects duplicates.
  - Added an optional prime auto-resize (when the load factor would exceed 0.75). It is off by default so collision tests stay deterministic, and `main` turns it on.
- **Interface:** `insert(node)` (returns `false` on a duplicate ID), `find(id)`, `size()`, `bucketCount()`.
- **Where it is used:** duplicate checks while loading, resolving edge endpoints, and every ID the user types in the CLI.
- **Trade-offs:**
  - A balanced BST (e.g. AVL) guarantees O(log n) worst case and in-order traversal by ID, but typical lookups are slower and inserts need rotations.
  - Open addressing saves the bucket pointers and is more cache-friendly, but suffers clustering as the load factor rises and makes deletion awkward.
  - `id mod M` is ideal for our sequential IDs, but adversarial IDs (all congruent mod M) would fall into one chain.

### 2.3 Component 3 — Graph and BFS/DFS (Role 4)

- **Structure:** an array of edge-list heads (one per record index) plus a degree array. Undirected edges are stored in both directions.
  - BFS uses the hand-built linked `Queue`, a `visited` array and a `parent` array (for the shortest chain).
  - DFS is iterative with a hand-built linked `IntStack`, so a very deep graph cannot overflow the call stack.
- **Started from:** Lab 4 (linked queue) and Lab 14 (adjacency-list graph, BFS/DFS).
- **What changed:**
  - Vertices are list-node indices.
  - Added self-loop, out-of-range and repeated-edge guards.
  - Added the shortest chain via BFS parent pointers.
  - Recursive DFS became iterative.
- **Interface:** `addEdge(a, b)`, `hasEdge(a, b)`, `bfs(start, order)`, `dfs(start, order)`, `shortestChain(a, b, path)` (returns −1 if unreachable), `vertexCount()`.
- **Cycles:** each vertex is marked visited the first time it is reached and never enqueued or visited again. Match cliques and the triangle fixture therefore cannot cause an infinite loop.
- **Trade-off vs. an adjacency matrix:**
  - A matrix answers "edge exists?" in O(1), but costs O(V²) memory, and BFS over it costs O(V²) because every row is scanned.
  - The list costs O(V+E) for both. In exchange, the duplicate-edge check grows with vertex degree.

### 2.4 Component 4 — Max-heap leaderboard, Track A (Role 3)

- **Structure:** array-based max-heap of `Node*`. Key = `odiMatches`; equal keys are ordered by lower `id`, so output is deterministic.
- **Started from:** Lab 10 (binary max-heap).
- **What changed:**
  - It stores `Node*` instead of values.
  - It is built bottom-up (Floyd) straight from the list.
  - Added the tie-break.
  - `topK` became non-destructive (it pops from a scratch copy).
- **Interface:** `buildFrom(list)`, `extractMax()`, `topK(k, out)` (K is clamped to the size), `size()`.
- **Runs on Component 1 alone:** it needs only the stored field, so it worked at Checkpoint 2, before the graph existed.
- **Trade-offs:**
  - Fully sorting (Track B) is O(n log n) and gives every rank, which is wasteful when only the top 5 are wanted.
  - Scanning for the maximum K times is O(nK): fine for K = 5, but it scales worse.
  - An AVL tree keyed on (matches, id) would support updates in O(log n), at the cost of rotations and extra pointers.
  - Our non-destructive `topK` pays an O(n) copy per call, in exchange for leaving the heap intact.

---

## 3. Complexity Table

n = records, V = vertices (= n), E = edges, M = table size, α = n/M (load factor), K = leaderboard size.

| Component | Operation | Best | Worst | One-sentence justification |
|---|---|---|---|---|
| **1 Linked list** | `insertTail` | Θ(1) | Θ(1) | The tail pointer means the list is never walked. |
| | `findById` | Θ(1) | Θ(n) | Stops at the first match: the head takes one step, while a missing ID visits all n nodes. So it is O(n) and Ω(1). |
| | traversal / destructor | Θ(n) | Θ(n) | Every node is visited exactly once. |
| **2 Hash table** | `find`, `insert` | Θ(1) | Θ(n) | One `%` then a chain scan. The average is Θ(1 + α) = Θ(1) for bounded α; the worst case is every key in one chain. |
| | rehash (auto-resize) | — | Θ(n + M) | Happens only when the table roughly doubles, so it is amortized O(1) per insert. |
| **3 Graph** | `addEdge`, `hasEdge` | Θ(1) | Θ(min(deg a, deg b)) | A repeated-edge check scans the shorter of the two adjacency lists, then two O(1) prepends. |
| | `bfs`, `dfs`, `shortestChain` | Θ(V) | Θ(V + E) | Θ(V) to clear `visited`. Each reached vertex is processed once, and each of its edges is scanned once. |
| **4 Heap** | `buildFrom` | Θ(n) | Θ(n) | Bottom-up heapify: the sum of node heights is O(n). |
| | `extractMax` | Θ(1) | Θ(log n) | One sift-down along a height of ⌊log₂ n⌋. |
| | `topK` | Θ(n) | Θ(n + K log n) | An O(n) scratch copy, then K extractions. |

Memory: list Θ(n), hash Θ(M + n) pointers, graph Θ(V + E), heap Θ(n) pointers. No record is stored twice.

---

## 4. Timing Comparison: Hash Lookup vs. Linked-List Scan

This is the one comparison the handout requires (§8). It uses `tools/benchmark.cpp` with the plan's §7 method:

- **Data:** N = 1,000 / 2,000 / 4,000 / 8,000 / 16,000 synthetic records from `tools/synthetic.h`, the same generator that `tools/generate_data.cpp` writes to CSV. They are inserted into the list and indexed by a hash table of prime size > 2N (α ≤ 0.5).
- **Workload:** a fixed batch of **10,000 lookups of IDs in the last 10% of the list**, so the scan is close to its worst case.
- **Measurement:** `std::chrono::steady_clock`, 7 runs per size, median reported.
- **Build:** `g++ 16.1.0 -O2`, **no sanitizers** (ASan distorts timing), on a Windows 11 laptop, via `scripts/verify.ps1 -Bench`.

| N | Table size | List scan (ms) | Hash lookup (ms) | Ratio |
|---:|---:|---:|---:|---:|
| 1,000 | 2,003 | 30.165 | 0.021 | 1,457× |
| 2,000 | 4,001 | 60.489 | 0.023 | 2,676× |
| 4,000 | 8,009 | 115.297 | 0.028 | 4,177× |
| 8,000 | 16,001 | 232.064 | 0.034 | 6,805× |
| 16,000 | 32,003 | 1,143.625 | 0.055 | 20,831× |

**Does it match the stated Big-O?**

- **List: yes, Θ(n).** From 1,000 to 8,000, each doubling of N multiplies the scan time by 2.01, 1.91 and 2.01, which is textbook linear. The last doubling is ×4.9, *more* than linear, and it reproduced on a second run (1,125 ms). This is not a change in the algorithm; the number of nodes visited still only doubles. At 16,000 records the nodes (each holding three `std::string`s) no longer fit in the CPU caches, so each `next` pointer becomes a main-memory access, and the cost *per node* rises. A dynamic array would suffer much less from this (see §2.1).
- **Hash: yes, Θ(1) average.** N grows 16×, while the time for 10,000 lookups goes from 0.021 ms to 0.055 ms (about 2–5 ns per lookup). This is not perfectly flat: the larger tables are also less cache-friendly. But it is nowhere near proportional to N.
- The ratio grows roughly in proportion to N, as Θ(n) vs. Θ(1) predicts.

Absolute numbers depend on the machine. Re-run with `make bench && ./build/benchmark` or `verify.ps1 -Bench`.

---

## 5. Testing Summary

Only results that were actually run are listed. Every check uses `CHECK(...)` (`tests/check.h`), which is never compiled out by `-DNDEBUG` and prints the failing expression and line.

### 5.1 The plan's 17 unit tests (T1–T17)

Each test is labelled `Plan Tn` in the test source.

| # | Component | Test | Where |
|---|---|---|---|
| T1 | 1 List | Insert 3 → size 3, insertion order kept | `test_linkedlist::testMultipleInsertsAndTraversal` |
| T2 | 1 List | `findById` existing ID → right record | `test_linkedlist::testSingleRecord` |
| T3 | 1 List | `findById` missing ID → null | `test_linkedlist::testMissingIdReturnsNull` |
| T4 | 1 List | Loading the real records file → 39 records (and 235 edges), 0 rejected | `test_loader::testRealDatasetCounts` |
| T5 | 2 Hash | Insert then find → same node as the list | `test_hashtable::testInsertThenFindSameNodeAsList` |
| T6 | 2 Hash | Duplicate ID → `false`, size unchanged | `test_hashtable::testDuplicateInsertRejected` |
| T7 | 2 Hash | Missing ID → null (collided and empty bucket) | `test_hashtable::testMissingId` |
| T8 | 2 Hash | IDs forced into one bucket (M = 3) all found | `test_hashtable::testForcedCollision` |
| T9 | 3 Graph | BFS = hand-computed reachable set | `test_graph::testBfsMatchesHandComputedSet`; on real data in `integration_test` |
| T10 | 3 Graph | BFS from an isolated player → only itself | `test_graph::testIsolatedVertexReachesOnlyItself`; real IDs 37–39 in `integration_test` |
| T11 | 3 Graph | BFS and DFS on the triangle terminate, 3 distinct players | `test_graph::testTriangleCycleTerminates` |
| T12 | 3 Graph | Shortest chain has the expected length and path | `test_graph::testShortestChainMultiHop`; 7 → 35 = 5 links in `integration_test` |
| T13 | 3 Graph | Self-loop rejected | `test_graph::testAddEdgeValidationAndSymmetry`; on load in `test_loader` |
| T14 | 4 Heap | `extractMax` → most matches first | `test_heap::testBuildAndExtractOrder` |
| T15 | 4 Heap | Top-5 = hand ranking (22, 25, 24, 37, 23) | `test_heap::testTop5MatchesHandRanking`; real data in `integration_test` |
| T16 | 4 Heap | Equal matches → lower ID first | `test_heap::testTieBreakByLowerId` |
| T17 | 4 Heap | K > count → all records, no error | `test_heap::testTopKClampedToSize` |

Extra tests beyond the plan:

- empty list, empty table and empty heap;
- prime auto-resize across 1,000 keys;
- `Queue` (4 tests);
- a 200,000-vertex DFS without stack overflow, and a 30,000-edge star;
- a non-destructive `topK`;
- loader fixtures, plus BOM, CRLF, quoted and malformed rows.

Totals: 36 tests across 6 unit suites, plus the 5 edge-case tests and the integration test. Per component: C1 4 + 7 loader, C2 6, C3 4 queue + 9 graph, C4 6. This is at least 3 per component, as required.

### 5.2 The five required edge cases (handout §9, `tests/test_edge_cases.cpp`)

| # | Edge case | What is checked |
|---|---|---|
| 1 | Empty dataset | Loading `empty` gives 0 records with no crash; hash `find` → null; BFS, DFS and shortest chain return 0 / −1; heap `topK` → 0 and `extractMax` → null |
| 2 | Single record | List, hash (same node), BFS/DFS (only itself), shortest chain to itself, and `topK(5)` → 1 all work |
| 3 | Duplicate-ID insert | `bad_records`: duplicate rejected and reported, first row kept, counts unchanged; a direct `hash.insert` of the same ID → `false` |
| 4 | Missing-ID lookup | IDs 0, −5, 40 and 9999 → null in both the list and the hash; an edge to unknown ID 99 is rejected on load |
| 5 | Forced collision | `HashTable(3)` with real players 1, 4, 7, 10 (all bucket 1): each is found as the same node as the list; ID 13 (same bucket, never inserted) → null; a duplicate inside the chain is rejected. The CLI prints each bucket number. |

### 5.3 Integration test (`tests/integration_test.cpp`)

The test loads the real 39 players and 235 edges, then checks:

- **Hash vs. list:** `hash.find` returns the same node, with identical data, for *every* record the list holds.
- **Heap:** Top-5 is 22, 25, 24, 37, 23, matching the hand-computed answer.
- **BFS:** from ID 7 it reaches exactly IDs 1–36 (hand-computed), and DFS reaches the same 36.
- **Isolated players:** IDs 37–39 reach only themselves.
- **Shortest chain:** 7 → 35 is 5 links, and every step is a real edge. 7 → 37 is unreachable.

### 5.4 Build and sanitizer results

| Build | Result |
|---|---|
| WSL Ubuntu, g++ 15.2.0: `-std=c++17 -Wall -Wextra -g -fsanitize=address,undefined -fno-sanitize-recover=all` (`make all`, or `verify.ps1 -Sanitize`) | 0 warnings; 8/8 suites pass; `--demo` passes; **no ASan, UBSan or LeakSanitizer reports** |
| Windows, MinGW-W64 g++ 16.1.0: `-Wall -Wextra -Werror` (`verify.ps1`) | 0 warnings; 8/8 suites pass; `--demo` exits 0 |
| Extra: `-Wpedantic -Wshadow` on every source file | 0 warnings |
| STL grep | `stl-check: clean` |

The interactive menu was also driven under the sanitizers with bad input: letters, the wrong number of values, an unknown option, unknown IDs, K = 0, K > n, end of input, and the empty dataset. Every case printed a clear message and nothing crashed.

---

## 6. What Does Not Work / Known Limitations

1. **The dataset differs from the planning draft** (§1): it uses same-match edges and ODI statistics instead of same-XI edges, `debutYear` and `intlMatches`. Nothing in the code depends on this choice, but the leaderboard means "most ODI caps", not "most international caps".
2. **Sanitizers do not run natively on Windows** (MinGW has no `libasan`/`libubsan`). They are run under WSL instead.
3. **No delete/update operations.** The list, hash, graph and heap are built once per run. Records cannot be removed or edited, and the loader keeps the *first* of two rows that share an ID.
4. **The repeated-edge check grows with degree.** Match cliques give high-degree players, so `addEdge` costs O(min(deg)). This is negligible for 235 edges, but slow for thousands of matches.
5. **The hash function is `id mod M`.** Adversarial IDs degrade lookups to Θ(n), and with `autoResize` off (the default, kept for the collision demo) the table never grows.
6. **Timing** (§4) comes from one machine. The 16,000-record point shows cache effects, and the hash column (tens of µs in total) varies by a few µs between runs.
7. **Static snapshot.** Statistics are as verified on 7 December 2026.
8. **No bonus is claimed.** The shortest chain is plain BFS with parent pointers (part of Component 3), not Dijkstra or the recursive degrees-of-separation bonus.

---

## 7. Attribution

- **Lab code reused** (detail in §2):
  - Component 1: Lab 3.
  - Component 2: Lab 13.
  - Component 3: Lab 4 (queue) and Lab 14 (graph).
  - Component 4: Lab 10.
  Each was started from the owning member's own lab submission. *(Team: if any component started from a teammate's lab, name that teammate here.)*
- **Teammates' code:** each component is owned by the member listed in §8. Shared integration code (`main.cpp`, the build scripts) is Role 5's.
- **AI tools (handout §11):** an AI coding assistant (Claude, by Anthropic) was used for scaffolding and boilerplate, bug review, additional tests (including the edge-case suite, the plan T1–T17 tests and the `CHECK` macro), the WSL sanitizer and verification scripts, the benchmark rework and summary, and formatting this report, the README, the slides and the checklist. Every member has reviewed the logic of their own component and can explain and modify it live. *(Team: edit this paragraph so it states exactly how each of you used AI tools.)*
- **Bonus:** none claimed.

---

## 8. Contributions

- **Role 1 — Storage (Mohad Aamir Chaudhry):** `LinkedList` (`insertTail`, `findById`, ownership and destructor), player/edge CSV parsing in `CSVLoader`, Component 1 unit tests (`test_linkedlist`).
- **Role 2 — Validation & lookup (Muhammad Rabi Basit):** load validation (duplicate IDs, unknown-ID edges, self-loops, `LoadReport`), `HashTable` (chaining, `id mod M`, forced-collision support, auto-resize), the synthetic generator and benchmark (`tools/`), the §4 timing comparison, `test_hashtable`.
- **Role 3 — Smart feature (Fatima Tuz Zahra):** `MaxHeap` (bottom-up build, `extractMax`, non-destructive `topK`, tie-break), `test_heap`, §2.4 and the heap rows of §3.
- **Role 4 — Graph & data (Adeena):** curated and verified the 39-player, 6-match dataset and `docs/expected_answers.txt`; `Queue`, `Graph` (`addEdge`, `hasEdge`, `bfs`, iterative `dfs`, `shortestChain`), `test_queue`, `test_graph`.
- **Role 5 — Test & integration (Laiba Naeem):** the test harness (`check.h`), `test_loader`, `test_edge_cases`, `integration_test`, `src/main.cpp` (CLI and `--demo`), the `Makefile` and `scripts/verify.ps1` (sanitizer build), report and slides assembly.

*(Team: check that each paragraph matches the role recorded at kickoff and what that person actually built.)*
