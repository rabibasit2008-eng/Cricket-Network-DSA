# Six Degrees of Cricket — Design Report

**Course:** CS-250 Data Structures and Algorithms, BSAI-2K25-A, Fall 2026, SEECS NUST  
**Instructor:** Mr. Saud Kamran  
**Verification Date (ESPNcricinfo):** 7 December 2026

---

## 1. Domain Choice and Dataset

**Six Degrees of Cricket** models international cricketers as vertices and shared official matches as undirected, unweighted edges ("two players are linked if they took part in the same listed match, with no self-loops and repeated edges skipped").

- **Real dataset (`data/players.csv`, `data/edges.csv`):** 39 international cricketers across India, Pakistan, Sri Lanka, Australia, England, New Zealand, West Indies, and Afghanistan, connected by 235 unique undirected edges drawn from 6 real matches:
  1. India vs Pakistan — ICC Champions Trophy ODI (23 February 2025, Dubai)
  2. India vs Pakistan — Men's T20 Asia Cup Super Four (21 September 2025, Dubai)
  3. India vs Sri Lanka — ICC Cricket World Cup Final (2 April 2011, Mumbai)
  4. Australia vs Sri Lanka — ICC Cricket World Cup Pool A (8 March 2015, Sydney)
  5. Australia vs England — ICC Cricket World Cup Semi-Final (11 July 2019, Birmingham)
  6. England vs New Zealand — ICC Cricket World Cup Final (14 July 2019, Lord's)
- **Reachability and isolation:** From player 7 (Babar Azam), 36 players (IDs 1–36) are reachable, with multi-hop shortest chains up to 5 links (e.g., Babar Azam -> Virat Kohli -> Lasith Malinga -> Mitchell Starc -> Jos Buttler -> Kane Williamson). Three players (ID 37 Wasim Akram, ID 38 Brian Lara, ID 39 Rashid Khan) share no listed match with anyone in the dataset and demonstrate unreachable queries (`-1`).
- **Edge-case fixtures (`data/fixtures/`):** Five synthetic sets (`empty`, `single`, `triangle`, `bad_records`, `bad_edges`) verify boundary and validation behavior.

---

## 2. System Architecture

All four components operate over **one shared record store**:

- `LinkedList` owns every `Node` (`Record rec`, `int index`, `Node* next`) allocated on the heap and frees them in `~LinkedList()`.
- `HashTable` stores `Bucket` chains pointing directly to `LinkedList` `Node*` pointers (`hash = id % tableSize`), so hash lookup and list traversal return the exact same `Node*` address.
- `Graph` stores an undirected adjacency list indexed by `Node::index` (`0 .. V-1`), backed by a hand-built linked `Queue` for BFS and shortest-chain reconstruction.
- `MaxHeap` stores an array of `Node*` pointers keyed by `odiMatches` (ties broken by lower `id`) and is built bottom-up from the `LinkedList` in `O(n)`.

No STL containers (`vector`, `list`, `deque`, `stack`, `queue`, `map`, `unordered_map`, `set`, `priority_queue`) appear in `src/*`.

---

## 3. Complexity and Trade-Offs

Let $n$ be the number of player records, $V$ the number of vertices, and $E$ the number of undirected edges.

| Component | Operation | Complexity | Justification | Trade-Off vs Alternative |
|---|---|---|---|---|
| **LinkedList** | Insert at tail; search by ID; traversal | $O(1)$; $O(n)$; $\Theta(n)$ | Maintaining a `tail` pointer makes appends constant time, while ID search and full iteration must walk `next` pointers sequentially. | A dynamic array offers $O(1)$ random access and better cache locality, but resizing copies all elements; a linked list cannot jump to position $k$. |
| **HashTable** | Insert & find (avg); find (worst) | $O(1)$; $O(n)$ | Under a uniform `id % tableSize` distribution with load factor $\le 0.5$, bucket chains stay $O(1)$ on average; if all keys collide into one bucket, lookup degrades to a linear scan. | A balanced BST guarantees $O(\log n)$ worst-case lookup and ordered traversal, while open addressing avoids `Bucket` pointers but clusters and complicates deletion. |
| **Graph** | BFS / DFS; add edge (prepends); edge check | $O(V+E)$; $O(1)$ insert ($O(\text{deg})$ dedup); $O(\text{deg})$ | Each vertex is enqueued/visited at most once and each undirected edge list entry is scanned twice; edge lookup walks one vertex's adjacency chain. | An adjacency matrix supports $O(1)$ edge existence checks, but uses $\Theta(V^2)$ memory and $\Theta(V^2)$ traversal, which is wasteful for sparse match graphs. |
| **MaxHeap** | Build; extract max; top-$K$ | $O(n)$; $O(\log n)$; $O(n + K \log n)$ | Bottom-up Floyd heapify sifts only internal nodes ($O(n)$), and each of $K$ extractions sifts down along the tree height $O(\log n)$. | Full sorting costs $O(n \log n)$ and ranks every element unnecessarily for top-5; scanning the list $K$ times costs $O(nK)$. |

---

## 4. Timing Comparison (Hash Table vs. Linear List Scan)

Compiled with `g++ -std=c++17 -O2 -Wall -Wextra` **without sanitizers** (`tools/benchmark.cpp`). Each size $N$ ran 7 trials of a fixed 2,000-lookup batch (80% hits spread across the store, 20% misses), reporting the median elapsed time in microseconds:

| $N$ | Hash Table Size | Hash Median ($\mu$s) | List Scan Median ($\mu$s) | Speedup (List / Hash) |
|---:|---:|---:|---:|---:|
| 1,000 | 2,003 | 20.40 | 10,093.10 | 494.76x |
| 2,000 | 4,001 | 36.40 | 25,496.60 | 700.46x |
| 4,000 | 8,009 | 43.20 | 47,001.30 | 1,087.99x |
| 8,000 | 16,001 | 59.40 | 77,273.90 | 1,300.91x |
| 16,000 | 32,003 | 67.40 | 267,072.40 | 3,962.50x |

**Observations:** As $N$ doubles, the linear list scan roughly doubles from $10.1\text{ ms}$ ($N=1{,}000$) to $77.3\text{ ms}$ ($N=8{,}000$) and jumps by $3.46\times$ at $N=16{,}000$ ($267.1\text{ ms}$) once the linked-list nodes spill out of CPU cache and pointer chasing incurs main-memory latency. Meanwhile, the hash table stays flat in the tens of microseconds ($20.4\text{--}67.4\ \mu\text{s}$), with the modest uptick attributable to larger bucket-table working sets exceeding L1/L2 cache.

---

## 5. Testing Summary

All code compiles cleanly with `-Wall -Wextra` (zero warnings) and passes the STL container check (`stl-check: clean`):

- **`test_linkedlist` (4/4 passed):** empty list, single record, multi-insert index assignment & traversal, missing-ID lookup.
- **`test_hashtable` (4/4 passed):** empty table, forced collision (`tableSize = 3` for IDs `1, 4, 7`), duplicate insert rejection, missing-ID lookup in both collided and empty buckets.
- **`test_graph` (5/5 passed):** `addEdge` validation (self-loop, out-of-range, repeated edge, undirected symmetry), single vertex, triangle cycle termination (BFS & DFS), multi-hop shortest chain, unreachable target (`-1`).
- **`test_heap` (4/4 passed):** empty heap, `buildFrom` + descending `extractMax`, tie-breaking by lower `id`, `topK` clamped when $K > \text{size}$.
- **`test_loader` (5/5 passed):** `empty`, `single`, `triangle`, `bad_records` (both with and without `HashTable`), and `bad_edges` (unknown ID, self-loop, repeated edge).
- **`integration_test` (passed):** loads all 39 real players and 235 edges, verifies `HashTable::find` pointer identity against `LinkedList` for every record, checks Top-5 leaderboard IDs `[22, 25, 24, 37, 23]`, verifies 36 BFS/DFS reachable players from ID 7, verifies the 5-link shortest chain to ID 35, and confirms IDs 37–39 are unreachable.

---

## 6. What Does Not Work / Limitations

1. **Sanitizers on Windows MinGW64:** Local compilation on Windows MSYS2 MinGW64 (`g++ 16.2.0`) lacks `libasan`/`libubsan` (`cannot find -lasan`). The `Makefile` retains `-fsanitize=address,undefined` for Linux/WSL `g++` verification prior to final submission.
2. **CSV quoting:** `CSVLoader` splits strictly on `,` and assumes player names, countries, and roles do not contain embedded commas or quoted fields.
3. **`MaxHeap::topK` consumes heap state:** `topK` extracts elements via `extractMax()`, so calling `buildFrom(list)` is required before a second `topK` call on the same heap instance.
4. **Static snapshot:** Player ODI career numbers reflect figures verified on 7 December 2026 and do not auto-update from live matches.

---

## 7. Attribution and Team Contributions

- **Reused/reference structure:** Starter header contracts (`src/*.h`), `Makefile`, and `data/fixtures/` provided in the project skeleton; standard course lab concepts (Lab 3 linked list, Lab 10 heap, Lab 13 separate-chaining hash table, Lab 14 adjacency-list graph & BFS/DFS) implemented from scratch with raw pointers.
- **AI tools acknowledgement:** AI assistance was used for boilerplate scaffolding, test-case organization, and formatting the report/slides; all component logic, complexity analyses, and dataset checks were reviewed and verified by the team.

### Individual Role Contributions
- **Role 1 — Storage (Mohad Aamir Chaudhry):** Implemented `LinkedList` (`insertTail`, `findById`, destructor cleanup) and player/edge CSV parsing in `CSVLoader`, plus `test_linkedlist`.
- **Role 2 — Validation & Lookup (Muhammad Rabi Basit):** Implemented `HashTable` (separate chaining, `id % tableSize`, forced-collision support), validation counters/reporting, `tools/generate_data.cpp`, `tools/benchmark.cpp`, and `test_hashtable`.
- **Role 3 — Smart Feature (Fatima Tuz Zahra):** Implemented `MaxHeap` (`buildFrom` bottom-up heapify, `extractMax`, `topK`, lower-ID tie-break) and `test_heap`.
- **Role 4 — Graph & Data (Adeena):** Curated and verified the 39-player, 6-match dataset (`data/players.csv`, `data/edges.csv`), computed `docs/expected_answers.txt`, and implemented `Queue`, `Graph` (`addEdge`, `bfs`, `dfs`, `shortestChain`), and `test_graph`.
- **Role 5 — Test & Integration (Laiba Naeem):** Built `test_loader.cpp`, `integration_test.cpp`, `src/main.cpp` CLI/demo flow, verification runs, and assembled the design report and presentation slides.
