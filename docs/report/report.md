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
- `HashTable` stores `Bucket` chains pointing directly to `LinkedList` `Node*` pointers (`hash = id % tableSize`), so hash lookup and list traversal return the exact same `Node*` address. An optional `autoResize` flag (disabled by default for deterministic forced-collision tests, enabled in `main.cpp`) rehashes to the next prime when load factor exceeds `0.75`.
- `Graph` stores an undirected adjacency list and vertex degree array indexed by `Node::index` (`0 .. V-1`), backed by a hand-built linked `Queue` for BFS/shortest-chain and a hand-built linked `IntStack` for iterative DFS.
- `MaxHeap` stores an array of `Node*` pointers keyed by `odiMatches` (ties broken by lower `id`), is built bottom-up from the `LinkedList` in $\Theta(n)$, and preserves its state during `topK()` by extracting from a temporary pointer array.

No STL containers (`vector`, `list`, `deque`, `stack`, `queue`, `map`, `unordered_map`, `set`, `priority_queue`) appear in `src/*`.

---

## 3. Complexity and Trade-Offs

Let $n$ be the number of player records, $V$ the number of vertices, and $E$ the number of undirected edges.

| Component | Operation | Complexity | Justification | Trade-Off vs Alternative |
|---|---|---|---|---|
| **LinkedList** | `insertTail`; `findById`; traversal | Insert: $\Theta(1)$; Find: best $\Omega(1)$, worst $O(n)$; Traversal: $\Theta(n)$ | Maintaining a `tail` pointer makes appends constant time, while ID search returns immediately if the head matches and otherwise walks up to $n$ `next` pointers. | A dynamic array offers $O(1)$ random access and better CPU cache locality, but resizing copies all elements; a linked list avoids reallocation at the cost of sequential search. |
| **HashTable** | `insert` & `find` | Best $\Omega(1)$, avg $\Theta(1)$, worst $O(n)$ | Under a uniform `id % tableSize` distribution with load factor $\le 0.5$, bucket chains stay constant length on average, whereas all keys colliding into one bucket degrades lookup to a linear chain scan. | A balanced BST guarantees $O(\log n)$ worst-case lookup and sorted iteration, while open addressing avoids `Bucket` allocations but suffers clustering and more complex deletion. |
| **Graph** | `bfs` / `dfs` / `shortestChain`; `addEdge`; `hasEdge` | Traversal/path: $O(V+E)$; `hasEdge`: best $\Omega(1)$, worst $O(\min(\text{deg}(a), \text{deg}(b)))$; `addEdge`: $O(\min(\text{deg}(a), \text{deg}(b)))$ dedup + $O(1)$ prepend | Each vertex is visited at most once and each undirected edge's two adjacency entries are scanned once; `hasEdge` scans the shorter of the two endpoints' adjacency chains (avoiding hub bottlenecks on star graphs) before `addEdge` prepends both directions. | An adjacency matrix gives $\Theta(1)$ edge existence checks, but requires $\Theta(V^2)$ memory and $\Theta(V^2)$ traversal time, which is wasteful for sparse match graphs. |
| **MaxHeap** | `buildFrom`; `extractMax`; `topK` | `buildFrom`: $\Theta(n)$; `extractMax`: best $\Omega(1)$, worst $O(\log n)$; `topK`: $O(n + K \log n)$ | Bottom-up Floyd heapify sifts only internal nodes in linear time, and `topK` copies $n$ pointers and pops $K$ times along tree height $O(\log n)$ without mutating the heap. | Full sorting costs $\Theta(n \log n)$ and ranks every element unnecessarily for small $K$; scanning the list $K$ times costs $\Theta(nK)$. |

---

## 4. Timing Comparison (Hash Table vs. Linear List Scan)

Compiled with `g++ -std=c++17 -O2 -Wall -Wextra` **without sanitizers** (`tools/benchmark.cpp`). Each size $N$ ran 7 trials of a fixed 2,000-lookup batch (80% hits spread across the store, 20% misses), reporting the median elapsed time in microseconds:

| $N$ | Hash Table Size | Hash Median ($\mu$s) | List Scan Median ($\mu$s) | Speedup (List / Hash) |
|---:|---:|---:|---:|---:|
| 1,000 | 2,003 | 44.30 | 12,313.60 | 277.96x |
| 2,000 | 4,001 | 37.40 | 25,266.00 | 675.56x |
| 4,000 | 8,009 | 43.90 | 43,459.50 | 989.97x |
| 8,000 | 16,001 | 67.10 | 63,093.90 | 940.30x |
| 16,000 | 32,003 | 74.50 | 345,953.80 | 4,643.68x |

**Observations:** As $N$ doubles from $1{,}000$ to $8{,}000$, the linear list scan scales roughly linearly ($12.3\text{ ms} \to 25.3\text{ ms} \to 43.5\text{ ms} \to 63.1\text{ ms}$) and then jumps $5.48\times$ at $N=16{,}000$ ($346.0\text{ ms}$) once linked-list nodes spill out of CPU cache and pointer chasing hits main-memory latency. Meanwhile, the hash table stays nearly flat in the tens of microseconds ($37.4\text{--}74.5\ \mu\text{s}$), matching the stated $\Theta(1)$ average vs. $O(n)$ scan complexity.

---

## 5. Testing Summary

All code compiles cleanly with `g++ -std=c++17 -Wall -Wextra` (zero warnings) and passes the widened STL container check (`stl-check: clean`). All 7 test executables (31 unit/loader assertions + end-to-end integration test) and the `--demo` smoke run pass:

- **`test_linkedlist` (4/4 passed):** empty list, single record, multi-insert index assignment & traversal, missing-ID lookup.
- **`test_hashtable` (5/5 passed):** empty table, forced collision (`tableSize = 3` for IDs `1, 4, 7`), duplicate insert rejection, missing-ID lookup in both collided and empty buckets, and prime auto-resizing across 1,000 keys.
- **`test_queue` (4/4 passed):** empty queue behavior, single enqueue/dequeue, FIFO ordering with interleaved drain & reuse, large batch destructor cleanup.
- **`test_graph` (7/7 passed):** `addEdge` validation (self-loop, out-of-range, repeated edge, undirected symmetry), single vertex, triangle cycle termination (BFS & iterative DFS), multi-hop shortest chain, unreachable target (`-1`), 200,000-vertex deep-path iterative DFS (no stack overflow), and 30,000-edge star hub deduplication.
- **`test_heap` (5/5 passed):** empty heap, `buildFrom` + descending `extractMax`, tie-breaking by lower `id`, `topK` clamped when $K > \text{size}$, non-destructive `topK` preserving heap state across repeated calls.
- **`test_loader` (6/6 passed):** `empty`, `single`, `triangle`, `bad_records` (both with and without `HashTable`), `bad_edges` (unknown ID, self-loop, repeated edge), and malformed/BOM/CRLF/quoted CSV rows + 3-column weighted edge acceptance.
- **`integration_test` (passed):** loads all 39 real players and 235 edges, verifies `HashTable::find` pointer identity against `LinkedList` for every record, checks Top-5 leaderboard IDs `[22, 25, 24, 37, 23]`, verifies 36 BFS/DFS reachable players from ID 7, verifies the 5-link shortest chain to ID 35, and confirms IDs 37–39 are unreachable.

---

## 6. What Does Not Work / Not Tested Locally

1. **Sanitizers on Windows MinGW-W64:** Local compilation on Windows MinGW-W64 (`g++ 16.1.0`) lacks `libasan` and `libubsan` (`cannot find -lasan` / `-lubsan`), and WSL is inaccessible in this environment (`Wsl/E_ACCESSDENIED`). Therefore `-fsanitize=address,undefined` builds were **not executed locally on Windows**; the `Makefile` retains `-fsanitize=address,undefined` for Linux `g++` verification prior to final submission.
2. **Dense-clique edge deduplication:** While `Graph::hasEdge` scans the shorter adjacency list (`O(min(deg(a), deg(b)))`) so star hubs run in $O(1)$ per edge, adding edges between two high-degree hubs in a dense graph still scales with the smaller endpoint's degree (an intentional trade-off vs. a $\Theta(V^2)$ adjacency matrix).
3. **Static snapshot:** Player ODI career numbers reflect figures verified on 7 December 2026 and do not auto-update from live matches.

---

## 7. Attribution, Lab Lineage, and Team Contributions

### Component Lab Lineage (Started From & What Changed)
- **Component 1 (`LinkedList` + `CSVLoader`):** Started from **Lab 3 (Singly Linked List)**; extended `Node` to hold the project's 8-field `Record` plus a sequential graph `index`, added a `tail` pointer for $O(1)$ append, disabled copying to enforce single ownership, and built `CSVLoader` with BOM/CRLF/quote handling and `LoadReport` validation counters.
- **Component 2 (`HashTable`):** Started from **Lab 13 (Separate-Chaining Hash Table)**; changed buckets to hold `Node*` pointers into `LinkedList` instead of owning copies of `Record`, parameterized `tableSize` in the constructor to support forced-collision testing, and added duplicate-ID rejection in `insert()`.
- **Component 3 (`Queue` + `Graph`):** Started from **Lab 4 (Linked Queue)** and **Lab 14 (Adjacency-List Graph & BFS/DFS)**; adapted `Graph` to store undirected, unweighted match edges indexed by `Node::index`, added duplicate/self-loop guards in `addEdge()`, and added `shortestChain()` using BFS parent pointers on top of our hand-built `Queue`.
- **Component 4 (`MaxHeap`):** Started from **Lab 10 (Binary Max-Heap)**; changed storage to an array of `Node*` pointers, replaced element-by-element insertion with Floyd's bottom-up `buildFrom(const LinkedList&)`, added deterministic lower-`id` tie-breaking on `odiMatches`, and made `topK()` non-destructive using a temporary pointer copy.
- **AI tools acknowledgement:** AI assistance was used for boilerplate scaffolding, test-case organization, bug verification, and formatting the report/slides/tracking checklist; all component logic, complexity analyses, and dataset checks were reviewed and verified by the team.

### Individual Role Contributions
- **Role 1 — Storage (Mohad Aamir Chaudhry):** Implemented `LinkedList` (`insertTail`, `findById`, destructor cleanup) and player/edge CSV parsing and validation in `CSVLoader`, plus `test_linkedlist`.
- **Role 2 — Validation & Lookup (Muhammad Rabi Basit):** Implemented `HashTable` (separate chaining, `id % tableSize`, forced-collision support), validation counters/reporting, `tools/generate_data.cpp`, `tools/benchmark.cpp`, and `test_hashtable`.
- **Role 3 — Smart Feature (Fatima Tuz Zahra):** Implemented `MaxHeap` (`buildFrom` bottom-up heapify, `extractMax`, non-destructive `topK`, lower-ID tie-break) and `test_heap`.
- **Role 4 — Graph & Data (Adeena):** Curated and verified the 39-player, 6-match dataset (`data/players.csv`, `data/edges.csv`), computed `docs/expected_answers.txt`, and implemented `Queue`, `Graph` (`addEdge`, `bfs`, `dfs`, `shortestChain`), `test_queue`, and `test_graph`.
- **Role 5 — Test & Integration (Laiba Naeem):** Built `test_loader.cpp`, `integration_test.cpp`, `src/main.cpp` CLI/demo flow, Windows/Linux verification scripts, project tracking checklist, and assembled the design report and presentation slides.
