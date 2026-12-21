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
- **60 real cricketers**, IDs `1..60` (ID 7 = Babar Azam). 1-39 checked on ESPNcricinfo (7 December 2026), 40-60 from Wikipedia (21 December 2026).
- **429 undirected edges** from 7 real matches:
  - IND vs PAK (Champions Trophy ODI, Feb 2025 & Asia Cup T20I, Sep 2025)
  - IND vs SL (CWC 2011 Final) -> AUS vs SL (CWC 2015) -> AUS vs ENG (CWC 2019 SF) -> ENG vs NZ (CWC 2019 Final) -> NZ vs SA (CWC 2015 SF)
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

## Slide 5 — Hash vs. List Timing (`-O2`, No Sanitizers)
10,000 lookups of IDs in the last 10% of the list (near worst case), median of 7 runs:

| N | List scan (ms) | Hash (ms) | Ratio |
|---:|---:|---:|---:|
| 1,000 | 30.2 | 0.021 | 1,457× |
| 2,000 | 60.5 | 0.023 | 2,676× |
| 4,000 | 115.3 | 0.028 | 4,177× |
| 8,000 | 232.1 | 0.034 | 6,805× |
| 16,000 | 1,143.6 | 0.055 | 20,831× |

- The list doubles with N (×2.0, ×1.9, ×2.0): $\Theta(n)$. The jump at 16,000 is a cache effect.
- The hash stays at a few ns per lookup: $\Theta(1)$ average.

---

## Slide 6 — Demo Script (5 minutes)
1. **Load + validation (Role 2):** `bad_records` (1 duplicate ID), `bad_edges` (1 unknown ID, 1 self-loop, 1 repeated edge), each rejected and reported.
2. **Store + lookup (Roles 1, 2):** list all 60 players; ID 7 (Babar Azam) via the hash returns the same `Node*` as the list.
3. **Forced collision (Role 2):** `HashTable(3)`, IDs 1, 4, 7, 10 in bucket 1, all found; duplicate rejected.
4. **Top-5 (Role 3):** Sachin 463, Mahela 448, Sangakkara 404, Wasim 356, Dhoni 350 (beats Muralitharan's 350 on lower ID).
5. **Graph (Role 4):** 57 reachable from Babar Azam; 5-link chain to Kane Williamson, 6-link chain to AB de Villiers; Wasim Akram unreachable.
6. **Tests (Role 5):** `verify.ps1 -Sanitize`: 8 suites (plan T1–T17, the 5 edge cases, the integration test) pass with ASan + UBSan + LSan clean; `stl-check: clean`.
