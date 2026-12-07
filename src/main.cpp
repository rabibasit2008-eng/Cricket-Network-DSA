#include <iostream>
#include <string>
#include "LinkedList.h"
#include "HashTable.h"
#include "Graph.h"
#include "MaxHeap.h"
#include "CSVLoader.h"

namespace {

void printPlayer(const Record& r) {
    std::cout << "  [" << r.id << "] " << r.name << " (" << r.country << ", " << r.role << ")"
              << " | Matches: " << r.odiMatches
              << " | Runs: " << r.odiRuns
              << " | Avg: " << r.battingAvg
              << " | Wkts: " << r.odiWickets << "\n";
}

void buildIndexMap(const LinkedList& list, Node** byIndex, int n) {
    for (int i = 0; i < n; ++i) {
        byIndex[i] = nullptr;
    }
    for (Node* cur = list.first(); cur != nullptr; cur = cur->next) {
        if (cur->index >= 0 && cur->index < n) {
            byIndex[cur->index] = cur;
        }
    }
}

void runLookup(const LinkedList& list, const HashTable& hash, int id) {
    Node* h = hash.find(id);
    Node* l = list.findById(id);
    std::cout << "\n[Lookup] Player ID " << id << ":\n";
    if (h == nullptr && l == nullptr) {
        std::cout << "  Not found in HashTable or LinkedList.\n";
        return;
    }
    std::cout << "  HashTable == LinkedList pointer match: " << ((h == l) ? "YES" : "NO")
              << " (addr=" << static_cast<const void*>(h) << ")\n";
    if (h != nullptr) {
        printPlayer(h->rec);
    }
}

void runForcedCollisionDemo(const LinkedList& list) {
    std::cout << "\n[Forced Collision Demo] Creating HashTable(tableSize = 3)\n";
    HashTable smallHash(3);
    int sampleIds[4] = {1, 4, 7, 10};  // 1 % 3 == 4 % 3 == 7 % 3 == 10 % 3 == 1
    for (int i = 0; i < 4; ++i) {
        Node* n = list.findById(sampleIds[i]);
        if (n != nullptr) {
            bool ok = smallHash.insert(n);
            std::cout << "  Insert id=" << n->rec.id << " (" << n->rec.name
                      << "), bucket=" << (n->rec.id % 3) << " -> " << (ok ? "inserted" : "rejected") << "\n";
        }
    }
    Node* dupCheck = list.findById(7);
    if (dupCheck != nullptr) {
        std::cout << "  Re-insert duplicate id=7 -> "
                  << (smallHash.insert(dupCheck) ? "inserted" : "rejected (duplicate)") << "\n";
    }
    for (int i = 0; i < 4; ++i) {
        Node* found = smallHash.find(sampleIds[i]);
        std::cout << "  find(" << sampleIds[i] << ") -> "
                  << (found != nullptr ? found->rec.name : "nullptr") << "\n";
    }
}

void runReachability(const LinkedList& list, const Graph& g, Node** byIndex, int startId) {
    Node* start = list.findById(startId);
    if (start == nullptr) {
        std::cout << "\n[Reachability] Unknown player ID " << startId << "\n";
        return;
    }
    int n = g.vertexCount();
    int* order = new int[n];
    int count = g.bfs(start->index, order);
    std::cout << "\n[BFS Reachability] From [" << start->rec.id << "] " << start->rec.name
              << " -> " << count << " of " << n << " players reachable:\n ";
    for (int i = 0; i < count; ++i) {
        Node* p = byIndex[order[i]];
        std::cout << " " << p->rec.id << "(" << p->rec.name << ")";
        if (i + 1 < count) {
            std::cout << ",";
        }
        if ((i + 1) % 4 == 0 && i + 1 < count) {
            std::cout << "\n ";
        }
    }
    std::cout << "\n";

    int dfsCount = g.dfs(start->index, order);
    std::cout << "[DFS Reachability] Visited count: " << dfsCount << "\n";
    delete[] order;
}

void runShortestChain(const LinkedList& list, const Graph& g, Node** byIndex, int fromId, int toId) {
    Node* fromNode = list.findById(fromId);
    Node* toNode = list.findById(toId);
    if (fromNode == nullptr || toNode == nullptr) {
        std::cout << "\n[Shortest Chain] Unknown player ID.\n";
        return;
    }
    int n = g.vertexCount();
    int* path = new int[n];
    int len = g.shortestChain(fromNode->index, toNode->index, path);
    std::cout << "\n[Shortest Chain] " << fromNode->rec.name << " (" << fromId << ") -> "
              << toNode->rec.name << " (" << toId << "):\n";
    if (len < 0) {
        std::cout << "  Unreachable (no chain of shared matches).\n";
    } else {
        std::cout << "  Links: " << (len - 1) << " (" << len << " players on path)\n  ";
        for (int i = 0; i < len; ++i) {
            Node* p = byIndex[path[i]];
            std::cout << p->rec.name << " [" << p->rec.id << "]";
            if (i + 1 < len) {
                std::cout << " -> ";
            }
        }
        std::cout << "\n";
    }
    delete[] path;
}

void runTopK(const LinkedList& list, int k) {
    if (k <= 0) {
        return;
    }
    int cap = list.size();
    MaxHeap heap(cap);
    heap.buildFrom(list);
    Node** out = new Node*[k];
    int got = heap.topK(k, out);
    std::cout << "\n[Leaderboard] Top " << got << " most-capped ODI players (ties: lower ID first):\n";
    for (int i = 0; i < got; ++i) {
        std::cout << "  " << (i + 1) << ".";
        printPlayer(out[i]->rec);
    }
    delete[] out;
}

void runValidationDemo() {
    std::cout << "\n[Validation Demo] Loading data/fixtures/bad_records and data/fixtures/bad_edges:\n";
    LinkedList badList;
    HashTable badHash(11);
    LoadReport pRep;
    loadPlayers("data/fixtures/bad_records/players.csv", badList, &badHash, pRep);
    std::cout << "  bad_records summary -> loaded=" << pRep.loaded
              << ", rejectedDuplicateId=" << pRep.rejectedDuplicateId << "\n";

    LinkedList edgePlayers;
    HashTable edgeHash(11);
    LoadReport epRep;
    loadPlayers("data/fixtures/bad_edges/players.csv", edgePlayers, &edgeHash, epRep);
    Graph badGraph(edgePlayers.size());
    LoadReport eRep;
    loadEdges("data/fixtures/bad_edges/edges.csv", edgePlayers, badGraph, eRep);
    std::cout << "  bad_edges summary   -> loaded=" << eRep.loaded
              << ", rejectedUnknownId=" << eRep.rejectedUnknownId
              << ", rejectedSelfLoop=" << eRep.rejectedSelfLoop
              << ", skippedRepeatedEdge=" << eRep.skippedRepeatedEdge << "\n";
}

void runFullDemo(const LinkedList& list, const HashTable& hash, const Graph& g, Node** byIndex) {
    std::cout << "=== Six Degrees of Cricket: 5-Minute Demo ===\n";
    runValidationDemo();
    runLookup(list, hash, 7);
    runForcedCollisionDemo(list);
    runTopK(list, 5);
    runReachability(list, g, byIndex, 7);
    runShortestChain(list, g, byIndex, 7, 35);
    runShortestChain(list, g, byIndex, 7, 37);
}

}  // namespace

int main(int argc, char** argv) {
    std::string playersPath = "data/players.csv";
    std::string edgesPath = "data/edges.csv";
    bool demoMode = false;

    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        if (arg == "--demo") {
            demoMode = true;
        } else if (arg == "--players" && i + 1 < argc) {
            playersPath = argv[++i];
        } else if (arg == "--edges" && i + 1 < argc) {
            edgesPath = argv[++i];
        }
    }

    LinkedList list;
    HashTable hash(79);
    LoadReport pRep;
    if (!loadPlayers(playersPath, list, &hash, pRep)) {
        return 1;
    }

    Graph graph(list.size());
    LoadReport eRep;
    if (!loadEdges(edgesPath, list, graph, eRep)) {
        return 1;
    }

    std::cout << "Loaded " << pRep.loaded << " players and " << eRep.loaded << " edges.\n";
    int n = list.size();
    Node** byIndex = (n > 0) ? new Node*[n] : nullptr;
    if (n > 0) {
        buildIndexMap(list, byIndex, n);
    }

    if (demoMode) {
        runFullDemo(list, hash, graph, byIndex);
        delete[] byIndex;
        return 0;
    }

    while (true) {
        std::cout << "\n=== Six Degrees of Cricket ===\n"
                  << "1. Look up player by ID (HashTable vs LinkedList)\n"
                  << "2. Forced hash collision demo\n"
                  << "3. Reachable players (BFS & DFS)\n"
                  << "4. Shortest chain between two players\n"
                  << "5. Top-K most-capped ODI players (MaxHeap)\n"
                  << "6. Validation demo (bad_records & bad_edges)\n"
                  << "7. Run full 5-minute demo\n"
                  << "0. Exit\n"
                  << "Choice: ";
        int choice = -1;
        if (!(std::cin >> choice)) {
            break;
        }
        if (choice == 0) {
            break;
        } else if (choice == 1) {
            int id = 0;
            std::cout << "Enter player ID: ";
            if (std::cin >> id) {
                runLookup(list, hash, id);
            }
        } else if (choice == 2) {
            runForcedCollisionDemo(list);
        } else if (choice == 3) {
            int id = 0;
            std::cout << "Enter starting player ID: ";
            if (std::cin >> id) {
                runReachability(list, graph, byIndex, id);
            }
        } else if (choice == 4) {
            int a = 0;
            int b = 0;
            std::cout << "Enter source player ID and target player ID: ";
            if (std::cin >> a >> b) {
                runShortestChain(list, graph, byIndex, a, b);
            }
        } else if (choice == 5) {
            int k = 5;
            std::cout << "Enter K (e.g. 5): ";
            if (std::cin >> k) {
                runTopK(list, k);
            }
        } else if (choice == 6) {
            runValidationDemo();
        } else if (choice == 7) {
            runFullDemo(list, hash, graph, byIndex);
        } else {
            std::cout << "Unknown option.\n";
        }
    }

    delete[] byIndex;
    return 0;
}
