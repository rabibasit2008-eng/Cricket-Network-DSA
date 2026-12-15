# Six Degrees of Cricket — Design Report

**Course:** CS-250 Data Structures and Algorithms, BSAI-2K25-A, Fall 2026, SEECS NUST  
**Instructor:** Mr. Saud Kamran  
**Domain:** A — Social / interest network · **Smart feature:** Track A (heap leaderboard)  
**Dataset verification date (ESPNcricinfo):** 7 December 2026

---

## 1. Domain Choice and Dataset

**Six Degrees of Cricket** models international cricketers as records (vertices) and shared official matches as relationships (edges).

**Edge definition (Domain A rules, handout §7):** an *undirected, unweighted* edge joins two players if both played in the same listed match. Cycles are normal (every match is a clique). Self-loops are rejected. A repeated edge between the same pair is reported and skipped.

**Input format (handout §6):**

| File | Columns |
|---|---|
| `data/players.csv` (records) | `id,name,country,role,odiMatches,odiRuns,battingAvg,odiWickets` (order of `src/record.h`; `name` is the label) |
| `data/edges.csv` (edges) | `source_id,target_id[,weight]` (an optional weight column is accepted and ignored, since the graph is unweighted) |

- **Real dataset:** 39 cricketers (IDs 1–39) from 8 countries and 235 unique undirected edges, drawn from 6 real matches:
  1. India vs Pakistan — ICC Champions Trophy ODI (23 Feb 2025, Dubai)
  2. India vs Pakistan — Men's T20 Asia Cup Super Four (21 Sep 2025, Dubai)
  3. India vs Sri Lanka — ICC Cricket World Cup Final (2 Apr 2011, Mumbai)
  4. Australia vs Sri Lanka — ICC Cricket World Cup Pool A (8 Mar 2015, Sydney)
  5. Australia vs England — ICC Cricket World Cup Semi-Final (11 Jul 2019, Birmingham)
  6. England vs New Zealand — ICC Cricket World Cup Final (14 Jul 2019, Lord's)
- **Why this dataset is useful for testing:** the matches form a chain (IND–PAK → IND–SL → SL–AUS → AUS–ENG → ENG–NZ), so BFS from Babar Azam (ID 7) needs 5 hops to reach Kane Williamson (ID 35). Three players (37 Wasim Akram, 38 Brian Lara, 39 Rashid Khan) share no listed match with anyone, so they test unreachable queries. There is also a tie on the ranking key (Dhoni and Muralitharan both have 350 ODIs), which tests the tie-break rule.
- **Hand-computed answers** were written in `docs/expected_answers.txt` and are asserted by `tests/integration_test.cpp`.
- **Edge-case fixtures (`data/fixtures/`):** `empty`, `single`, `triangle`, `bad_records` (duplicate ID), `bad_edges` (unknown ID, self-loop, repeated edge).

---

## 2. System Architecture — One Shared Store

```text
players.csv ─┐
             ├─► CSVLoader (validation, LoadReport counters) ─► LinkedList  (owns every Node)
edges.csv   ─┘                                                    │
                          ┌───────────────────────────────────────┼──────────────────────┐
                          ▼                                       ▼                      ▼
                     HashTable                                 MaxHeap                 Graph
              Bucket chains of Node*                    array of Node*          adjacency lists of
              hash = id mod tableSize                  key = odiMatches         Node::index (0..V-1)
                                                       tie → lower id          + Queue (BFS) / IntStack (DFS)
```

- **`LinkedList` (Component 1)** is the *only* owner of record data. Each `Node` holds `Record rec`, `int index` (its position, used as the graph vertex number) and `Node* next`. `~LinkedList()` frees every node.
- **`HashTable` (Component 2)** stores `Bucket{Node*, Bucket*}` chains that point at list nodes. It never copies or deletes a `Record`, so `hash.find(id) == list.findById(id)` is pointer equality, not just equal data. `tableSize` is a constructor argument, which makes it possible to force a collision (`HashTable(3)`). An optional `autoResize` flag rehashes into the next prime ≥ 2·size when the load factor would exceed 0.75. It is off by default, so forced-collision tests stay deterministic, and `main.cpp` turns it on.
- **`Graph` (Component 3)** is an adjacency list indexed by `Node::index`, plus a degree array. BFS and shortest chain use the hand-built linked `Queue`. DFS is iterative, using a hand-built linked `IntStack`, so a deep graph cannot overflow the call stack. Every traversal keeps a `visited[]` array, so cycles can never cause an infinite loop.
- **`MaxHeap` (Component 4, Track A)** is an array of `Node*` built bottom-up from the list. `topK` works on a scratch copy, so repeated queries see the same heap.
- **`CSVLoader`** validates every row (§6) and counts each rejection in a `LoadReport`. Edge endpoints are resolved through the hash index. In the CLI, every ID a user types is also resolved through the hash index.
- Every owning class declares its copy constructor and copy assignment `private`, so an accidental copy (and the double `delete` it would cause) is a compile error.
- **No STL containers** in `src/`. `make stl-check` / `scripts/verify.ps1` grep for 21 container names and their headers. Only `std::string` and stream I/O are used, as §4 allows.

---

## 3. Complexity and Trade-Offs (handout §8)

Notation: $n$ = records, $V$ = vertices ($=n$), $E$ = undirected edges, $M$ = hash table size, $\alpha = n/M$ (load factor), $K$ = leaderboard size. "Best/worst" are cases of the input; $O$/$\Omega$/$\Theta$ are bounds.

### 3.1 LinkedList (Component 1)

| Operation | Best | Worst | Justification |
|---|---|---|---|
| `insertTail` | $\Theta(1)$ | $\Theta(1)$ | A `tail` pointer means appending never walks the list. |
| `findById` | $\Theta(1)$ | $\Theta(n)$ | Stops at the first match: the head is 1 step, while a missing ID visits all $n$ nodes. So it is $O(n)$ and $\Omega(1)$ overall. |
| traversal / destructor | $\Theta(n)$ | $\Theta(n)$ | Each node is visited exactly once. |

**Trade-off vs. a dynamic array:** an array gives $\Theta(1)$ access by position, much better cache locality (visible in §4) and binary search if sorted. However, growing it copies every record, and any pointer to an element is invalidated on reallocation. The second point matters here, because the hash, heap and graph all hold `Node*`. A linked list keeps node addresses stable for the whole run, at the cost of $\Theta(n)$ search and one heap allocation per record.

### 3.2 HashTable (Component 2)

| Operation | Best | Average | Worst | Justification |
|---|---|---|---|---|
| `find(id)` | $\Theta(1)$ | $\Theta(1+\alpha)$ | $\Theta(n)$ | The hash is one `%`, then the chain is scanned. With $\alpha$ bounded (≤ 0.75 with auto-resize, ≤ 0.5 in the benchmark) the expected chain length is constant. If every key collides into one bucket, the chain holds all $n$ nodes (shown by the forced-collision test). |
| `insert(node)` | $\Theta(1)$ | $\Theta(1+\alpha)$ | $\Theta(n)$ | It first does a `find` to reject a duplicate ID, then prepends to the chain in $\Theta(1)$. |
| `rehash` (auto-resize) | — | amortized $O(1)$ per insert | $\Theta(n+M)$ once | The table size roughly doubles, so the total rehash work over $n$ inserts is $O(n)$. |

**Trade-offs:** a balanced BST (e.g. AVL) guarantees $O(\log n)$ worst case and sorted iteration by ID, but is slower on average and needs rotations. Open addressing avoids one `Bucket` allocation per key and is more cache-friendly, but it degrades sharply as $\alpha \to 1$ (clustering) and makes deletion awkward. Keeping only `Node*` in buckets means memory is $\Theta(M + n)$ pointers, with no duplicated records. **Weakness:** `id mod M` with sequential IDs spreads keys perfectly, but adversarial IDs (all multiples of $M$) would collapse into one chain. A non-resizing table with a fixed small $M$ also degrades linearly.

### 3.3 Graph + BFS/DFS (Component 3)

| Operation | Best | Worst | Justification |
|---|---|---|---|
| `hasEdge(a,b)` | $\Theta(1)$ | $\Theta(\min(\deg a, \deg b))$ | Scans the shorter of the two adjacency lists. This works because the graph is undirected, so the edge is stored on both ends. |
| `addEdge(a,b)` | $\Theta(1)$ | $\Theta(\min(\deg a, \deg b))$ | One `hasEdge` duplicate check, then two $\Theta(1)$ prepends. |
| `bfs` / `dfs` | $\Theta(V)$ | $\Theta(V+E)$ | Allocating and clearing `visited[]` costs $\Theta(V)$. Each reached vertex is dequeued/popped once and each of its adjacency entries is scanned once. |
| `shortestChain` | $\Theta(V)$ | $\Theta(V+E)$ | BFS with parent pointers, stopping as soon as the target is discovered, plus $O(V)$ path reconstruction. In an unweighted graph, BFS order guarantees the fewest links. |

**Trade-off vs. an adjacency matrix:** a matrix answers `hasEdge` in $\Theta(1)$ and needs no duplicate scan, but costs $\Theta(V^2)$ memory, and BFS over it costs $\Theta(V^2)$ because every row must be scanned. Our match graph is sparse relative to $V^2$ for larger datasets, so the list uses $\Theta(V+E)$ memory and traversal. **What we give up:** duplicate detection grows with vertex degree, and match cliques create high-degree vertices (see §6).

**Recursive vs. iterative DFS:** recursion is shorter to write, but uses one call-stack frame per depth. `test_graph` runs DFS on a 200,000-vertex path, which would overflow a typical 1–8 MB stack recursively. The explicit `IntStack` moves that memory to the heap.

### 3.4 MaxHeap Leaderboard (Component 4, Track A)

| Operation | Best | Worst | Justification |
|---|---|---|---|
| `buildFrom(list)` | $\Theta(n)$ | $\Theta(n)$ | Floyd's bottom-up heapify. The sum of node heights in a complete binary tree is $O(n)$. |
| `extractMax` | $\Theta(1)$ | $\Theta(\log n)$ | The new root may already be in place (best case), or sift down the full height $\lfloor \log_2 n \rfloor$. |
| `topK(K)` | $\Theta(n)$ | $\Theta(n + K\log n)$ | Copies $n$ pointers into a scratch array (so the heap is preserved), then does $K$ sift-downs. |

**Ordering rule:** higher `odiMatches` first; ties go to the lower `id`, so output is deterministic.

**Trade-offs:** sorting all $n$ records (merge sort, Track B) costs $\Theta(n\log n)$ and ranks everyone, even though we only ask for $K$. Scanning the list $K$ times costs $\Theta(nK)$. An AVL tree keyed on `(odiMatches, id)` would support $O(\log n)$ updates and in-order Top-K in $O(\log n + K)$, at the cost of rotations and more pointers per node. For a static dataset that is built once, the array heap is simpler and has no per-node allocation. **What we give up:** non-destructive `topK` pays a $\Theta(n)$ copy each call. A destructive version would be $\Theta(K\log n)$, but would consume the heap.

---

## 4. Timing Comparison: Hash Lookup vs. Linear List Scan (the one required comparison)

**Setup:** `tools/benchmark.cpp`, compiled with `g++ 16.1.0 -std=c++17 -O2 -Wall -Wextra` and **no sanitizers** (sanitizers distort timing). It was run on a Windows 11 laptop via `scripts/verify.ps1 -Bench`. For each $N$, $N$ synthetic records are inserted into a `LinkedList` and indexed by a `HashTable` with prime $M > 2N$ ($\alpha \le 0.5$). The same fixed batch of 2,000 lookups is then timed on both structures. The batch is 80% hits spread across the whole list and 20% misses. Each size is run 7 times, and the **median** is reported (`std::chrono::steady_clock`).

| $N$ | Table size $M$ | Hash median (µs) | List-scan median (µs) | List / Hash |
|---:|---:|---:|---:|---:|
| 1,000 | 2,003 | 22.2 | 5,172.1 | 233× |
| 2,000 | 4,001 | 29.8 | 10,019.8 | 336× |
| 4,000 | 8,009 | 70.0 | 23,251.1 | 332× |
| 8,000 | 16,001 | 52.4 | 42,387.1 | 809× |
| 16,000 | 32,003 | 67.5 | 124,128.1 | 1,839× |

**Do the timings match the stated complexity?**

- **List scan — yes, $\Theta(n)$ per lookup.** Each time $N$ doubles, the scan time roughly doubles: ×1.94, ×2.32, ×1.82. An average query visits about $0.6N$ nodes (hits average $N/2$, misses $N$). The last step (×2.93, from 8,000 to 16,000) is steeper than linear. Our explanation is that 16,000 heap-allocated nodes (each holding three `std::string`s) no longer fit in the CPU cache, so each `next` pointer costs a main-memory access. The algorithm is still linear; the constant per node grows.
- **Hash lookup — yes, $\Theta(1)$ average.** The time stays in the same 20–70 µs band while $N$ grows 16×; 2,000 lookups at about 10–35 ns each. It is not perfectly flat: the larger tables are also less cache-friendly, and at this resolution a single trial is noisy (the 4,000 point is higher than the 8,000 point). There is no trend proportional to $N$.
- The speed-up grows roughly in proportion to $N$, which is what $\Theta(n)$ vs. $\Theta(1)$ predicts.

The numbers are from one machine and one run, and absolute times will differ on other hardware. Re-run with `scripts/verify.ps1 -Bench` or `make bench && ./build/benchmark`.

---

## 5. Testing Summary (handout §9)

All tests use a small `CHECK` macro (`tests/check.h`). Unlike `assert`, it is never compiled out by `-DNDEBUG`, and on failure it prints the failing expression and line. Every check compares against a known expected value.

| Suite | Checks | What it covers |
|---|---|---|
| `test_linkedlist` | 4 tests | Empty list, single record, multi-insert index/traversal order, missing ID → `nullptr` |
| `test_hashtable` | 5 tests | Empty table, **forced collision** (`M = 3`, IDs 1, 4, 7), duplicate insert rejected, missing ID in a collided bucket and in an empty bucket, auto-resize across 1,000 keys |
| `test_queue` | 4 tests | Empty dequeue, single item, FIFO with interleaved reuse, partial drain freed by the destructor |
| `test_graph` | 7 tests | Self-loop / out-of-range / repeated edge rejected, undirected symmetry, single vertex, triangle cycle terminates (BFS and DFS), 4-hop shortest chain, unreachable → `-1`, 200,000-vertex DFS without stack overflow, 30,000-edge star |
| `test_heap` | 5 tests | Empty heap, descending `extractMax`, **tie-break by lower ID**, $K >$ size clamped, `topK` leaves the heap unchanged |
| `test_loader` | 6 tests | All 5 fixtures (with and without the hash), plus BOM / CRLF / quoted commas / escaped quotes / 5 kinds of malformed row / 3-column weighted edges |
| `test_edge_cases` | 5 tests | **The five required §9 edge cases, end-to-end through every component:** empty dataset; single record; duplicate-ID insert (on load and directly on the hash); lookup of missing IDs (0, −5, 40, 9999) and an edge to an unknown ID; forced collision on real players 1, 4, 7, 10 in `HashTable(3)`, including a miss and a duplicate inside the collided chain |
| `integration_test` | 1 scenario | Loads the real 39 + 235 dataset. **Hash finds every record the list holds** (pointer and data equality). **Top-5 = 22, 25, 24, 37, 23** (hand-computed). **BFS from ID 7 reaches exactly IDs 1–36** (hand-computed), and DFS reaches the same set. Shortest chain 7 → 35 is 5 links, with every step a real edge. 7 → 37 is unreachable. |

Unit tests per component: Component 1 = 4 (+ 6 loader), Component 2 = 5, Component 3 = 4 + 7, Component 4 = 5. This exceeds the required 3 per component (12 minimum).

**Build and memory results:**

| Build | Result |
|---|---|
| Windows, MinGW-W64 `g++ 16.1.0 -std=c++17 -Wall -Wextra -Werror` (`scripts/verify.ps1`) | 0 warnings; 8/8 suites pass; `--demo` exits 0 |
| WSL Ubuntu, `g++ 15.2.0 -std=c++17 -Wall -Wextra -g -fsanitize=address,undefined -fno-sanitize-recover=all` (`make all`, or `verify.ps1 -Sanitize`) | 0 warnings; 8/8 suites pass; `--demo` passes; **no ASan, UBSan or LeakSanitizer reports** |
| Extra: all sources with `-Wpedantic -Wshadow` | 0 warnings |
| STL check (`make stl-check`) | `stl-check: clean` |

The interactive menu was also run under the sanitizers with invalid input (letters, wrong number of values, unknown option, unknown IDs, K = 0, K > n, end-of-input), and on the empty fixture dataset. There were no sanitizer reports, and every bad input got a clear message.

---

## 6. What Does Not Work / Known Limitations

1. **Sanitizers cannot run natively on Windows.** MinGW-W64 does not ship `libasan`/`libubsan`, so the sanitizer build is run under WSL (Ubuntu, g++ 15.2.0) instead. The Windows build is checked with `-Werror` only.
2. **Duplicate-edge check scales with degree.** Because every match is a clique, a player in many matches has a high degree, and `addEdge` pays $O(\min(\deg a, \deg b))$ per edge. For 235 edges this is negligible; for thousands of matches an adjacency matrix or a per-vertex hash set would be faster.
3. **Hash function is `id mod M`.** This is fine for our sequential IDs, but adversarial IDs (all congruent mod $M$) degrade lookups to $\Theta(n)$. With `autoResize` off (the default, kept for the collision demo), the table never grows.
4. **The loader keeps the first of two duplicate IDs.** The second row is reported and dropped, even if it was the "correct" one. Rows are not merged.
5. **Single-threaded, single-dataset run.** Records cannot be added or removed after loading (there is no delete operation in the list, hash, graph or heap). This is enough for the handout's workflow, but it is a limitation.
6. **Static snapshot.** Career statistics are as verified on 7 December 2026 and do not update.
7. **Benchmark scope.** The benchmark uses synthetic records generated in-process (same column layout as `tools/generate_data.cpp` produces), on one machine, with microsecond-level noise on the hash column (§4).
8. **Shortest chain** is plain BFS with parent pointers (part of Component 3). It is not the recursive degrees-of-separation bonus or Dijkstra, and **no bonus is claimed**.

---

## 7. Attribution, Lab Lineage and Team Contributions

### Lab lineage (started from → what changed)

- **Component 1 (`LinkedList`, `CSVLoader`):** started from **Lab 3 (singly linked list)**. `Node` now holds the 8-field `Record` and a graph `index`. Added a `tail` pointer for $\Theta(1)$ append and disabled copying. The loader handles BOM, CRLF and quoted fields, and counts rejections in `LoadReport`.
- **Component 2 (`HashTable`):** started from **Lab 13 (separate chaining)**. Buckets hold `Node*` into the list instead of record copies. `tableSize` became a constructor argument (for the forced collision). Added duplicate rejection in `insert` and optional prime auto-resize.
- **Component 3 (`Queue`, `Graph`):** started from **Lab 4 (linked queue)** and **Lab 14 (adjacency-list graph, BFS/DFS)**. The graph is undirected and indexed by `Node::index`, with self-loop and repeat guards. DFS was made iterative with a hand-built stack. Added `shortestChain` (BFS parent pointers).
- **Component 4 (`MaxHeap`):** started from **Lab 10 (binary max-heap)**. It stores `Node*`, builds with Floyd's bottom-up heapify from the list, breaks ties by lower ID, and has a non-destructive `topK`.

### AI-tool use (handout §11)

An AI coding assistant (Claude, by Anthropic) was used for: scaffolding/boilerplate, reviewing code for bugs, writing additional test cases (including `tests/test_edge_cases.cpp` and the `CHECK` macro), the WSL sanitizer and verification scripts, re-running and summarising the benchmark, and formatting this report, the README, the slides and the checklist. Every member has reviewed the logic of the component they own and can explain and modify it without assistance. *(Team: edit this paragraph so it matches exactly how each of you used AI tools before submitting.)*

### Individual contributions

- **Role 1 — Storage (Mohad Aamir Chaudhry):** `LinkedList` (`insertTail`, `findById`, ownership and destructor), player/edge CSV parsing in `CSVLoader`, `test_linkedlist`.
- **Role 2 — Validation & lookup (Muhammad Rabi Basit):** load validation (duplicate IDs, unknown-ID edges, `LoadReport` counters), `HashTable` (chaining, `id mod M`, forced-collision support, auto-resize), `tools/generate_data.cpp`, `tools/benchmark.cpp` and the §4 timing comparison, `test_hashtable`.
- **Role 3 — Smart feature (Fatima Tuz Zahra):** `MaxHeap` (bottom-up build, `extractMax`, non-destructive `topK`, tie-break), `test_heap`, §3.4 analysis.
- **Role 4 — Graph & data (Adeena):** curated and verified the 39-player, 6-match dataset and `docs/expected_answers.txt`; `Queue`, `Graph` (`addEdge`, `hasEdge`, `bfs`, iterative `dfs`, `shortestChain`), `test_queue`, `test_graph`.
- **Role 5 — Test & integration (Laiba Naeem):** `test_loader`, `test_edge_cases`, `integration_test`, `src/main.cpp` (CLI and `--demo`), the `Makefile` and `scripts/verify.ps1` (incl. sanitizer runs), report and slides assembly.
