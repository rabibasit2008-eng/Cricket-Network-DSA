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
    CHECK(pRep.loaded == 60);
    CHECK(pRep.rejectedDuplicateId == 0);
    CHECK(list.size() == 60);
    CHECK(hash.size() == 60);

    Graph graph(list.size());
    LoadReport eRep;
    CHECK(loadEdges("data/edges.csv", list, graph, eRep));
    CHECK(eRep.loaded == 429);
    CHECK(eRep.rejectedUnknownId == 0);
    CHECK(eRep.rejectedSelfLoop == 0);
    CHECK(eRep.skippedRepeatedEdge == 0);

    // 1. Confirm hash finds every record in list with identical pointer and data
    Node* byIndex[60];
    for (int i = 0; i < 60; ++i) {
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

    // 3. BFS reachable set from player 7 (Babar Azam): 57 players
    //    (ids 1..36 and 40..60), 37..39 unreachable
    Node* babar = hash.find(7);
    CHECK(babar != nullptr);
    int order[60];
    int reached = graph.bfs(babar->index, order);
    CHECK(reached == 57);

    bool reachedId[61];
    for (int i = 0; i < 61; ++i) {
        reachedId[i] = false;
    }
    for (int i = 0; i < reached; ++i) {
        int id = byIndex[order[i]]->rec.id;
        CHECK(id >= 1 && id <= 60);
        CHECK(!reachedId[id]);
        reachedId[id] = true;
    }
    for (int id = 1; id <= 60; ++id) {
        bool isolated = (id >= 37 && id <= 39);
        CHECK(reachedId[id] == !isolated);
    }

    // DFS visits the exact same connected component
    CHECK(graph.dfs(babar->index, order) == 57);

    // Isolated real players reach only themselves (plan T10 on the real data)
    for (int id = 37; id <= 39; ++id) {
        Node* iso = hash.find(id);
        CHECK(iso != nullptr);
        CHECK(graph.bfs(iso->index, order) == 1 && order[0] == iso->index);
    }

    // 4. Shortest chain: Babar Azam (7) to Kane Williamson (35) = 5 links (6 nodes)
    Node* kane = hash.find(35);
    CHECK(kane != nullptr);
    int path[60];
    int pathLen = graph.shortestChain(babar->index, kane->index, path);
    CHECK(pathLen == 6);
    CHECK(byIndex[path[0]]->rec.id == 7);
    CHECK(byIndex[path[5]]->rec.id == 35);
    for (int i = 0; i + 1 < pathLen; ++i) {
        CHECK(graph.hasEdge(path[i], path[i + 1]));
    }

    // Babar Azam (7) to AB de Villiers (54) = 6 links (7 nodes)
    Node* abd = hash.find(54);
    CHECK(abd != nullptr);
    CHECK(graph.shortestChain(babar->index, abd->index, path) == 7);

    // 5. matches.csv explains the graph exactly: two players share an edge if and
    //    only if some listed match has both of them.
    MatchList matches;
    LoadReport mRep;
    CHECK(loadMatches("data/matches.csv", hash, matches, mRep));
    CHECK(mRep.loaded == 7 && mRep.totalRejected() == 0);
    for (int i = 0; i < 60; ++i) {
        for (int j = i + 1; j < 60; ++j) {
            const Match* m = matches.findShared(byIndex[i]->rec.id, byIndex[j]->rec.id);
            CHECK(graph.hasEdge(i, j) == (m != nullptr));
        }
    }
    CHECK(matches.findShared(7, 1)->title == "India vs Pakistan - Champions Trophy");
    CHECK(matches.findShared(52, 54)->date == "24 Mar 2015");

    // Unreachable check: Babar Azam (7) to Wasim Akram (37)
    Node* wasim = hash.find(37);
    CHECK(wasim != nullptr);
    CHECK(graph.shortestChain(babar->index, wasim->index, path) == -1);

    std::cout << "integration_test: ALL CHECKS PASSED\n";
    return 0;
}
