// Role 2: the ONE required timing comparison (handout section 8):
// hash-table lookup vs. linear scan of the linked list, at 5 sizes.
//
// Method (project plan section 7):
//   * N = 1000, 2000, 4000, 8000, 16000 synthetic records (tools/synthetic.h,
//     the same generator as tools/generate_data.cpp), inserted into the list and
//     indexed by a hash table whose size is a prime > 2N (load factor <= 0.5).
//   * A fixed batch of 10,000 lookups of IDs from the LAST 10% of the list, so
//     the list scan is close to its worst case.
//   * std::chrono::steady_clock, 7 runs per size, median reported in ms.
//   * Build WITHOUT sanitizers at -O2 (make bench / verify.ps1 -Bench).
#include <chrono>
#include <cstdint>
#include <iomanip>
#include <iostream>
#include <string>
#include "../src/LinkedList.h"
#include "../src/HashTable.h"
#include "synthetic.h"

namespace {

bool isPrime(int x) {
    if (x < 2) {
        return false;
    }
    for (int d = 2; d <= x / d; ++d) {
        if (x % d == 0) {
            return false;
        }
    }
    return true;
}

int primeAbove(int x) {
    int p = x + 1;
    while (!isPrime(p)) {
        ++p;
    }
    return p;
}

void sortDoubles(double* arr, int count) {   // insertion sort, for the median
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

double msSince(std::chrono::steady_clock::time_point t0) {
    return std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0)
        .count();
}

}  // namespace

int main() {
    const int sizes[5] = {1000, 2000, 4000, 8000, 16000};
    const int numQueries = 10000;
    const int runs = 7;
    volatile std::uintptr_t sink = 0;   // stops the compiler deleting the loops

    std::cout << "Hash lookup vs linked-list scan: " << numQueries
              << " lookups of IDs in the last 10% of the list, median of " << runs
              << " runs (-O2, no sanitizers)\n";
    std::cout << std::left << std::setw(8) << "N" << std::right << std::setw(11) << "TableSize"
              << std::setw(16) << "List scan (ms)" << std::setw(18) << "Hash lookup (ms)"
              << std::setw(12) << "Ratio" << "\n";
    std::cout << std::string(65, '-') << "\n";

    for (int s = 0; s < 5; ++s) {
        int n = sizes[s];
        int tableSize = primeAbove(2 * n);
        LinkedList list;
        HashTable hash(tableSize);
        for (int i = 1; i <= n; ++i) {
            hash.insert(list.insertTail(syntheticRecord(i)));
        }

        // Query IDs cycle through records (0.9N, N] in the list.
        int tailStart = n - n / 10 + 1;
        int tailLen = n - tailStart + 1;
        int* queries = new int[numQueries];
        for (int q = 0; q < numQueries; ++q) {
            queries[q] = syntheticId(tailStart + (q * 37) % tailLen);
        }

        double listMs[runs];
        double hashMs[runs];
        for (int r = 0; r < runs; ++r) {
            std::uintptr_t acc = 0;
            auto t0 = std::chrono::steady_clock::now();
            for (int q = 0; q < numQueries; ++q) {
                acc += reinterpret_cast<std::uintptr_t>(list.findById(queries[q]));
            }
            listMs[r] = msSince(t0);

            t0 = std::chrono::steady_clock::now();
            for (int q = 0; q < numQueries; ++q) {
                acc += reinterpret_cast<std::uintptr_t>(hash.find(queries[q]));
            }
            hashMs[r] = msSince(t0);
            sink = sink ^ acc;
        }
        sortDoubles(listMs, runs);
        sortDoubles(hashMs, runs);
        double listMed = listMs[runs / 2];
        double hashMed = hashMs[runs / 2];

        std::cout << std::left << std::setw(8) << n << std::right << std::setw(11) << tableSize
                  << std::fixed << std::setprecision(3) << std::setw(16) << listMed
                  << std::setw(18) << hashMed << std::setprecision(0) << std::setw(11)
                  << (hashMed > 0.0 ? listMed / hashMed : 0.0) << "x\n";
        delete[] queries;
    }
    (void)sink;
    return 0;
}
