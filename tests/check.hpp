#pragma once
// tiny test helper, no framework needed
#include <cmath>
#include <iostream>

inline int& failures() {
    static int n = 0;
    return n;
}

#define CHECK(cond)                                                        \
    do {                                                                   \
        if (!(cond)) {                                                     \
            std::cerr << __FILE__ << ":" << __LINE__ << " CHECK failed: "  \
                      << #cond << "\n";                                    \
            failures()++;                                                  \
        }                                                                  \
    } while (0)

#define CHECK_NEAR(a, b)  CHECK(std::fabs((a) - (b)) < 1e-6)

#define TEST_MAIN_END() return failures() == 0 ? 0 : 1
