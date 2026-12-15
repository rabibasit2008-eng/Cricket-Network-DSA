#ifndef CHECK_H
#define CHECK_H
#include <cstdlib>
#include <iostream>

// Test-only assertion. Unlike assert(), CHECK is never compiled out by -DNDEBUG,
// and on failure it prints the exact expression, file and line before exiting 1
// so a failing expected output is visible in the test log.
#define CHECK(expr)                                                              \
    do {                                                                         \
        if (!(expr)) {                                                           \
            std::cerr << "CHECK FAILED: " #expr " (" << __FILE__ << ":"         \
                      << __LINE__ << ")\n";                                      \
            std::exit(1);                                                        \
        }                                                                        \
    } while (0)

#endif
