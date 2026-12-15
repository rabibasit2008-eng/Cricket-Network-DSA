#ifndef GRAPH_H
#define GRAPH_H
#include "Queue.h"

// Component 3 (Role 4). Undirected, unweighted adjacency list, one edge list
// per list-node index. Edges stored in both directions. No self-loops.
struct Edge {
    int to;
    Edge* next;
};

class Graph {
    Edge** adj;
    int* deg;
    int vertices;
    Graph(const Graph&);
    Graph& operator=(const Graph&);
public:
    explicit Graph(int vertices);
    ~Graph();
    bool addEdge(int a, int b);                 // false: self-loop, out of range, or repeated
    bool hasEdge(int a, int b) const;           // O(min(deg a, deg b))
    int bfs(int start, int* order) const;       // fills order[], returns count reached
    int dfs(int start, int* order) const;       // same contract as bfs
    int shortestChain(int from, int to, int* path) const;  // nodes on path, or -1 if unreachable
    int vertexCount() const;
};

#endif
