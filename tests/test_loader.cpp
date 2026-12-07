#include <cassert>
#include <iostream>
#include "../src/LinkedList.h"
#include "../src/HashTable.h"
#include "../src/Graph.h"
#include "../src/CSVLoader.h"

namespace {

void testEmptyFixture() {
    LinkedList list;
    HashTable hash(7);
    LoadReport pRep;
    assert(loadPlayers("data/fixtures/empty/players.csv", list, &hash, pRep));
    assert(pRep.loaded == 0);
    assert(pRep.rejectedDuplicateId == 0);
    assert(list.size() == 0);

    Graph g(list.size());
    LoadReport eRep;
    assert(loadEdges("data/fixtures/empty/edges.csv", list, g, eRep));
    assert(eRep.loaded == 0);
}

void testSingleFixture() {
    LinkedList list;
    HashTable hash(7);
    LoadReport pRep;
    assert(loadPlayers("data/fixtures/single/players.csv", list, &hash, pRep));
    assert(pRep.loaded == 1);
    assert(list.size() == 1);
    assert(hash.find(1) == list.findById(1));

    Graph g(list.size());
    LoadReport eRep;
    assert(loadEdges("data/fixtures/single/edges.csv", list, g, eRep));
    assert(eRep.loaded == 0);
}

void testTriangleFixture() {
    LinkedList list;
    HashTable hash(11);
    LoadReport pRep;
    assert(loadPlayers("data/fixtures/triangle/players.csv", list, &hash, pRep));
    assert(pRep.loaded == 3);

    Graph g(list.size());
    LoadReport eRep;
    assert(loadEdges("data/fixtures/triangle/edges.csv", list, g, eRep));
    assert(eRep.loaded == 3);

    int order[3];
    assert(g.bfs(0, order) == 3);
    assert(g.dfs(0, order) == 3);
}

void testBadRecordsFixture() {
    // Without hash (nullptr -> list scan fallback)
    LinkedList listNoHash;
    LoadReport repNoHash;
    assert(loadPlayers("data/fixtures/bad_records/players.csv", listNoHash, nullptr, repNoHash));
    assert(repNoHash.loaded == 2);
    assert(repNoHash.rejectedDuplicateId == 1);

    // With hash
    LinkedList list;
    HashTable hash(11);
    LoadReport rep;
    assert(loadPlayers("data/fixtures/bad_records/players.csv", list, &hash, rep));
    assert(rep.loaded == 2);
    assert(rep.rejectedDuplicateId == 1);
    assert(list.findById(1)->rec.name == "Test Player A");
}

void testBadEdgesFixture() {
    LinkedList list;
    HashTable hash(11);
    LoadReport pRep;
    assert(loadPlayers("data/fixtures/bad_edges/players.csv", list, &hash, pRep));
    assert(pRep.loaded == 3);

    Graph g(list.size());
    LoadReport eRep;
    assert(loadEdges("data/fixtures/bad_edges/edges.csv", list, g, eRep));
    assert(eRep.loaded == 1);
    assert(eRep.rejectedUnknownId == 1);
    assert(eRep.rejectedSelfLoop == 1);
    assert(eRep.skippedRepeatedEdge == 1);
    assert(g.hasEdge(0, 1));
}

}  // namespace

int main() {
    testEmptyFixture();
    testSingleFixture();
    testTriangleFixture();
    testBadRecordsFixture();
    testBadEdgesFixture();
    std::cout << "test_loader: 5/5 tests passed\n";
    return 0;
}
