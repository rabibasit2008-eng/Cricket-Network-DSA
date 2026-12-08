#include "Graph.h"

namespace {

struct StackNode {
    int value;
    StackNode* next;
};

// Hand-built linked stack for iterative DFS (avoids recursion overflow on deep graphs).
class IntStack {
    StackNode* topNode;
    IntStack(const IntStack&);
    IntStack& operator=(const IntStack&);
public:
    IntStack() : topNode(nullptr) {}
    ~IntStack() {
        while (topNode != nullptr) {
            StackNode* next = topNode->next;
            delete topNode;
            topNode = next;
        }
    }
    void push(int v) {
        topNode = new StackNode{v, topNode};
    }
    int pop() {
        StackNode* tmp = topNode;
        int val = tmp->value;
        topNode = tmp->next;
        delete tmp;
        return val;
    }
    bool empty() const {
        return topNode == nullptr;
    }
};

}  // namespace

Graph::Graph(int numVertices)
    : adj(nullptr), deg(nullptr), vertices(numVertices > 0 ? numVertices : 0) {
    if (vertices > 0) {
        adj = new Edge*[vertices];
        deg = new int[vertices];
        for (int i = 0; i < vertices; ++i) {
            adj[i] = nullptr;
            deg[i] = 0;
        }
    }
}

Graph::~Graph() {
    if (adj != nullptr) {
        for (int i = 0; i < vertices; ++i) {
            Edge* curr = adj[i];
            while (curr != nullptr) {
                Edge* next = curr->next;
                delete curr;
                curr = next;
            }
        }
        delete[] adj;
        adj = nullptr;
    }
    delete[] deg;
    deg = nullptr;
}

bool Graph::hasEdge(int a, int b) const {
    if (a < 0 || a >= vertices || b < 0 || b >= vertices) {
        return false;
    }
    // Graph is undirected: scanning the shorter adjacency list avoids O(hub degree) on stars.
    int src = (deg[a] <= deg[b]) ? a : b;
    int target = (src == a) ? b : a;
    for (Edge* e = adj[src]; e != nullptr; e = e->next) {
        if (e->to == target) {
            return true;
        }
    }
    return false;
}

bool Graph::addEdge(int a, int b) {
    if (a < 0 || a >= vertices || b < 0 || b >= vertices) {
        return false;
    }
    if (a == b) {
        return false;
    }
    if (hasEdge(a, b)) {
        return false;
    }
    adj[a] = new Edge{b, adj[a]};
    adj[b] = new Edge{a, adj[b]};
    ++deg[a];
    ++deg[b];
    return true;
}

int Graph::bfs(int start, int* order) const {
    if (start < 0 || start >= vertices || order == nullptr) {
        return 0;
    }
    bool* visited = new bool[vertices]();
    Queue q;
    visited[start] = true;
    q.enqueue(start);

    int reached = 0;
    while (!q.empty()) {
        int u = q.dequeue();
        order[reached++] = u;
        for (Edge* e = adj[u]; e != nullptr; e = e->next) {
            if (!visited[e->to]) {
                visited[e->to] = true;
                q.enqueue(e->to);
            }
        }
    }

    delete[] visited;
    return reached;
}

int Graph::dfs(int start, int* order) const {
    if (start < 0 || start >= vertices || order == nullptr) {
        return 0;
    }
    bool* visited = new bool[vertices]();
    IntStack stack;
    stack.push(start);

    int reached = 0;
    while (!stack.empty()) {
        int u = stack.pop();
        if (visited[u]) {
            continue;
        }
        visited[u] = true;
        order[reached++] = u;
        for (Edge* e = adj[u]; e != nullptr; e = e->next) {
            if (!visited[e->to]) {
                stack.push(e->to);
            }
        }
    }

    delete[] visited;
    return reached;
}

int Graph::shortestChain(int from, int to, int* path) const {
    if (from < 0 || from >= vertices || to < 0 || to >= vertices || path == nullptr) {
        return -1;
    }
    if (from == to) {
        path[0] = from;
        return 1;
    }

    bool* visited = new bool[vertices]();
    int* parent = new int[vertices];
    for (int i = 0; i < vertices; ++i) {
        parent[i] = -1;
    }

    Queue q;
    visited[from] = true;
    q.enqueue(from);

    bool found = false;
    while (!q.empty() && !found) {
        int u = q.dequeue();
        for (Edge* e = adj[u]; e != nullptr; e = e->next) {
            if (!visited[e->to]) {
                visited[e->to] = true;
                parent[e->to] = u;
                q.enqueue(e->to);
                if (e->to == to) {
                    found = true;
                    break;
                }
            }
        }
    }

    if (!found) {
        delete[] visited;
        delete[] parent;
        return -1;
    }

    int* rev = new int[vertices];
    int len = 0;
    for (int cur = to; cur != -1; cur = parent[cur]) {
        rev[len++] = cur;
    }
    for (int i = 0; i < len; ++i) {
        path[i] = rev[len - 1 - i];
    }

    delete[] rev;
    delete[] parent;
    delete[] visited;
    return len;
}

int Graph::vertexCount() const {
    return vertices;
}
