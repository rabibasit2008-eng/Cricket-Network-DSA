#ifndef CSVLOADER_H
#define CSVLOADER_H
#include <string>
#include "LinkedList.h"
#include "HashTable.h"
#include "Graph.h"

// Loader + validation (Roles 1 and 2). Each problem is reported with a clear
// message AND counted here so tests can assert on the counts.
struct LoadReport {
    int loaded;
    int rejectedDuplicateId;
    int rejectedUnknownId;
    int rejectedSelfLoop;
    int skippedRepeatedEdge;   // team convention: reported and skipped (see README)
    LoadReport() : loaded(0), rejectedDuplicateId(0), rejectedUnknownId(0),
                   rejectedSelfLoop(0), skippedRepeatedEdge(0) {}
};

// hash may be nullptr before Checkpoint 3 (duplicates are then found by list scan).
bool loadPlayers(const std::string& path, LinkedList& list, HashTable* hash, LoadReport& rep);
bool loadEdges(const std::string& path, const LinkedList& list, Graph& g, LoadReport& rep);

#endif
