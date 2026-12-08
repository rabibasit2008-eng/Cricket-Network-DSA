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
| **LinkedList** | Head + tail pointers, `index` | Insert $\Theta(1)$, Find $\Omega(1)/O(n)$ | Dynamic array copies on resize |
| **HashTable** | Separate chaining, `id % M` | Best $\Omega(1)$, Avg $\Theta(1)$, Worst $O(n)$ | BST is $O(\log n)$ worst case |
| **Graph** | Adjacency list + `Queue` / `IntStack` | BFS/DFS $O(V+E)$, Edge check $\Omega(1)/O(\min(\deg_a,\deg_b))$ | Matrix costs $\Theta(V^2)$ space |
| **MaxHeap** | Array of `Node*`, bottom-up | Build $\Theta(n)$, Top-$K$ $O(n + K\log n)$ | Full sort wastes $\Theta(n\log n)$ |

---

## Slide 5 — Hash vs. List Benchmark (`-O2`, No Sanitizers)
2,000 lookups/trial, median of 7 trials:
- `N = 1,000`: Hash `44.30 us` vs List `12,313.60 us` (**277.96x**)
- `N = 2,000`: Hash `37.40 us` vs List `25,266.00 us` (**675.56x**)
- `N = 4,000`: Hash `43.90 us` vs List `43,459.50 us` (**989.97x**)
- `N = 8,000`: Hash `67.10 us` vs List `63,093.90 us` (**940.30x**)
- `N = 16,000`: Hash `74.50 us` vs List `345,953.80 us` (**4,643.68x**)

---

## Slide 6 — Validation, Testing & Demo Order
1. **Validation rejections:** `bad_records` (1 duplicate ID) & `bad_edges` (1 unknown ID, 1 self-loop, 1 repeated edge), plus BOM/CRLF/quoted & malformed row tests.
2. **Hash vs List lookup:** ID 7 (Babar Azam) pointer equality verified.
3. **Forced collision:** `HashTable(3)` with IDs `1, 4, 7, 10` in bucket 1.
4. **Top-5 Leaderboard:** Sachin (463), Mahela (448), Sangakkara (404), Wasim (356), MS Dhoni (350, beats Muralitharan 350 by lower ID).
5. **BFS & Shortest Chain:** 36 reachable from Babar Azam; 5-link chain to Kane Williamson; Wasim Akram unreachable.
6. **Tests:** 31 unit/loader checks across 6 suites + integration test + widened `stl-check: clean`.
