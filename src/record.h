#ifndef RECORD_H
#define RECORD_H
#include <string>

// Shared Record. Column order of data/players.csv follows this struct exactly:
// id,name,country,role,odiMatches,odiRuns,battingAvg,odiWickets
struct Record {
    int id;            // unique, positive
    std::string name;
    std::string country;
    std::string role;
    int odiMatches;    // heap ranking key
    int odiRuns;
    double battingAvg;
    int odiWickets;
};

#endif
