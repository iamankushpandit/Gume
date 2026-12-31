// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

/* How large the window of a game from a card is (src/vm/Window.h): from what is
 * free and in what pieces, never from which board it is.
 *
 *   g++ -std=c++17 -Wall -Wextra -Isrc test/host/window_test.cpp -o window_test && ./window_test
 */

#include <cstdio>
#include <cstdlib>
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
    const GameRoom likho{6300, 170 * K}, small{2 * K, 20 * K}, greedy{20 * K, 170 * K};

    // What the 4-inch board counted for Likho: 41,464 and 32,760 bytes.
    CHECK(windowTakes(32 * K, likho) >= 41464 - 200 && windowTakes(32 * K, likho) < 41464 + 700);
    CHECK(windowTakes(24 * K, likho) >= 32760 - 200 && windowTakes(24 * K, likho) < 32760 + 700);

    // Room, tight, none.
    CHECK(windowFor(63 * K, 30 * K, 8 * K, likho) == 32 * K);
    CHECK(windowFor(45 * K, 30 * K, 8 * K, likho) == 24 * K);
    CHECK(windowFor(32 * K, 30 * K, 8 * K, likho) == 0);
    CHECK(windowFor(0, 0, 0, likho) == 0);
    // A small game may have the best window where Likho may not.
    CHECK(windowFor(47 * K, 30 * K, 8 * K, small) == 32 * K);

    // In pieces: pages do not mind, the game's own memory does.
    CHECK(windowFor(63 * K, 7 * K, 8 * K, likho) == 32 * K);
    CHECK(windowFor(200 * K, 19 * K, 8 * K, greedy) == 0);
    CHECK(windowFor(200 * K, 21 * K, 8 * K, greedy) == 32 * K);

    // To the byte: what is left is never under the reserve, a window is never
    // refused that would have fitted, and more memory never gives less.
    for (const GameRoom& g : {likho, small, greedy})
        for (uint32_t reserve : {0u, 8 * K, 23 * K}) {
            uint32_t was = 0;
            for (uint32_t free = 0; free < 120 * K; free += 7) {
                const uint32_t w = windowFor(free, free, reserve, g);
                CHECK(w == 0 || w == WINDOW_LEAST || w == WINDOW_BEST);
                CHECK(w >= was);
                if (w) CHECK(free - windowTakes(w, g) >= reserve);
                else CHECK(free < windowTakes(WINDOW_LEAST, g) + reserve || free < windowPiece(WINDOW_LEAST, g) + BLOCK_OVER);
                was = w;
            }
            CHECK(was == WINDOW_BEST);
            const uint32_t edge = windowTakes(WINDOW_BEST, g) + reserve;
            CHECK(windowFor(edge, edge, reserve, g) == WINDOW_BEST && windowFor(edge - 1, edge, reserve, g) == WINDOW_LEAST);
        }
    // Eight megabytes free is a number like any other: nothing overflows.
    CHECK(windowFor(8 * K * K, 8 * K * K, 0xFFFFFFFF, likho) == 0);
    CHECK(windowAfter(32 * K) == 24 * K && windowAfter(24 * K) == 0);
    std::puts("window_test: ok");
}
