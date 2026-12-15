#include "check.h"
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
    CHECK(loadPlayers("data/players.csv", list, &hash, pRep));
    CHECK(pRep.loaded == 39);
    CHECK(pRep.rejectedDuplicateId == 0);
    CHECK(list.size() == 39);
    CHECK(hash.size() == 39);

    Graph graph(list.size());
    LoadReport eRep;
    CHECK(loadEdges("data/edges.csv", list, graph, eRep));
    CHECK(eRep.loaded == 235);
    CHECK(eRep.rejectedUnknownId == 0);
    CHECK(eRep.rejectedSelfLoop == 0);
    CHECK(eRep.skippedRepeatedEdge == 0);

    // 1. Confirm hash finds every record in list with identical pointer and data
    Node* byIndex[39];
    for (int i = 0; i < 39; ++i) {
        byIndex[i] = nullptr;
    }
    for (Node* cur = list.first(); cur != nullptr; cur = cur->next) {
        Node* found = hash.find(cur->rec.id);
        CHECK(found == cur);
        CHECK(found->rec.name == cur->rec.name);
        CHECK(found->rec.odiMatches == cur->rec.odiMatches);
        byIndex[cur->index] = cur;
    }
    CHECK(hash.find(9999) == nullptr);
    CHECK(hash.find(7)->rec.name == "Babar Azam");

    // 2. Top-5 by ODI matches matches docs/expected_answers.txt
    MaxHeap heap(list.size());
    heap.buildFrom(list);
    Node* top5[5];
    CHECK(heap.topK(5, top5) == 5);
    const int expectedTop5Ids[5] = {22, 25, 24, 37, 23};
    for (int i = 0; i < 5; ++i) {
        CHECK(top5[i]->rec.id == expectedTop5Ids[i]);
    }

    // 3. BFS reachable set from player 7 (Babar Azam): 36 players (ids 1..36), 37..39 unreachable
    Node* babar = hash.find(7);
    CHECK(babar != nullptr);
    int order[39];
    int reached = graph.bfs(babar->index, order);
    CHECK(reached == 36);

    bool reachedId[40];
    for (int i = 0; i < 40; ++i) {
        reachedId[i] = false;
    }
    for (int i = 0; i < reached; ++i) {
        int id = byIndex[order[i]]->rec.id;
        CHECK(id >= 1 && id <= 36);
        CHECK(!reachedId[id]);
        reachedId[id] = true;
    }
    for (int id = 1; id <= 36; ++id) {
        CHECK(reachedId[id]);
    }
    CHECK(!reachedId[37] && !reachedId[38] && !reachedId[39]);

    // DFS visits the exact same connected component
    CHECK(graph.dfs(babar->index, order) == 36);

    // Isolated real players reach only themselves (plan T10 on the real data)
    for (int id = 37; id <= 39; ++id) {
        Node* iso = hash.find(id);
        CHECK(iso != nullptr);
        CHECK(graph.bfs(iso->index, order) == 1 && order[0] == iso->index);
    }

    // 4. Shortest chain: Babar Azam (7) to Kane Williamson (35) = 5 links (6 nodes)
    Node* kane = hash.find(35);
    CHECK(kane != nullptr);
    int path[39];
    int pathLen = graph.shortestChain(babar->index, kane->index, path);
    CHECK(pathLen == 6);
    CHECK(byIndex[path[0]]->rec.id == 7);
    CHECK(byIndex[path[5]]->rec.id == 35);
    for (int i = 0; i + 1 < pathLen; ++i) {
        CHECK(graph.hasEdge(path[i], path[i + 1]));
    }

    // Unreachable check: Babar Azam (7) to Wasim Akram (37)
    Node* wasim = hash.find(37);
    CHECK(wasim != nullptr);
    CHECK(graph.shortestChain(babar->index, wasim->index, path) == -1);

    std::cout << "integration_test: ALL CHECKS PASSED\n";
    return 0;
}
