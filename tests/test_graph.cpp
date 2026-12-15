#include "check.h"
#include <iostream>
#include "../src/Graph.h"

namespace {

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
}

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
    testShortestChainMultiHop();
    testUnreachableReturnsMinusOne();
    testDeepPathDfsNoStackOverflow();
    testStarHubDedup();
    std::cout << "test_graph: 7/7 tests passed\n";
    return 0;
}
