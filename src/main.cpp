#include <iostream>
#include <sstream>
#include <string>
#include "LinkedList.h"
#include "HashTable.h"
#include "Graph.h"
#include "MaxHeap.h"
#include "CSVLoader.h"

namespace {

enum ReadStatus { READ_OK, READ_INVALID, READ_EOF };

// Reads ONE line and parses exactly n integers from it. Reading whole lines
// means bad input can never leave std::cin in a failed state.
ReadStatus readInts(int* out, int n) {
    std::string line;
    if (!std::getline(std::cin, line)) {
        return READ_EOF;
    }
    std::istringstream ss(line);
    for (int i = 0; i < n; ++i) {
        if (!(ss >> out[i])) {
            return READ_INVALID;
        }
    }
    std::string extra;
    if (ss >> extra) {
        return READ_INVALID;
    }
    return READ_OK;
}

// Prints the prompt, reads n ints, and reports bad input. true only on success.
bool ask(const char* prompt, int* out, int n) {
    std::cout << prompt;
    ReadStatus st = readInts(out, n);
    if (st == READ_INVALID) {
        std::cout << "Invalid input: please enter " << n << " whole number"
                  << (n == 1 ? "" : "s (on one line)") << ".\n";
    }
    return st == READ_OK;
}

void printPlayer(const Record& r) {
    std::cout << "  [" << r.id << "] " << r.name << " (" << r.country << ", " << r.role << ")"
              << " | Matches: " << r.odiMatches
              << " | Runs: " << r.odiRuns
              << " | Avg: " << r.battingAvg
              << " | Wkts: " << r.odiWickets << "\n";
}

void printLoadSummary(const LoadReport& pRep, const LoadReport& eRep) {
    std::cout << "Loaded " << pRep.loaded << " players and " << eRep.loaded << " edges.\n";
    if (pRep.totalRejected() > 0 || eRep.totalRejected() > 0) {
        std::cout << "Rejected/skipped rows -> players: duplicateId=" << pRep.rejectedDuplicateId
                  << ", malformed=" << pRep.rejectedMalformed
                  << " | edges: unknownId=" << eRep.rejectedUnknownId
                  << ", selfLoop=" << eRep.rejectedSelfLoop
                  << ", repeated=" << eRep.skippedRepeatedEdge
                  << ", malformed=" << eRep.rejectedMalformed
                  << " (details on stderr)\n";
    }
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

// Plan demo step 2: traverse the primary store (Component 1) and show every record.
void runListAll(const LinkedList& list) {
    std::cout << "\n[LinkedList] " << list.size() << " players in the store (insertion order):\n";
    for (Node* cur = list.first(); cur != nullptr; cur = cur->next) {
        printPlayer(cur->rec);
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

// Picks real players from the loaded data whose IDs share a bucket in a table of
// size 3, so the demo works for any dataset (for IDs 1..39 it picks 1, 4, 7, 10).
void runForcedCollisionDemo(const LinkedList& list) {
    const int M = 3;
    std::cout << "\n[Forced Collision Demo] Creating HashTable(tableSize = " << M << ")\n";

    Node* picked[4] = {nullptr, nullptr, nullptr, nullptr};
    int found = 0;
    if (list.first() != nullptr) {
        int bucket = list.first()->rec.id % M;
        for (Node* c = list.first(); c != nullptr && found < 4; c = c->next) {
            if (c->rec.id % M == bucket) {
                picked[found++] = c;
            }
        }
    }
    if (found < 2) {
        std::cout << "  Need at least 2 players whose IDs share a bucket; dataset too small.\n";
        return;
    }

    HashTable smallHash(M);
    for (int i = 0; i < found; ++i) {
        bool ok = smallHash.insert(picked[i]);
        std::cout << "  Insert id=" << picked[i]->rec.id << " (" << picked[i]->rec.name
                  << "), bucket=" << (picked[i]->rec.id % M) << " -> "
                  << (ok ? "inserted" : "rejected") << "\n";
    }
    Node* dup = picked[found > 2 ? 2 : found - 1];
    std::cout << "  Re-insert duplicate id=" << dup->rec.id << " -> "
              << (smallHash.insert(dup) ? "inserted" : "rejected (duplicate)") << "\n";
    for (int i = 0; i < found; ++i) {
        Node* hit = smallHash.find(picked[i]->rec.id);
        std::cout << "  find(" << picked[i]->rec.id << ") -> "
                  << (hit != nullptr ? hit->rec.name : "nullptr") << "\n";
    }
}

// IDs are resolved through the hash index (Component 2), O(1) average.
void runReachability(const HashTable& hash, const Graph& g, Node** byIndex, int startId) {
    Node* start = hash.find(startId);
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
    std::cout << "[DFS Reachability] " << dfsCount << " players reached, visit order (IDs):\n ";
    for (int i = 0; i < dfsCount; ++i) {
        std::cout << " " << byIndex[order[i]]->rec.id;
    }
    std::cout << "\n  BFS and DFS reached the same number of players: "
              << (dfsCount == count ? "YES" : "NO") << "\n";
    delete[] order;
}

// Says which match links two neighbours on the chain (and how many others do too).
void printLink(const MatchList& matches, const Record& a, const Record& b) {
    std::cout << "    " << a.name << " + " << b.name << ": ";
    const Match* m = matches.findShared(a.id, b.id);
    if (m == nullptr) {
        std::cout << "(no match listed for this edge)\n";
        return;
    }
    std::cout << m->title << " (" << m->date << ", " << m->venue << ")";
    int more = 0;
    for (const Match* x = matches.findShared(a.id, b.id, m); x != nullptr;
         x = matches.findShared(a.id, b.id, x)) {
        ++more;
    }
    if (more > 0) {
        std::cout << " and " << more << " more";
    }
    std::cout << "\n";
}

void runShortestChain(const HashTable& hash, const Graph& g, const MatchList& matches,
                      Node** byIndex, int fromId, int toId) {
    Node* fromNode = hash.find(fromId);
    Node* toNode = hash.find(toId);
    if (fromNode == nullptr || toNode == nullptr) {
        std::cout << "\n[Shortest Chain] Unknown player ID "
                  << (fromNode == nullptr ? fromId : toId) << "\n";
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
        if (len > 1 && matches.size() > 0) {
            std::cout << "  Linked by:\n";
            for (int i = 0; i + 1 < len; ++i) {
                printLink(matches, byIndex[path[i]]->rec, byIndex[path[i + 1]]->rec);
            }
        }
    }
    delete[] path;
}

void runTopK(const LinkedList& list, int k) {
    int n = list.size();
    if (k <= 0) {
        std::cout << "\n[Leaderboard] K must be a positive number.\n";
        return;
    }
    if (n == 0) {
        std::cout << "\n[Leaderboard] No players loaded.\n";
        return;
    }
    if (k > n) {
        std::cout << "\n[Leaderboard] Only " << n << " players loaded; showing all of them.\n";
        k = n;  // also keeps the output buffer below bounded by the dataset size
    }
    MaxHeap heap(n);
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
    if (!loadPlayers("data/fixtures/bad_records/players.csv", badList, &badHash, pRep)) {
        std::cout << "  Could not open the fixtures. Run from the repository root.\n";
        return;
    }
    std::cout << "  bad_records summary -> loaded=" << pRep.loaded
              << ", rejectedDuplicateId=" << pRep.rejectedDuplicateId
              << ", rejectedMalformed=" << pRep.rejectedMalformed << "\n";

    LinkedList edgePlayers;
    HashTable edgeHash(11);
    LoadReport epRep;
    if (!loadPlayers("data/fixtures/bad_edges/players.csv", edgePlayers, &edgeHash, epRep)) {
        std::cout << "  Could not open the fixtures. Run from the repository root.\n";
        return;
    }
    Graph badGraph(edgePlayers.size());
    LoadReport eRep;
    if (!loadEdges("data/fixtures/bad_edges/edges.csv", edgePlayers, &edgeHash, badGraph, eRep)) {
        std::cout << "  Could not open the fixtures. Run from the repository root.\n";
        return;
    }
    std::cout << "  bad_edges summary   -> loaded=" << eRep.loaded
              << ", rejectedUnknownId=" << eRep.rejectedUnknownId
              << ", rejectedSelfLoop=" << eRep.rejectedSelfLoop
              << ", skippedRepeatedEdge=" << eRep.skippedRepeatedEdge
              << ", rejectedMalformed=" << eRep.rejectedMalformed << "\n";
}

void runFullDemo(const LinkedList& list, const HashTable& hash, const Graph& g,
                 const MatchList& matches, Node** byIndex) {
    std::cout << "=== Six Degrees of Cricket: 5-Minute Demo ===\n";
    runValidationDemo();
    runListAll(list);
    runLookup(list, hash, 7);
    runForcedCollisionDemo(list);
    runTopK(list, 5);
    runReachability(hash, g, byIndex, 7);
    runShortestChain(hash, g, matches, byIndex, 7, 35);
    runShortestChain(hash, g, matches, byIndex, 7, 54);
    runShortestChain(hash, g, matches, byIndex, 7, 37);
}

void printUsage(const char* prog) {
    std::cout << "Usage: " << prog << " [--demo] [--players FILE] [--edges FILE] [--matches FILE]\n"
              << "  Default files: data/players.csv, data/edges.csv and data/matches.csv\n"
              << "  (run from the repo root). With custom players/edges, matches are only\n"
              << "  loaded if you pass --matches.\n";
}

}  // namespace

int main(int argc, char** argv) {
    std::string playersPath = "data/players.csv";
    std::string edgesPath = "data/edges.csv";
    std::string matchesPath = "data/matches.csv";
    bool customData = false;
    bool customMatches = false;
    bool demoMode = false;

    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        if (arg == "--demo") {
            demoMode = true;
        } else if (arg == "--players" || arg == "--edges" || arg == "--matches") {
            if (i + 1 >= argc) {
                std::cerr << "Error: " << arg << " needs a file path.\n";
                printUsage(argv[0]);
                return 2;
            }
            if (arg == "--matches") {
                matchesPath = argv[++i];
                customMatches = true;
            } else {
                (arg == "--players" ? playersPath : edgesPath) = argv[++i];
                customData = true;
            }
        } else if (arg == "--help" || arg == "-h") {
            printUsage(argv[0]);
            return 0;
        } else {
            std::cerr << "Error: unknown argument '" << arg << "'.\n";
            printUsage(argv[0]);
            return 2;
        }
    }

    LinkedList list;
    HashTable hash(79, true);
    LoadReport pRep;
    if (!loadPlayers(playersPath, list, &hash, pRep)) {
        std::cerr << "Hint: run from the repository root or pass --players/--edges.\n";
        return 1;
    }

    Graph graph(list.size());
    LoadReport eRep;
    // Endpoints are resolved through the hash index (O(1) average per lookup).
    if (!loadEdges(edgesPath, list, &hash, graph, eRep)) {
        std::cerr << "Hint: run from the repository root or pass --players/--edges.\n";
        return 1;
    }

    // Matches only explain the chain, so a missing default file is not fatal.
    MatchList matches;
    LoadReport mRep;
    if (customMatches || !customData) {
        if (!loadMatches(matchesPath, hash, matches, mRep) && customMatches) {
            return 1;
        }
    }

    printLoadSummary(pRep, eRep);
    if (matches.size() > 0 || mRep.totalRejected() > 0) {
        std::cout << "Loaded " << mRep.loaded << " matches (" << mRep.totalRejected()
                  << " rejected).\n";
    }
    int n = list.size();
    Node** byIndex = (n > 0) ? new Node*[n] : nullptr;
    if (n > 0) {
        buildIndexMap(list, byIndex, n);
    }

    if (demoMode) {
        runFullDemo(list, hash, graph, matches, byIndex);
        delete[] byIndex;
        return 0;
    }

    while (true) {
        std::cout << "\n=== Six Degrees of Cricket ===\n"
                  << "1. List all players (LinkedList traversal)\n"
                  << "2. Look up player by ID (HashTable vs LinkedList)\n"
                  << "3. Forced hash collision demo\n"
                  << "4. Reachable players (BFS & DFS)\n"
                  << "5. Shortest chain between two players (with the matches that link them)\n"
                  << "6. Top-K most-capped ODI players (MaxHeap)\n"
                  << "7. Validation demo (bad_records & bad_edges)\n"
                  << "8. Run full 5-minute demo\n"
                  << "0. Exit\n";
        int choice = -1;
        if (!ask("Choice: ", &choice, 1)) {
            if (std::cin.eof()) {
                break;
            }
            continue;
        }
        if (choice == 0) {
            break;
        } else if (choice == 1) {
            runListAll(list);
        } else if (choice == 2) {
            int id = 0;
            if (ask("Enter player ID: ", &id, 1)) {
                runLookup(list, hash, id);
            }
        } else if (choice == 3) {
            runForcedCollisionDemo(list);
        } else if (choice == 4) {
            int id = 0;
            if (ask("Enter starting player ID: ", &id, 1)) {
                runReachability(hash, graph, byIndex, id);
            }
        } else if (choice == 5) {
            int ids[2] = {0, 0};
            if (ask("Enter source player ID and target player ID: ", ids, 2)) {
                runShortestChain(hash, graph, matches, byIndex, ids[0], ids[1]);
            }
        } else if (choice == 6) {
            int k = 5;
            if (ask("Enter K (e.g. 5): ", &k, 1)) {
                runTopK(list, k);
            }
        } else if (choice == 7) {
            runValidationDemo();
        } else if (choice == 8) {
            runFullDemo(list, hash, graph, matches, byIndex);
        } else {
            std::cout << "Unknown option.\n";
        }
    }

    delete[] byIndex;
    return 0;
}