# Six Degrees of Cricket
**A Player-Network Analyzer Built from Hand-Made Data Structures in C++**  
CS-250 Data Structures and Algorithms | BSAI-2K25-A | Fall 2026 | SEECS NUST

---

## Slide 1 — Problem & Domain
- **Goal:** Answer console queries over international cricketers linked by shared matches:
  - *Who is this player?* (ID lookup)
  - *Who is reachable from this player?* (connected component)
  - *How many links separate two players, and through whom?* (shortest chain)
  - *Who are the top-5 most-capped ODI players?* (leaderboard)
- **Hard Rule:** C++17 with raw pointers & manual memory management; **zero STL containers** in Components 1–4.

---

## Slide 2 — Dataset & Edge Definition
- **39 real cricketers** verified on ESPNcricinfo (7 December 2026), IDs `1..39` (ID 7 = Babar Azam).
- **235 undirected edges** from 6 real matches:
  - IND vs PAK (Champions Trophy ODI, Feb 2025 & Asia Cup T20I, Sep 2025)
  - IND vs SL (CWC 2011 Final) -> AUS vs SL (CWC 2015) -> AUS vs ENG (CWC 2019 SF) -> ENG vs NZ (CWC 2019 Final)
- **Unreachable players:** Wasim Akram (37), Brian Lara (38), Rashid Khan (39).
- **5 synthetic fixtures:** `empty`, `single`, `triangle`, `bad_records`, `bad_edges`.

---

## Slide 3 — System Architecture (One Shared Store)
```
CSV files --> CSVLoader (validation) --> LinkedList (sole owner of Nodes)
                                            |
                    +-----------------------+-----------------------+
                    v                       v                       v
              HashTable                 MaxHeap                   Graph
           (Node* buckets)           (Node* array)          (vertex index adj)
```
- Nothing is copied: `HashTable::find(id)` and `LinkedList::findById(id)` return the exact same `Node*`.

---

## Slide 4 — Components & Complexity
| Component | Design | Complexity | Trade-Off |
|---|---|---|---|
| **LinkedList** | Head + tail pointers, `index` | Insert $\Theta(1)$; find best $\Theta(1)$, worst $\Theta(n)$ | Dynamic array: faster, but realloc moves nodes |
| **HashTable** | Separate chaining, `id mod M` | Avg $\Theta(1+\alpha)$, worst $\Theta(n)$ | AVL: $O(\log n)$ worst case, slower average |
| **Graph** | Adjacency list + `Queue` / `IntStack` | BFS/DFS $\Theta(V+E)$ | Matrix: $\Theta(1)$ edge check, $\Theta(V^2)$ space |
| **MaxHeap** | Array of `Node*`, bottom-up build | Build $\Theta(n)$, Top-$K$ $\Theta(n + K\log n)$ | Full sort wastes $\Theta(n\log n)$ |

---

## Slide 5 — Hash vs. List Benchmark (`-O2`, No Sanitizers)
2,000 lookups per trial (80% hits, 20% misses), median of 7 trials:

| N | Hash (µs) | List (µs) | Speed-up |
|---:|---:|---:|---:|
| 1,000 | 22.2 | 5,172.1 | 233× |
| 2,000 | 29.8 | 10,019.8 | 336× |
| 4,000 | 70.0 | 23,251.1 | 332× |
| 8,000 | 52.4 | 42,387.1 | 809× |
| 16,000 | 67.5 | 124,128.1 | 1,839× |

- List time roughly doubles when N doubles: $\Theta(n)$. Hash time stays flat: $\Theta(1)$ average.

---

## Slide 6 — Validation, Testing & Demo Order
1. **Validation:** `bad_records` (1 duplicate ID) and `bad_edges` (1 unknown ID, 1 self-loop, 1 repeated edge), all rejected and reported.
2. **Hash vs. list lookup:** ID 7 (Babar Azam), same `Node*` address.
3. **Forced collision:** `HashTable(3)` with IDs 1, 4, 7, 10 all in bucket 1; all found; duplicate rejected.
4. **Top-5 leaderboard:** Sachin (463), Mahela (448), Sangakkara (404), Wasim (356), Dhoni (350, beats Muralitharan's 350 by lower ID).
5. **BFS/DFS and shortest chain:** 36 reachable from Babar Azam; 5-link chain to Kane Williamson; Wasim Akram unreachable.
6. **Tests:** 8 suites, including the 5 required edge cases and the integration test, all passing; ASan + UBSan + LSan clean (WSL); `stl-check: clean`.
