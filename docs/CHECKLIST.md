# Six Degrees of Cricket — Submission Checklist

Maps every requirement of the CS-250 project handout to the file or command that proves it.

## One-command verification

Windows (native build + tests + demo, the WSL sanitizer pipeline, and the benchmark):

```powershell
powershell -ExecutionPolicy Bypass -File scripts/verify.ps1 -Sanitize -Bench
```

Linux / WSL only:

```bash
make all && make bench && ./build/benchmark
```

---

## Handout §12 self-check (the grading checklist)

| # | Requirement | Status | Evidence |
|---:|---|---|---|
| 1 | Compiles with `g++ -Wall -fsanitize=address,undefined`: zero warnings, zero ASan/LSan errors; readable and formatted | Done | WSL Ubuntu g++ 15.2.0, `make all` (`-Wall -Wextra -fsanitize=address,undefined -fno-sanitize-recover=all`): 0 warnings, 8/8 suites and `--demo` pass, no ASan/UBSan/LSan reports. Windows: `-Wall -Wextra -Werror` clean. Report §5. |
| 2 | Follows the shared `Record` struct, interfaces and README conventions | Done | `src/record.h`, `src/*.h`, README "Coding Conventions" |
| 3 | No STL containers in Components 1–4 | Done | `make stl-check` / `verify.ps1` → `stl-check: clean` (21 container names + headers grepped in `src/`) |
| 4 | Duplicate record ID rejected and reported on load | Done | `loadPlayers` (stderr message + `rejectedDuplicateId`), `bad_records` fixture, `test_loader`, `test_edge_cases`, demo |
| 5 | Edge to unknown ID rejected and reported on load | Done | `loadEdges` (stderr message + `rejectedUnknownId`), `bad_edges` fixture, `test_loader`, `test_edge_cases`, demo |
| 6 | Forced hash collision handled and shown | Done | `test_hashtable` (`M = 3`, IDs 1, 4, 7), `test_edge_cases` (real players 1, 4, 7, 10), CLI option 3 / `--demo` |
| 7 | Hash lookup and list traversal return identical data | Done | `integration_test` (all 60 records, pointer and data equality), CLI options 1–2 / `--demo` |
| 8 | BFS/DFS reachable set matches hand computation | Done | `docs/expected_answers.txt` → `integration_test` (IDs 1–36 and 40–60 from ID 7; 37–39 unreachable) |
| 9 | Smart feature output matches hand computation | Done | `docs/expected_answers.txt` → `integration_test` (Top-5 = 22, 25, 24, 37, 23), `test_heap` |
| 10 | Complexity table (O / Ω / Θ with justification) for all 4 components | Done | Report §3.1–3.4 |
| 11 | Exactly one timing comparison, 4–5 sizes | Done | `tools/benchmark.cpp`, report §4 (N = 1,000 … 16,000) |
| 12 | Trade-offs discussed for every component | Done | Report §3.1–3.4 ("Trade-off" paragraphs) |
| 13 | Report states what does not work / was not tested | Done | Report §6 |
| 14 | Lab code, teammates' code and AI use acknowledged | **Team to confirm** | Report §7. Each member must check that the lab-lineage line and the AI-use paragraph are accurate for their own component. |
| 15 | Specific contribution paragraph per member, matching kickoff role | **Team to confirm** | Report §7. Check against the roles recorded at kickoff. |
| 16 | Every member ready to present and explain their own part | **Team to confirm** | `docs/slides/slides.pptx` (and `slides.pdf`), `--demo`; viva prep below |
| 17 | Bonus ≤ 5 points, only if all 4 components work | N/A | No bonus claimed |
| 18 | No GUI, database, deployment or extra algorithms | Done | Console + CSV only; shortest chain is BFS (Component 3) |

---

## Handout §9 required tests

| Requirement | Where |
|---|---|
| ≥ 3 unit tests per component (≥ 12) | C1: `test_linkedlist` 4 (+ `test_loader` 8) · C2: `test_hashtable` 6 · C3: `test_queue` 4 + `test_graph` 9 · C4: `test_heap` 6 (includes plan T1–T17) |
| Edge case: empty dataset | `test_edge_cases::testEmptyDataset` (loader, list, hash, graph, heap) |
| Edge case: single record | `test_edge_cases::testSingleRecord` |
| Edge case: duplicate-ID insert rejected | `test_edge_cases::testDuplicateIdRejected` (on load and directly on the hash) |
| Edge case: lookup of a missing ID | `test_edge_cases::testLookupMissingId` (list and hash; also an unknown-ID edge) |
| Edge case: forced hash collision | `test_edge_cases::testForcedCollision`, `test_hashtable::testForcedCollision` |
| Integration test | `tests/integration_test.cpp` (hash ⇔ list for every record, BFS vs. hand answer, Top-K vs. hand answer) |

---

## Project-plan alignment

| Plan item | Status |
|---|---|
| Plan tests T1–T17 | Done: labelled `Plan Tn` in the test sources; map in report §5.1 |
| Timing method (5 sizes, 10,000 near-end lookups, -O2, median, ms) | Done: `tools/benchmark.cpp` using the shared generator `tools/synthetic.h`; report §4 |
| Demo script (6 steps) | Done: `--demo` covers steps 1–5 (including "list all players"); step 6 = `verify.ps1 -Sanitize` |
| Report outline (8 sections) | Done: `docs/report/report.md` §1–§8 |
| Edge definition / Record fields (same XI; `debutYear`, `intlMatches`) | **Differs, by decision:** kept the verified same-match dataset with ODI fields; stated in report §1 and §6 |
| Optional bonus (merge-sort by debut year) | Not attempted; no bonus claimed |

---

## Viva prep (project plan §11)

Each member explains their own code, how it connects to the others (everything points at `LinkedList` nodes; `Node::index` is the graph vertex), and does one live modification. **Do not pre-write the drills.** Practise them yourself.

| Role | Likely questions | Live-modify drill |
|---|---|---|
| 1 Storage | Why a tail pointer? What does the destructor free, and how does ASan confirm no leaks? How does the loader handle a blank line or a missing field? When would a dynamic array be better? | Add `countByCountry(country)` |
| 2 Validation & lookup | Why `id mod tableSize`, and what is the load factor? Show a collision and how chaining resolves it. Average vs. worst case? Why is the hash flat and the list rising in §4? | Change the table size or hash function and rerun the collision test, or add `remove(id)` |
| 3 Smart feature | Walk through sift-down. Why is bottom-up build O(n)? Why is extract-max O(log n)? How does the heap share the list's store? | Make it a min-heap, or rank by another field (e.g. `odiRuns`) |
| 4 Graph & data | Why does `visited` stop infinite loops? BFS vs. DFS in code? List vs. matrix? How is the chain rebuilt from `parent`? | Add `degree(id)`, or stop BFS at depth k |
| 5 Test & integration | What does each of the 5 edge cases prove? What do ASan and UBSan each catch? Why were the expected answers written first? How does the integration test link all four components? | Add a deliberately failing `CHECK` and show the harness reports it |
