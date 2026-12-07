#include <cassert>
#include <iostream>
#include "../src/LinkedList.h"
#include "../src/HashTable.h"
#include "../src/Graph.h"
#include "../src/MaxHeap.h"
#include "../src/CSVLoader.h"

int main() {
    LinkedList list;
    HashTable hash(79);
    LoadReport pRep;
    assert(loadPlayers("data/players.csv", list, &hash, pRep));
    assert(pRep.loaded == 39);
    assert(pRep.rejectedDuplicateId == 0);
    assert(list.size() == 39);
    assert(hash.size() == 39);

    Graph graph(list.size());
    LoadReport eRep;
    assert(loadEdges("data/edges.csv", list, graph, eRep));
    assert(eRep.loaded == 235);
    assert(eRep.rejectedUnknownId == 0);
    assert(eRep.rejectedSelfLoop == 0);
    assert(eRep.skippedRepeatedEdge == 0);

    // 1. Confirm hash finds every record in list with identical pointer and data
    Node* byIndex[39];
    for (int i = 0; i < 39; ++i) {
        byIndex[i] = nullptr;
    }
    for (Node* cur = list.first(); cur != nullptr; cur = cur->next) {
        Node* found = hash.find(cur->rec.id);
        assert(found == cur);
        assert(found->rec.name == cur->rec.name);
        assert(found->rec.odiMatches == cur->rec.odiMatches);
        byIndex[cur->index] = cur;
    }
    assert(hash.find(9999) == nullptr);
    assert(hash.find(7)->rec.name == "Babar Azam");

    // 2. Top-5 by ODI matches matches docs/expected_answers.txt
    MaxHeap heap(list.size());
    heap.buildFrom(list);
    Node* top5[5];
    assert(heap.topK(5, top5) == 5);
    const int expectedTop5Ids[5] = {22, 25, 24, 37, 23};
    for (int i = 0; i < 5; ++i) {
        assert(top5[i]->rec.id == expectedTop5Ids[i]);
    }

    // 3. BFS reachable set from player 7 (Babar Azam): 36 players (ids 1..36), 37..39 unreachable
    Node* babar = hash.find(7);
    assert(babar != nullptr);
    int order[39];
    int reached = graph.bfs(babar->index, order);
    assert(reached == 36);

    bool reachedId[40];
    for (int i = 0; i < 40; ++i) {
        reachedId[i] = false;
    }
    for (int i = 0; i < reached; ++i) {
        int id = byIndex[order[i]]->rec.id;
        assert(id >= 1 && id <= 36);
        assert(!reachedId[id]);
        reachedId[id] = true;
    }
    for (int id = 1; id <= 36; ++id) {
        assert(reachedId[id]);
    }
    assert(!reachedId[37] && !reachedId[38] && !reachedId[39]);

    // DFS visits the exact same connected component
    assert(graph.dfs(babar->index, order) == 36);

    // 4. Shortest chain: Babar Azam (7) to Kane Williamson (35) = 5 links (6 nodes)
    Node* kane = hash.find(35);
    assert(kane != nullptr);
    int path[39];
    int pathLen = graph.shortestChain(babar->index, kane->index, path);
    assert(pathLen == 6);
    assert(byIndex[path[0]]->rec.id == 7);
    assert(byIndex[path[5]]->rec.id == 35);
    for (int i = 0; i + 1 < pathLen; ++i) {
        assert(graph.hasEdge(path[i], path[i + 1]));
    }

    // Unreachable check: Babar Azam (7) to Wasim Akram (37)
    Node* wasim = hash.find(37);
    assert(wasim != nullptr);
    assert(graph.shortestChain(babar->index, wasim->index, path) == -1);

    std::cout << "integration_test: ALL CHECKS PASSED\n";
    return 0;
}
