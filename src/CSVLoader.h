#ifndef CSVLOADER_H
#define CSVLOADER_H
#include <string>
#include "LinkedList.h"
#include "HashTable.h"
#include "Graph.h"
#include "MatchList.h"

// Loader + validation (Roles 1 and 2). Each problem is reported on stderr with
// a clear message AND counted here so tests and main can assert/print the counts.
struct LoadReport {
    int loaded;
    int rejectedDuplicateId;
    int rejectedUnknownId;
    int rejectedSelfLoop;
    int skippedRepeatedEdge;   // team convention: reported and skipped (see README)
    int rejectedMalformed;     // wrong column count, bad ID, bad number, unterminated quote
    LoadReport() : loaded(0), rejectedDuplicateId(0), rejectedUnknownId(0),
                   rejectedSelfLoop(0), skippedRepeatedEdge(0), rejectedMalformed(0) {}
    int totalRejected() const {
        return rejectedDuplicateId + rejectedUnknownId + rejectedSelfLoop +
               skippedRepeatedEdge + rejectedMalformed;
    }
};

// Return value: true if the file could be opened. Bad ROWS never make it return
// false; they are skipped, reported on stderr and counted in `rep`.
// Accepts an optional UTF-8 BOM, CRLF line endings and "quoted, fields".
// hash may be nullptr (duplicates are then found by list scan).
bool loadPlayers(const std::string& path, LinkedList& list, HashTable* hash, LoadReport& rep);

// Edge rows are "a,b" or "a,b,weight" (weight is accepted and ignored: unweighted graph).
// When hash != nullptr, endpoints are resolved through it (O(1) avg per edge);
// otherwise by list scan (O(n) per endpoint).
bool loadEdges(const std::string& path, const LinkedList& list, const HashTable* hash,
               Graph& g, LoadReport& rep);
bool loadEdges(const std::string& path, const LinkedList& list, Graph& g, LoadReport& rep);

// Match rows are "match_id,title,date,venue,player_ids" with player_ids separated
// by spaces. A row is rejected whole if it is malformed, repeats a match ID, or
// names a player who is not in the records.
bool loadMatches(const std::string& path, const HashTable& hash, MatchList& matches,
                 LoadReport& rep);

#endif
