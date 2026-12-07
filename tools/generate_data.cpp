// Role 2: generates N synthetic records (N = 1000, 2000, 4000, 8000, 16000)
// for the hash-vs-scan timing. Output: players CSV in the column order of record.h.
#include <cstdlib>
#include <iostream>
#include <string>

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

    const char* countries[6] = {"Pakistan", "India", "Australia", "England", "New Zealand", "Sri Lanka"};
    const char* roles[4] = {"Batter", "Bowler", "All-rounder", "Wicketkeeper"};

    std::cout << "id,name,country,role,odiMatches,odiRuns,battingAvg,odiWickets\n";
    for (int i = 1; i <= n; ++i) {
        int id = i * 7 + 3;
        int matches = 10 + (i * 37) % 450;
        int runs = (i * 193) % 15000;
        double avg = 12.0 + ((i * 53) % 480) / 10.0;
        int wickets = (i * 29) % 400;
        std::cout << id << ",Player_" << i << ","
                  << countries[i % 6] << ","
                  << roles[i % 4] << ","
                  << matches << ","
                  << runs << ","
                  << avg << ","
                  << wickets << "\n";
    }
    return 0;
}
