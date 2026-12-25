// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

// How Braino's volume slider becomes a platform's own volume and back
// (host/src/SystemLevels.h; issue 155): the media stream index both ways,
// round trips that never drift, and the ends always the ends.
//
//   g++ -std=c++17 -O2 -Wall -Wextra -Ihost/src test/host/system_levels_test.cpp -o system_levels_test && ./system_levels_test

#include <cstdio>
#include <cstdlib>

#include "SystemLevels.h"

namespace {

int failures = 0;
int checks = 0;

#define CHECK(what)                                              \
    do {                                                         \
        ++checks;                                                \
        if (!(what)) {                                           \
            std::printf("FAIL line %d: %s\n", __LINE__, #what);  \
            ++failures;                                          \
        }                                                        \
    } while (0)

using namespace SystemLevels;

/* The Tab A's media stream: 15 steps; the boards' ceiling, 85. */
void tabA() {
    CHECK(volumeIndex(0, 85, 15) == 0);
    CHECK(volumeIndex(85, 85, 15) == 15);
    CHECK(volumeIndex(70, 85, 15) == 12);
    CHECK(volumePercent(0, 85, 15) == 0);
    CHECK(volumePercent(15, 85, 15) == 85);
    CHECK(volumePercent(12, 85, 15) == 68);
}

/* Every ceiling and range a device might give: the ends are the ends, both
 * ways move the same way as their input, and an index read back and set
 * again is the same index -- so the slider and Android's own never creep
 * apart however often the level goes round. */
void everyRange() {
    for (int top = 1; top <= 100; ++top) {
        for (int maxIndex = 1; maxIndex <= 160; ++maxIndex) {
            CHECK(volumeIndex(0, top, maxIndex) == 0);
            CHECK(volumeIndex(top, top, maxIndex) == maxIndex);
            CHECK(volumePercent(0, top, maxIndex) == 0);
            CHECK(volumePercent(maxIndex, top, maxIndex) == top);
            int lastIndex = 0;
            for (int p = 0; p <= top; ++p) {
                const int i = volumeIndex(p, top, maxIndex);
                CHECK(i >= lastIndex && i <= maxIndex);
                lastIndex = i;
                /* A percentage there and back lands within half a step of
                 * where it was, give or take the rounding of each way. */
                const int back = volumePercent(i, top, maxIndex);
                CHECK(2 * std::abs(back - p) * maxIndex <= top + 2 * maxIndex);
            }
            int lastPercent = 0;
            for (int i = 0; i <= maxIndex; ++i) {
                const int p = volumePercent(i, top, maxIndex);
                CHECK(p >= lastPercent && p <= top);
                lastPercent = p;
                /* Where the slider has a step for every index, an index there
                 * and back is itself. */
                if (top >= maxIndex) CHECK(volumeIndex(p, top, maxIndex) == i);
            }
        }
    }
}

/* What a device or a stale setting may hand over: nothing outside the
 * ranges comes back. */
void outOfRange() {
    CHECK(volumeIndex(-5, 85, 15) == 0);
    CHECK(volumeIndex(200, 85, 15) == 15);
    CHECK(volumePercent(-1, 85, 15) == 0);
    CHECK(volumePercent(99, 85, 15) == 85);
    CHECK(volumeIndex(50, 0, 15) == 0);
    CHECK(volumeIndex(50, 85, 0) == 0);
    CHECK(volumePercent(3, 85, 0) == 85);
}

}  // namespace

int main() {
    tabA();
    everyRange();
    outOfRange();
    std::printf("system_levels_test: %d checks, %d failed\n", checks, failures);
    return failures == 0 ? 0 : 1;
}
