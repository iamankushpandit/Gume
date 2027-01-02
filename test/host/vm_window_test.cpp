// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

// Host-side test of how large a card game's window is (src/vm/Window.h): the
// larger where there is room, the smaller where there is not, and no game at
// all rather than one that leaves the console nothing.
//
// Run by CI (tools/run_host_tests.py), not by pio test. From the repository root:
//   g++ -std=c++17 -Wall -Wextra -Isrc test/host/vm_window_test.cpp -o /tmp/vm_window && /tmp/vm_window

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <initializer_list>

#include "vm/Window.h"

#define CHECK(cond)                                                \
    do {                                                           \
        if (!(cond)) {                                             \
            std::printf("FAILED line %d: %s\n", __LINE__, #cond);  \
            std::exit(1);                                          \
        }                                                          \
    } while (0)

using namespace Vm;

int main() {
    constexpr uint32_t K = 1024;
    const Room likho{8 * K, 188 * K};
    CHECK(windowFor(200 * K, 100 * K, likho) == 32 * K);
    CHECK(windowFor(48 * K, 40 * K, likho) == 24 * K);
    CHECK(windowFor(40 * K, 40 * K, likho) == 0);
    CHECK(windowFor(200 * K, 8 * K - 1, likho) == 0);     // its memory is one block
    CHECK(windowAfter(32 * K) == 24 * K && windowAfter(24 * K) == 0);
    /* More free is never a smaller window, and what stays free stays free. */
    for (uint32_t program : {512u, 18u * K, 100u * K, 1024u * K})
        for (uint32_t memory : {1024u, 12u * K, 64u * K}) {
            const Room g{memory, program};
            uint32_t last = 0;
            for (uint32_t free = 0; free < 220 * K; free += 256) {
                const uint32_t w = windowFor(free, free, g);
                CHECK(w >= last && (w == 0 || w == 24 * K || w == 32 * K));
                CHECK(!w || free >= windowTakes(w, g) + STAYS_FREE);
                last = w;
            }
            CHECK(last == 32 * K);
        }
    /* A small program is in memory whole and needs no more. */
    CHECK(windowTakes(24 * K, {4 * K, 18 * K}) == 36 * PIECE_COST + 4 * K + 36 * 5 + 4 * PIECE + 16);
    /* A game that says it is larger than any may be. */
    CHECK(!windowFor(0xFFFFFFFF, 0xFFFFFFFF, {65 * K, 18 * K}) && !windowFor(0xFFFFFFFF, 0xFFFFFFFF, {4 * K, 1025 * K}));
    CHECK(!windowFor(0xFFFFFFFF, 0xFFFFFFFF, {0xFFFFFFFF, 0xFFFFFFFF}));
    CHECK(playsOnASmallBoard(likho) && playsOnASmallBoard({6 * K, 18 * K}) && !playsOnASmallBoard({33 * K, 18 * K}));
    CHECK(strstr(noRoom(), "memory"));
    std::printf("vm_window: all good\n");
    return 0;
}
