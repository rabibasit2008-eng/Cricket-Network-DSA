# Six Degrees of Cricket: Design Report

**Course:** CS-250 Data Structures and Algorithms, BSAI-2K25-A, Fall 2026, SEECS NUST  
**Instructor:** Mr. Saud Kamran  

**Team:**

| Member | Reg. No | Role |
|---|---|---|
| Mohad Aamir Chaudhry | 569717 | 1. Storage |
| Muhammad Rabi Basit | 572945 | 2. Validation & lookup |
| Fatima Tuz Zahra | 548819 | 3. Smart feature |
| Adeena | 545474 | 4. Graph & data |
| Laiba Naeem | 552001 | 5. Test & integration |

**Domain:** A, Social / interest network · **Smart feature:** Track A (max-heap leaderboard)  
**Dataset verification source and date:** ESPNcricinfo scorecards and player profiles, 7 December 2026 (IDs 1 to 39); Wikipedia player pages and published scorecards, 21 December 2026 (IDs 40 to 60)

We've laid this out the same way as section 9 of our project plan: the domain and dataset first, then each component's design, complexity, the timing test, testing, limitations, attribution and finally who did what.

---

## 1. Domain and Dataset

**Why cricket and Domain A:** two cricketers who played in the same game already "know" each other, so the sport gives you a social network for free. Asking how many matches separate two players is just a reachability question (BFS/DFS) or a shortest-chain question. And every record already has a matches count, which makes a "most-capped players" leaderboard easy to build.

**Edge definition (fixed at kickoff, also in the README):** two players get an *undirected, unweighted* edge if **both played in the same listed match**, on either side. That means cycles are everywhere, since every match turns into a clique. We reject self-loops. If the same pair shows up twice, we report it and skip the second copy (that rule is ours, the handout doesn't ask for it).

**Input files (handout §6):**

| File | Columns |
|---|---|
| `data/players.csv` (records) | `id,name,country,role,odiMatches,odiRuns,battingAvg,odiWickets`, same order as `src/record.h`; `name` is the label |
| `data/edges.csv` (edges) | `source_id,target_id[,weight]`; a weight column is allowed but ignored, since the graph is unweighted |
| `data/matches.csv` (match list, our own extra) | `match_id,title,date,venue,player_ids`, with the IDs separated by spaces; only used to say which match links two players |

**Real dataset:** 60 cricketers (IDs 1 to 60) from 9 countries. Seven real matches give us 429 unique edges:

1. India vs Pakistan, ICC Champions Trophy ODI (23 Feb 2025, Dubai)
2. India vs Pakistan, Men's T20 Asia Cup Super Four (21 Sep 2025, Dubai)
3. India vs Sri Lanka, ICC Cricket World Cup Final (2 Apr 2011, Mumbai)
4. Australia vs Sri Lanka, ICC Cricket World Cup Pool A (8 Mar 2015, Sydney)
5. Australia vs England, ICC Cricket World Cup Semi-Final (11 Jul 2019, Birmingham)
6. England vs New Zealand, ICC Cricket World Cup Final (14 Jul 2019, Lord's)
7. New Zealand vs South Africa, ICC Cricket World Cup Semi-Final (24 Mar 2015, Auckland)

We picked these so they chain into each other (IND-PAK, then IND-SL, SL-AUS, AUS-ENG, ENG-NZ and NZ-SA). Because of that the shortest chains get long: Babar Azam (7) to Kane Williamson (35) is 5 hops, and Babar to AB de Villiers (54) is 6. Wasim Akram (37), Brian Lara (38) and Rashid Khan (39) don't share a match with anybody, which is how we test the unreachable case. Dhoni and Muralitharan both have exactly 350 ODIs, so the tie-break gets tested too. We wrote the hand-computed answers into `docs/expected_answers.txt` before writing the tests that check against them.

**Fixtures (`data/fixtures/<name>/players.csv + edges.csv`):** `empty` (edge case 1), `single` (edge case 2), `bad_records` (duplicate ID, edge case 3), `bad_edges` (unknown ID, self-loop, repeated edge) and `triangle` (to make sure cycles terminate).

**Where we differ from the project plan:**

- In the plan's draft, an edge meant *teammates in the same XI* (franchise games included), and each record had `debutYear, intlMatches`.
- What we actually built uses *same match* edges and ODI stats. By Checkpoint 1 we'd already collected and checked this dataset, and swapping verified facts for a new, unchecked set that late felt like the bigger risk.
- What that changes:
  - The heap ranks by `odiMatches`, not all-format `intlMatches`.
  - Opponents in a listed match are linked, not only teammates.
  - The files are `players.csv` plus one folder per fixture, instead of `records.csv`, `empty.csv` and so on.
- The ranking key is still a field stored in the record. So the heap still runs off the list on its own (Checkpoint 2), which is what the plan asked for.

---

## 2. Design per Component

There is **one store**, and every component uses it. The loader fills the linked list a single time. After that the hash table and the heap only keep pointers into those list nodes, and the graph numbers its vertices using each node's `index`. When a user types an ID, the hash index turns it into a node. No record is ever copied.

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

Each class that owns memory declares its copy constructor and assignment operator `private`. If anyone copies one by mistake (and sets up a double `delete`), it simply won't compile. There are no STL containers anywhere in `src/`: `make stl-check` and `verify.ps1` both grep for 21 container names and headers. From the standard library, `src/` only uses `std::string` and stream I/O, and `std::chrono` shows up only in `tools/benchmark.cpp`.

### 2.1 Component 1: Record store (Role 1)

- **Structure:** a singly linked list with `head` and `tail`. Each `Node` has a `Record rec`, an `int index` (its position, which doubles as its graph vertex) and `Node* next`.
- **Started from:** Lab 3 (singly linked list).
- **What changed:**
  - `Node` now carries the project's `Record` and an `index`.
  - We added a `tail` pointer so appending is O(1).
  - Copying is turned off, because the list is the only owner.
  - We added `CSVLoader`, which keeps validation counters.
- **Interface:** `insertTail(rec)`, `findById(id)` (a scan), `size()` and `first()` (gives you the head to walk from). The destructor frees every node.
- **Loader rules (handout §6-7):**
  - **Rejected and reported:** a duplicate ID, an edge to an ID that doesn't exist, a self-loop, a repeated edge.
  - **Rejected as malformed:** the wrong number of columns, a bad or non-positive ID, an empty text field, a bad or negative number, a quote that's never closed.
  - **Accepted:** a UTF-8 BOM, CRLF line endings and quoted fields.
  - For each problem the loader prints a message to stderr with the line number, and adds one to the right counter in `LoadReport`.
- **Trade-off vs. a dynamic array:**
  - An array would let us jump to any position in O(1), it plays much nicer with the cache (you can see this in §4), and once sorted it supports binary search.
  - The catch is growth. Resizing copies every record to a new block, and that would leave the hash, the heap and the graph all holding dangling `Node*` pointers.
  - With the list, a node never moves once it exists, and growing is cheap. What we give up: no jumping straight to position *k*, every search is a scan, and each record costs an extra pointer plus its own allocation.

### 2.2 Component 2: Hash index (Role 2)

- **Structure:** an array of bucket chains (separate chaining). The chains hold `Node*` pointers into the list, and `hash = id mod tableSize`.
- **Started from:** Lab 13.
- **What changed:**
  - Buckets now point at list nodes. In the lab they owned their own copies of the records.
  - You pass the table size to the constructor, which is how `HashTable(3)` forces a collision.
  - `insert` refuses duplicates.
  - There's an optional auto-resize to a prime size once the load factor would go past 0.75. It's off by default to keep the collision tests deterministic; `main` switches it on.
- **Interface:** `insert(node)` (gives back `false` for a duplicate ID), `find(id)`, `size()`, `bucketCount()`.
- **Where it is used:** checking for duplicates during loading, looking up both ends of every edge, and every ID typed into the CLI.
- **Trade-offs:**
  - A balanced BST like AVL guarantees O(log n) even in the worst case, and walks the IDs in order. Normal lookups are slower though, and inserts need rotations.
  - Open addressing doesn't need the bucket pointers and is kinder to the cache. But clusters build up as the table fills, and deleting gets awkward.
  - `id mod M` works perfectly for our sequential IDs. Someone could still pick IDs that are all equal mod M, and then everything lands in one chain.

### 2.3 Component 3: Graph and BFS/DFS (Role 4)

- **Structure:** an array of edge-list heads, one per record index, plus an array of degrees. An undirected edge goes in both lists.
  - BFS uses our own linked `Queue`, a `visited` array and a `parent` array (the parents are what give us the shortest chain).
  - DFS is iterative, using our own linked `IntStack`. A very deep graph can't blow the call stack that way.
- **Started from:** Lab 4 (linked queue) and Lab 14 (adjacency-list graph, BFS/DFS).
- **What changed:**
  - Vertices are now list-node indices.
  - We added checks for self-loops, out-of-range vertices and repeated edges.
  - We added the shortest chain, built from BFS parent pointers.
  - The recursive DFS from the lab is now iterative.
- **Interface:** `addEdge(a, b)`, `hasEdge(a, b)`, `bfs(start, order)`, `dfs(start, order)`, `shortestChain(a, b, path)` (gives −1 when there's no path), `vertexCount()`.
- **Which match links them:** `MatchList` is a small linked list of matches, each with the IDs of the players who were in it. For every step of a shortest chain, `findShared(a, b)` walks that list and gives back the first match both players were in, and the CLI prints it. The graph doesn't know about matches at all. The cost is one pass over the line-ups per link, which is nothing for 7 matches.
- **Cycles:** a vertex is marked visited the first time we reach it, and after that it's never queued or visited again. So the match cliques and the triangle fixture can't send us round in circles.
- **Trade-off vs. an adjacency matrix:**
  - With a matrix you can check whether an edge exists in O(1). But it takes O(V²) memory, and BFS becomes O(V²) because you have to read every row.
  - The list is O(V+E) for both. Our price is the duplicate-edge check, which slows down as a vertex's degree goes up.

### 2.4 Component 4: Max-heap leaderboard, Track A (Role 3)

- **Structure:** a max-heap of `Node*` stored in an array. The key is `odiMatches`. If two keys are equal, the lower `id` wins, so the output is the same every run.
- **Started from:** Lab 10 (binary max-heap).
- **What changed:**
  - It holds `Node*` pointers, not values.
  - It's built bottom-up (Floyd's method) straight from the list.
  - We added the tie-break.
  - `topK` doesn't destroy the heap any more; it pops from a scratch copy instead.
- **Interface:** `buildFrom(list)`, `extractMax()`, `topK(k, out)` (if K is bigger than the heap it's cut down to the size), `size()`.
- **Runs on Component 1 alone:** all it needs is a stored field. That's why it already worked at Checkpoint 2, before there was any graph.
- **Trade-offs:**
  - Sorting everything (Track B) costs O(n log n) and gives you every rank. That's a waste when all you want is the top 5.
  - Scanning for the max K times is O(nK). For K = 5 that's fine, but it gets worse faster.
  - An AVL tree keyed on (matches, id) could handle updates in O(log n). It would cost rotations and more pointers per node.
  - Our `topK` copies the array on every call, which is O(n). We accepted that so the heap stays intact afterwards.

---

## 3. Complexity Table

n = records, V = vertices (= n), E = edges, M = table size, α = n/M (load factor), K = leaderboard size.

| Component | Operation | Best | Worst | One-sentence justification |
|---|---|---|---|---|
| **1 Linked list** | `insertTail` | Θ(1) | Θ(1) | Thanks to the tail pointer, we never walk the list. |
| | `findById` | Θ(1) | Θ(n) | It stops at the first match, so the head costs one step and a missing ID costs all n, which makes it O(n) and Ω(1). |
| | traversal / destructor | Θ(n) | Θ(n) | Each node is visited once and only once. |
| **2 Hash table** | `find`, `insert` | Θ(1) | Θ(n) | One `%` and then a walk down a chain: Θ(1 + α) on average, so Θ(1) while α stays bounded, and Θ(n) if every key lands in the same chain. |
| | rehash (auto-resize) | n/a | Θ(n + M) | It only happens when the table roughly doubles, so per insert it works out to amortized O(1). |
| **3 Graph** | `addEdge`, `hasEdge` | Θ(1) | Θ(min(deg a, deg b)) | The repeated-edge check scans whichever adjacency list is shorter, and then we do two O(1) prepends. |
| | `bfs`, `dfs`, `shortestChain` | Θ(V) | Θ(V + E) | Clearing `visited` is Θ(V), and after that each reached vertex is handled once and each of its edges looked at once. |
| **4 Heap** | `buildFrom` | Θ(n) | Θ(n) | Bottom-up heapify costs the sum of the node heights, which is O(n). |
| | `extractMax` | Θ(1) | Θ(log n) | It's one sift-down, and the heap is ⌊log₂ n⌋ tall. |
| | `topK` | Θ(n) | Θ(n + K log n) | We copy the array in O(n) and then do K extractions. |

Memory: the list is Θ(n), the hash is Θ(M + n) pointers, the graph Θ(V + E) and the heap Θ(n) pointers. Nothing gets stored twice.

---

## 4. Timing Comparison: Hash Lookup vs. Linked-List Scan

The handout (§8) asks for exactly one comparison, and this is it. It's `tools/benchmark.cpp`, following the method in §7 of our plan:

- **Data:** N = 1,000 / 2,000 / 4,000 / 8,000 / 16,000 synthetic records from `tools/synthetic.h`. That's the same generator `tools/generate_data.cpp` uses to write CSVs. The records go into the list and get indexed by a hash table whose size is a prime above 2N (so α ≤ 0.5).
- **Workload:** the same batch every time, **10,000 lookups for IDs sitting in the last 10% of the list**, which keeps the scan close to its worst case.
- **Measurement:** `std::chrono::steady_clock`, 7 runs for each size, and we report the median.
- **Build:** `g++ 16.1.0 -O2` with **no sanitizers** (ASan throws off timings), on a Windows 11 laptop, run through `scripts/verify.ps1 -Bench`.

| N | Table size | List scan (ms) | Hash lookup (ms) | Ratio |
|---:|---:|---:|---:|---:|
| 1,000 | 2,003 | 30.165 | 0.021 | 1,457× |
| 2,000 | 4,001 | 60.489 | 0.023 | 2,676× |
| 4,000 | 8,009 | 115.297 | 0.028 | 4,177× |
| 8,000 | 16,001 | 232.064 | 0.034 | 6,805× |
| 16,000 | 32,003 | 1,143.625 | 0.055 | 20,831× |

**Does it match the stated Big-O?**

- **List: yes, Θ(n).** Between 1,000 and 8,000, every time N doubles the scan time goes up by 2.01, then 1.91, then 2.01. That's as linear as it gets. The jump to 16,000 is ×4.9, which is *worse* than linear, and we got the same thing on a second run (1,125 ms). The algorithm didn't change; it still visits twice as many nodes. What changed is the hardware side. At 16,000 records the nodes (three `std::string`s each) stop fitting in the CPU caches, so following each `next` pointer turns into a trip to main memory and every node costs more. An array would be hit far less by this (see §2.1).
- **Hash: yes, Θ(1) on average.** N goes up 16 times. The 10,000 lookups go from 0.021 ms to 0.055 ms, roughly 2 to 5 ns each. It isn't perfectly flat, because bigger tables are a bit worse for the cache as well, but it's nowhere close to growing with N.
- The ratio climbs more or less in step with N, which is what you'd expect from Θ(n) against Θ(1).

Your exact numbers will depend on your machine. To re-run: `make bench && ./build/benchmark`, or `verify.ps1 -Bench`.

---

## 5. Testing Summary

Everything listed here was actually run. Every check goes through `CHECK(...)` (`tests/check.h`). Unlike `assert`, it doesn't disappear under `-DNDEBUG`, and when it fails it prints the expression and the line.

### 5.1 The plan's 17 unit tests (T1-T17)

Each one is marked `Plan Tn` in the test code.

| # | Component | Test | Where |
|---|---|---|---|
| T1 | 1 List | Insert 3 → size 3, insertion order kept | `test_linkedlist::testMultipleInsertsAndTraversal` |
| T2 | 1 List | `findById` existing ID → right record | `test_linkedlist::testSingleRecord` |
| T3 | 1 List | `findById` missing ID → null | `test_linkedlist::testMissingIdReturnsNull` |
| T4 | 1 List | Loading the real records file → 60 records (and 429 edges), 0 rejected | `test_loader::testRealDatasetCounts` |
| T5 | 2 Hash | Insert then find → same node as the list | `test_hashtable::testInsertThenFindSameNodeAsList` |
| T6 | 2 Hash | Duplicate ID → `false`, size unchanged | `test_hashtable::testDuplicateInsertRejected` |
| T7 | 2 Hash | Missing ID → null (collided and empty bucket) | `test_hashtable::testMissingId` |
| T8 | 2 Hash | IDs forced into one bucket (M = 3) all found | `test_hashtable::testForcedCollision` |
| T9 | 3 Graph | BFS = hand-computed reachable set | `test_graph::testBfsMatchesHandComputedSet`; on real data in `integration_test` |
| T10 | 3 Graph | BFS from an isolated player → only itself | `test_graph::testIsolatedVertexReachesOnlyItself`; real IDs 37-39 in `integration_test` |
| T11 | 3 Graph | BFS and DFS on the triangle terminate, 3 distinct players | `test_graph::testTriangleCycleTerminates` |
| T12 | 3 Graph | Shortest chain has the expected length and path | `test_graph::testShortestChainMultiHop`; 7 → 35 = 5 links and 7 → 54 = 6 links in `integration_test` |
| T13 | 3 Graph | Self-loop rejected | `test_graph::testAddEdgeValidationAndSymmetry`; on load in `test_loader` |
| T14 | 4 Heap | `extractMax` → most matches first | `test_heap::testBuildAndExtractOrder` |
| T15 | 4 Heap | Top-5 = hand ranking (22, 25, 24, 37, 23) | `test_heap::testTop5MatchesHandRanking`; real data in `integration_test` |
| T16 | 4 Heap | Equal matches → lower ID first | `test_heap::testTieBreakByLowerId` |
| T17 | 4 Heap | K > count → all records, no error | `test_heap::testTopKClampedToSize` |

We also wrote some tests the plan didn't ask for:

- an empty list, an empty table and an empty heap;
- prime auto-resize over 1,000 keys;
- `Queue` (4 tests);
- a DFS over 200,000 vertices that doesn't overflow the stack, and a star with 30,000 edges;
- `topK` leaving the heap intact;
- the loader fixtures, plus files with a BOM, CRLF endings, quoted fields and malformed rows;
- the match list: good and bad rows, and finding every match two players share.

In total that's 37 tests in 6 unit suites, plus the 5 edge-case tests and the integration test. Broken down by component: C1 has 4 (plus 8 loader tests), C2 has 6, C3 has 4 queue and 9 graph tests, and C4 has 6. Every component clears the minimum of 3.

### 5.2 The five required edge cases (handout §9, `tests/test_edge_cases.cpp`)

| # | Edge case | What is checked |
|---|---|---|
| 1 | Empty dataset | Loading `empty` gives 0 records and doesn't crash; hash `find` → null; BFS, DFS and shortest chain give 0 / −1; heap `topK` → 0 and `extractMax` → null |
| 2 | Single record | The list, the hash (same node), BFS/DFS (only itself), the shortest chain to itself and `topK(5)` → 1 all behave |
| 3 | Duplicate-ID insert | `bad_records`: the duplicate is rejected and reported, the first row stays, the counts don't change; calling `hash.insert` directly with the same ID → `false` |
| 4 | Missing-ID lookup | IDs 0, −5, 61 and 9999 → null from both the list and the hash; an edge pointing at unknown ID 99 is rejected on load |
| 5 | Forced collision | `HashTable(3)` with real players 1, 4, 7 and 10 (all in bucket 1): each one comes back as the same node the list has; ID 13 (same bucket, never inserted) → null; a duplicate inside the chain gets rejected. The CLI prints the bucket number for each. |

### 5.3 Integration test (`tests/integration_test.cpp`)

It loads the real 60 players and 429 edges and then checks:

- **Hash vs. list:** for *every* record in the list, `hash.find` hands back that same node with the same data.
- **Heap:** the top 5 come out as 22, 25, 24, 37, 23, which is what we worked out by hand.
- **BFS:** starting from ID 7 it reaches exactly IDs 1 to 36 and 40 to 60, which is 57 players (worked out by hand), and DFS reaches the same 57.
- **Isolated players:** IDs 37 to 39 only reach themselves.
- **Shortest chain:** 7 to 35 is 5 links, and every step along the way is a real edge. 7 to 54 is 6 links. 7 to 37 can't be reached.
- **Match list:** for all 1,770 pairs of players, there's an edge exactly when some listed match has both of them.

### 5.4 Build and sanitizer results

| Build | Result |
|---|---|
| WSL Ubuntu, g++ 15.2.0: `-std=c++17 -Wall -Wextra -g -fsanitize=address,undefined -fno-sanitize-recover=all` (`make all`, or `verify.ps1 -Sanitize`) | 0 warnings; 8/8 suites pass; `--demo` passes; **no ASan, UBSan or LeakSanitizer reports** |
| Windows, MinGW-W64 g++ 16.1.0: `-Wall -Wextra -Werror` (`verify.ps1`) | 0 warnings; 8/8 suites pass; `--demo` exits 0 |
| Extra: `-Wpedantic -Wshadow` on every source file | 0 warnings |
| STL grep | `stl-check: clean` |

We also ran the interactive menu under the sanitizers and threw bad input at it: letters, too few or too many values, an option that doesn't exist, unknown IDs, K = 0, K > n, end of input, and the empty dataset. It printed a clear message every time. Nothing crashed.

---

## 6. What Does Not Work / Known Limitations

1. **The dataset isn't the one in the planning draft** (§1). We used same-match edges and ODI stats where the draft had same-XI edges, `debutYear` and `intlMatches`. None of the code cares about this, but it does mean our leaderboard is "most ODI caps", not "most international caps".
2. **The sanitizers can't run natively on Windows**, because MinGW doesn't ship `libasan`/`libubsan`. We run them under WSL.
3. **You can't delete or update anything.** The list, hash, graph and heap get built once per run. There's no way to remove or edit a record, and if two rows share an ID the loader keeps the *first*.
4. **The repeated-edge check slows down with degree.** Matches are cliques, so some players end up with a lot of neighbours and `addEdge` costs O(min(deg)). With 429 edges you'd never notice. With thousands of matches you would.
5. **The hash function is just `id mod M`.** IDs chosen to collide would push lookups to Θ(n). And with `autoResize` off (the default, which the collision demo relies on) the table never grows.
6. **The timings** (§4) were all taken on one machine. The 16,000-record point is affected by the cache, and the hash column (tens of µs in total) moves by a few µs from run to run.
7. **It's a snapshot.** The stats are as we checked them in December 2026. IDs 40 to 60 come from Wikipedia, and we haven't checked those against ESPNcricinfo yet. Eoin Morgan's 248 ODIs include 23 for Ireland.
8. **We're not claiming any bonus.** The shortest chain is ordinary BFS with parent pointers, which is part of Component 3. It isn't Dijkstra, and it isn't the recursive degrees-of-separation bonus either.

---

## 7. Attribution

- **Lab code reused** (more detail in §2):
  - Component 1: Lab 3.
  - Component 2: Lab 13.
  - Component 3: Lab 4 (queue) and Lab 14 (graph).
  - Component 4: Lab 10.
  Every one of these started from the owning member's own lab submission.
- **Teammates' code:** each component belongs to the member listed against it in §8. The shared integration code (`main.cpp` and the build scripts) is Role 5's.
- **AI tools (handout §11):** AI assistance was used.
- **Bonus:** none claimed.

---

## 8. Contributions

- **Role 1, Storage (Mohad Aamir Chaudhry, 569717):** `LinkedList` (`insertTail`, `findById`, ownership and the destructor), the player and edge CSV parsing in `CSVLoader`, and the Component 1 unit tests (`test_linkedlist`).
- **Role 2, Validation & lookup (Muhammad Rabi Basit, 572945):** load validation (duplicate IDs, edges to unknown IDs, self-loops, `LoadReport`), `HashTable` (chaining, `id mod M`, forced-collision support, auto-resize), the synthetic data generator and benchmark in `tools/`, the §4 timing comparison, and `test_hashtable`.
- **Role 3, Smart feature (Fatima Tuz Zahra, 548819):** `MaxHeap` (bottom-up build, `extractMax`, the non-destructive `topK`, the tie-break), `test_heap`, and §2.4 plus the heap rows of §3.
- **Role 4, Graph & data (Adeena, 545474):** picked and checked the original 39-player, 6-match dataset and wrote `docs/expected_answers.txt`; built `Queue` and `Graph` (`addEdge`, `hasEdge`, `bfs`, the iterative `dfs`, `shortestChain`), plus `test_queue` and `test_graph`.
- **Role 5, Test & integration (Laiba Naeem, 552001):** the test harness (`check.h`), `test_loader`, `test_edge_cases`, `integration_test`, `src/main.cpp` (the CLI and `--demo`), the `Makefile` and `scripts/verify.ps1` (sanitizer build), and putting the report and slides together.
