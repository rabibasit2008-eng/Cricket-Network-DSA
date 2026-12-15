#ifndef SYNTHETIC_H
#define SYNTHETIC_H
// Role 2: the ONE synthetic-record generator, shared by tools/generate_data.cpp
// (writes a CSV) and tools/benchmark.cpp (builds the list + hash in memory),
// so the timed data is exactly what generate_data produces.
#include <string>
#include "../src/record.h"

inline int syntheticId(int i) {          // i = 1..N; distinct, increasing ids
    return i * 7 + 3;
}

inline Record syntheticRecord(int i) {
    static const char* countries[6] = {"Pakistan", "India", "Australia",
                                       "England", "New Zealand", "Sri Lanka"};
    static const char* roles[4] = {"Batter", "Bowler", "All-rounder", "Wicketkeeper"};
    Record r;
    r.id = syntheticId(i);
    r.name = "Player_" + std::to_string(i);
    r.country = countries[i % 6];
    r.role = roles[i % 4];
    r.odiMatches = 10 + (i * 37) % 450;
    r.odiRuns = (i * 193) % 15000;
    r.battingAvg = 12.0 + ((i * 53) % 480) / 10.0;
    r.odiWickets = (i * 29) % 400;
    return r;
}

#endif
