// The five edge cases required by handout section 9, each exercised end-to-end
// through the loader and every component that can see it (list, hash, graph, heap).
// Run from the repository root (fixture paths are relative).
#include <iostream>
#include "check.h"
#include "../src/LinkedList.h"
#include "../src/HashTable.h"
#include "../src/Graph.h"
#include "../src/MaxHeap.h"
#include "../src/CSVLoader.h"

namespace {

// Edge case 1: empty dataset (header-only files).
void testEmptyDataset() {
    LinkedList list;
    HashTable hash(7);
    LoadReport pRep;
    CHECK(loadPlayers("data/fixtures/empty/players.csv", list, &hash, pRep));
    CHECK(pRep.loaded == 0 && pRep.totalRejected() == 0);
    CHECK(list.size() == 0 && list.first() == nullptr);
    CHECK(hash.size() == 0);
    CHECK(hash.find(1) == nullptr);

    Graph g(list.size());
    LoadReport eRep;
    CHECK(loadEdges("data/fixtures/empty/edges.csv", list, &hash, g, eRep));
    CHECK(eRep.loaded == 0);
    CHECK(g.vertexCount() == 0);
    int dummy[1];
    CHECK(g.bfs(0, dummy) == 0);               // no vertex 0 to start from
    CHECK(g.dfs(0, dummy) == 0);
    CHECK(g.shortestChain(0, 0, dummy) == -1);

    MaxHeap heap(list.size());
    heap.buildFrom(list);
    Node* out[3];
    CHECK(heap.size() == 0);
    CHECK(heap.topK(3, out) == 0);
    CHECK(heap.extractMax() == nullptr);
}

// Edge case 2: a single record (and therefore no possible edges).
void testSingleRecord() {
    LinkedList list;
    HashTable hash(7);
    LoadReport pRep;
    CHECK(loadPlayers("data/fixtures/single/players.csv", list, &hash, pRep));
    CHECK(pRep.loaded == 1);
    Node* only = list.first();
    CHECK(only != nullptr && only->index == 0 && only->next == nullptr);
    CHECK(hash.find(1) == only);
    CHECK(list.findById(1) == only);

    Graph g(list.size());
    LoadReport eRep;
    CHECK(loadEdges("data/fixtures/single/edges.csv", list, &hash, g, eRep));
    CHECK(eRep.loaded == 0);
    int order[1] = {-1};
    CHECK(g.bfs(0, order) == 1 && order[0] == 0);   // reaches only itself
    CHECK(g.dfs(0, order) == 1 && order[0] == 0);
    int path[1] = {-1};
    CHECK(g.shortestChain(0, 0, path) == 1 && path[0] == 0);

    MaxHeap heap(list.size());
    heap.buildFrom(list);
    Node* out[5];
    CHECK(heap.topK(5, out) == 1 && out[0] == only);  // K clamped to 1
}

// Edge case 3: a duplicate-ID insert attempt must be rejected.
void testDuplicateIdRejected() {
    // (a) on load: bad_records has id 1 twice; the first row is kept.
    LinkedList list;
    HashTable hash(11);
    LoadReport rep;
    CHECK(loadPlayers("data/fixtures/bad_records/players.csv", list, &hash, rep));
    CHECK(rep.loaded == 2);
    CHECK(rep.rejectedDuplicateId == 1);
    CHECK(list.size() == 2 && hash.size() == 2);
    CHECK(hash.find(1)->rec.name == "Test Player A");

    // (b) directly on the hash index: a second node with the same id.
    Record dupRec = list.first()->rec;
    dupRec.name = "Impostor";
    LinkedList other;
    Node* dupNode = other.insertTail(dupRec);
    CHECK(hash.insert(dupNode) == false);
    CHECK(hash.size() == 2);
    CHECK(hash.find(1) == list.first());
}

// Edge case 4: a lookup for an ID that does not exist (real dataset).
void testLookupMissingId() {
    LinkedList list;
    HashTable hash(79);
    LoadReport pRep;
    CHECK(loadPlayers("data/players.csv", list, &hash, pRep));
    const int missing[4] = {0, -5, 61, 9999};
    for (int i = 0; i < 4; ++i) {
        CHECK(list.findById(missing[i]) == nullptr);
        CHECK(hash.find(missing[i]) == nullptr);
    }
    // ...and an edge that references a missing ID is rejected on load.
    LinkedList l2;
    HashTable h2(11);
    LoadReport r2;
    CHECK(loadPlayers("data/fixtures/bad_edges/players.csv", l2, &h2, r2));
    Graph g(l2.size());
    LoadReport eRep;
    CHECK(loadEdges("data/fixtures/bad_edges/edges.csv", l2, &h2, g, eRep));
    CHECK(eRep.rejectedUnknownId == 1);   // the (1, 99) row
}

// Edge case 5: a hash collision forced on purpose (tableSize = 3) using real
// players: ids 1, 4, 7, 10 all hash to bucket 1 (id % 3 == 1).
void testForcedCollision() {
    LinkedList list;
    LoadReport pRep;
    CHECK(loadPlayers("data/players.csv", list, nullptr, pRep));

    HashTable small(3);
    const int ids[4] = {1, 4, 7, 10};
    for (int i = 0; i < 4; ++i) {
        CHECK(ids[i] % 3 == 1);
        CHECK(small.insert(list.findById(ids[i])));
    }
    CHECK(small.size() == 4);
    CHECK(small.bucketCount() == 3);      // no resize: collisions really happen
    for (int i = 0; i < 4; ++i) {
        Node* viaHash = small.find(ids[i]);
        CHECK(viaHash == list.findById(ids[i]));   // same node, not a copy
        CHECK(viaHash->rec.id == ids[i]);
    }
    CHECK(small.find(7)->rec.name == "Babar Azam");
    CHECK(small.find(13) == nullptr);   // same bucket 1, but never inserted
    CHECK(small.insert(list.findById(4)) == false);  // duplicate inside the chain
}

}  // namespace

int main() {
    testEmptyDataset();
    testSingleRecord();
    testDuplicateIdRejected();
    testLookupMissingId();
    testForcedCollision();
    std::cout << "test_edge_cases: 5/5 required edge cases passed\n";
    return 0;
}
