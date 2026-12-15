#include "check.h"
#include <iostream>
#include "../src/Graph.h"

namespace {

// Plan T13: a self-loop edge is rejected (also out-of-range and repeated edges).
void testAddEdgeValidationAndSymmetry() {
    Graph g(4);
    CHECK(g.vertexCount() == 4);
    CHECK(g.addEdge(0, 0) == false);   // self-loop
    CHECK(g.addEdge(-1, 2) == false);  // out of range
    CHECK(g.addEdge(1, 4) == false);   // out of range
    CHECK(g.addEdge(0, 2) == true);
    CHECK(g.hasEdge(0, 2) == true);
    CHECK(g.hasEdge(2, 0) == true);    // undirected
    CHECK(g.addEdge(2, 0) == false);   // repeated edge
}

void testSingleVertex() {
    Graph g(1);
    int order[1] = {-1};
    CHECK(g.bfs(0, order) == 1 && order[0] == 0);
    order[0] = -1;
    CHECK(g.dfs(0, order) == 1 && order[0] == 0);
    int path[1] = {-1};
    CHECK(g.shortestChain(0, 0, path) == 1 && path[0] == 0);
}

// Plan T11: BFS and DFS on the triangle terminate and visit exactly 3 players.
void testTriangleCycleTerminates() {
    Graph g(3);
    CHECK(g.addEdge(0, 1));
    CHECK(g.addEdge(1, 2));
    CHECK(g.addEdge(0, 2));

    int bfsOrder[3] = {-1, -1, -1};
    int bfsCount = g.bfs(0, bfsOrder);
    CHECK(bfsCount == 3);

    bool seen[3] = {false, false, false};
    for (int i = 0; i < 3; ++i) {
        CHECK(bfsOrder[i] >= 0 && bfsOrder[i] < 3);
        CHECK(!seen[bfsOrder[i]]);
        seen[bfsOrder[i]] = true;
    }

    int dfsOrder[3] = {-1, -1, -1};
    int dfsCount = g.dfs(0, dfsOrder);
    CHECK(dfsCount == 3);
    bool dfsSeen[3] = {false, false, false};
    for (int i = 0; i < 3; ++i) {
        CHECK(dfsOrder[i] >= 0 && dfsOrder[i] < 3);
        CHECK(!dfsSeen[dfsOrder[i]]);
        dfsSeen[dfsOrder[i]] = true;
    }
}

// Plan T9: BFS from a chosen vertex equals a hand-computed reachable set.
// Hand drawing: 0-1, 0-2, 2-3 form one component; 4-5 another; 6 alone.
// Expected from 0: {0, 1, 2, 3}, and BFS visits hop 1 (1, 2) before hop 2 (3).
void testBfsMatchesHandComputedSet() {
    Graph g(7);
    g.addEdge(0, 1);
    g.addEdge(0, 2);
    g.addEdge(2, 3);
    g.addEdge(4, 5);
    int order[7];
    int reached = g.bfs(0, order);
    CHECK(reached == 4);
    CHECK(order[0] == 0);
    CHECK(order[3] == 3);  // the only 2-hop vertex comes last
    bool in[7] = {false, false, false, false, false, false, false};
    for (int i = 0; i < reached; ++i) {
        in[order[i]] = true;
    }
    CHECK(in[0] && in[1] && in[2] && in[3]);
    CHECK(!in[4] && !in[5] && !in[6]);
}

// Plan T10: BFS from an isolated vertex returns only itself.
void testIsolatedVertexReachesOnlyItself() {
    Graph g(4);
    g.addEdge(0, 1);
    g.addEdge(1, 2);
    int order[4] = {-1, -1, -1, -1};
    CHECK(g.bfs(3, order) == 1 && order[0] == 3);
    CHECK(g.dfs(3, order) == 1 && order[0] == 3);
    int path[4];
    CHECK(g.shortestChain(3, 0, path) == -1);
}

// Plan T12: shortest chain has the expected length and path.
void testShortestChainMultiHop() {
    Graph g(5);
    g.addEdge(0, 1);
    g.addEdge(1, 2);
    g.addEdge(2, 3);
    g.addEdge(3, 4);

    int path[5] = {-1, -1, -1, -1, -1};
    int len = g.shortestChain(0, 4, path);
    CHECK(len == 5);
    for (int i = 0; i < 5; ++i) {
        CHECK(path[i] == i);
    }
}

void testUnreachableReturnsMinusOne() {
    Graph g(4);
    g.addEdge(0, 1);
    g.addEdge(2, 3);

    int path[4];
    CHECK(g.shortestChain(0, 3, path) == -1);
    int order[4];
    CHECK(g.bfs(0, order) == 2);
}

void testDeepPathDfsNoStackOverflow() {
    const int n = 200000;
    Graph g(n);
    for (int i = 0; i + 1 < n; ++i) {
        CHECK(g.addEdge(i, i + 1));
    }
    int* order = new int[n];
    int reached = g.dfs(0, order);
    CHECK(reached == n);
    CHECK(order[0] == 0);
    CHECK(order[n - 1] == n - 1);
    delete[] order;
}

void testStarHubDedup() {
    const int n = 30001;
    Graph g(n);
    for (int i = 1; i < n; ++i) {
        CHECK(g.addEdge(0, i));
    }
    CHECK(g.hasEdge(0, 15000) == true);
    CHECK(g.hasEdge(15000, 0) == true);
    CHECK(g.addEdge(0, 15000) == false);  // repeated edge rejected quickly
    CHECK(g.addEdge(15000, 0) == false);
    int* order = new int[n];
    CHECK(g.bfs(0, order) == n);
    delete[] order;
}

}  // namespace

int main() {
    testAddEdgeValidationAndSymmetry();
    testSingleVertex();
    testTriangleCycleTerminates();
    testBfsMatchesHandComputedSet();
    testIsolatedVertexReachesOnlyItself();
    testShortestChainMultiHop();
    testUnreachableReturnsMinusOne();
    testDeepPathDfsNoStackOverflow();
    testStarHubDedup();
    std::cout << "test_graph: 9/9 tests passed\n";
    return 0;
}
