// Role 2: times the same fixed batch of lookups on the hash table and on a
// linear list scan, for each N. Build WITHOUT sanitizers at -O2 (make bench),
// repeat each size and report the median. Uses std::chrono.
#include <chrono>
#include <cstdint>
#include <iomanip>
#include <iostream>
#include <string>
#include "../src/LinkedList.h"
#include "../src/HashTable.h"

namespace {

int pickTableSize(int n) {
    // Prime numbers > 2*N so load factor stays <= 0.5
    if (n <= 1000) return 2003;
    if (n <= 2000) return 4001;
    if (n <= 4000) return 8009;
    if (n <= 8000) return 16001;
    return 32003;
}

void sortDoubles(double* arr, int count) {
    for (int i = 1; i < count; ++i) {
        double key = arr[i];
        int j = i - 1;
        while (j >= 0 && arr[j] > key) {
            arr[j + 1] = arr[j];
            --j;
        }
        arr[j + 1] = key;
    }
}

}  // namespace

int main() {
    const int sizes[5] = {1000, 2000, 4000, 8000, 16000};
    const int numQueries = 2000;
    const int trials = 7;

    volatile std::uintptr_t sink = 0;

    std::cout << "Hash Table vs Linear List Scan Benchmark (" << numQueries
              << " lookups/trial, median of " << trials << " trials)\n";
    std::cout << std::left << std::setw(8) << "N"
              << std::right << std::setw(14) << "TableSize"
              << std::setw(16) << "Hash (us)"
              << std::setw(16) << "List (us)"
              << std::setw(14) << "Speedup\n";
    std::cout << std::string(68, '-') << "\n";

    for (int s = 0; s < 5; ++s) {
        int n = sizes[s];
        int tableSize = pickTableSize(n);

        LinkedList list;
        HashTable hash(tableSize);
        int* ids = new int[n];

        for (int i = 0; i < n; ++i) {
            int id = (i + 1) * 7 + 3;
            ids[i] = id;
            Record r{id, "Synthetic", "Testland", "Batter", 10 + (i % 300), 500, 30.0, 5};
            Node* node = list.insertTail(r);
            hash.insert(node);
        }

        // Fixed batch of 2000 queries: 80% hits spread evenly across list, 20% misses
        int* queries = new int[numQueries];
        for (int q = 0; q < numQueries; ++q) {
            if (q % 5 == 4) {
                queries[q] = 99999900 + q;  // missing ID
            } else {
                int idx = static_cast<int>((static_cast<long long>(q) * 7919) % n);
                queries[q] = ids[idx];
            }
        }

        double hashTimes[trials];
        double listTimes[trials];

        for (int t = 0; t < trials; ++t) {
            auto h0 = std::chrono::steady_clock::now();
            std::uintptr_t hAcc = 0;
            for (int q = 0; q < numQueries; ++q) {
                Node* res = hash.find(queries[q]);
                hAcc += reinterpret_cast<std::uintptr_t>(res);
            }
            auto h1 = std::chrono::steady_clock::now();
            sink = sink ^ hAcc;
            hashTimes[t] = std::chrono::duration<double, std::micro>(h1 - h0).count();

            auto l0 = std::chrono::steady_clock::now();
            std::uintptr_t lAcc = 0;
            for (int q = 0; q < numQueries; ++q) {
                Node* res = list.findById(queries[q]);
                lAcc += reinterpret_cast<std::uintptr_t>(res);
            }
            auto l1 = std::chrono::steady_clock::now();
            sink = sink ^ lAcc;
            listTimes[t] = std::chrono::duration<double, std::micro>(l1 - l0).count();
        }

        sortDoubles(hashTimes, trials);
        sortDoubles(listTimes, trials);

        double hashMed = hashTimes[trials / 2];
        double listMed = listTimes[trials / 2];
        double speedup = (hashMed > 0.0) ? (listMed / hashMed) : 0.0;

        std::cout << std::left << std::setw(8) << n
                  << std::right << std::setw(14) << tableSize
                  << std::fixed << std::setprecision(2)
                  << std::setw(16) << hashMed
                  << std::setw(16) << listMed
                  << std::setw(13) << speedup << "x\n";

        delete[] queries;
        delete[] ids;
    }

    (void)sink;
    return 0;
}
