// Role 2: writes N synthetic player records as CSV (same columns as data/players.csv).
// Usage: generate_data N > out.csv     (the benchmark uses N = 1000..16000)
#include <cstdlib>
#include <iostream>
#include "synthetic.h"

int main(int argc, char** argv) {
    if (argc < 2) {
        std::cout << "usage: generate_data N > out.csv\n";
        return 1;
    }
    int n = std::atoi(argv[1]);
    if (n <= 0) {
        std::cerr << "Error: N must be a positive integer\n";
        return 1;
    }

    std::cout << "id,name,country,role,odiMatches,odiRuns,battingAvg,odiWickets\n";
    for (int i = 1; i <= n; ++i) {
        Record r = syntheticRecord(i);
        std::cout << r.id << "," << r.name << "," << r.country << "," << r.role << ","
                  << r.odiMatches << "," << r.odiRuns << "," << r.battingAvg << ","
                  << r.odiWickets << "\n";
    }
    return 0;
}
