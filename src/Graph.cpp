#include "Graph.h"

namespace {

void dfsVisit(int u, Edge* const* adj, bool* visited, int* order, int& reached) {
    visited[u] = true;
    order[reached++] = u;
    for (Edge* e = adj[u]; e != nullptr; e = e->next) {
        if (!visited[e->to]) {
            dfsVisit(e->to, adj, visited, order, reached);
        }
    }
}

}  // namespace

Graph::Graph(int vertices)
    : adj(nullptr), vertices(vertices > 0 ? vertices : 0) {
    if (this->vertices > 0) {
        adj = new Edge*[this->vertices];
        for (int i = 0; i < this->vertices; ++i) {
            adj[i] = nullptr;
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
}

bool Graph::hasEdge(int a, int b) const {
    if (a < 0 || a >= vertices || b < 0 || b >= vertices) {
        return false;
    }
    for (Edge* e = adj[a]; e != nullptr; e = e->next) {
        if (e->to == b) {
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
    int reached = 0;
    dfsVisit(start, adj, visited, order, reached);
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
