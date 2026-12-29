// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

// Host-side test of how deep a game from a card may go
// (src/wasm/WasmDepth.h): what the smallest console gives is what
// tools/wasm_depth.py promises a game, a console with more memory never gives
// less, none gives less than 5.16.0 did, and there is always room below the
// place a game is stopped at. That a game is stopped there is
// wasm/stuck/check.py's to show, and wasm/stuck/on_chip.py's on an ESP32's
// own code.
//
//   g++ -std=c++17 -Wall -Wextra -Isrc test/host/wasm_depth_test.cpp -o /tmp/wasm_depth && /tmp/wasm_depth

#include <cstdint>
#include <cstdio>

#include "wasm/WasmDepth.h"

static int checks = 0, failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        ++checks;                                                       \
        if (!(cond)) {                                                  \
            ++failures;                                                 \
            std::printf("FAIL line %d: %s\n", __LINE__, #cond);         \
        }                                                               \
    } while (0)

using namespace WasmDepth;

int main() {
    // The plain boards have 41 to 49 KB free with a game about to load: a game
    // may use all it was promised, and what is kept back is beside that, not
    // out of it.
    for (uint32_t kb = 41; kb <= 49; ++kb) {
        CHECK(stackFor(kb * 1024) - KEEP_BACK == GAME_DEPTH);
        // Loading takes about 24 KB besides, and the radio must be left some.
        CHECK(kb * 1024 - stackFor(kb * 1024) >= 30 * 1024);
    }

    uint32_t before = 0;
    for (uint32_t heap = 0; heap <= 300 * 1024; heap += 512) {
        const uint32_t stack = stackFor(heap);
        CHECK(stack >= before);           // more memory never means a shallower game
        CHECK(stack % 1024 == 0);         // it is stepped down by whole KB when it does not fit
        CHECK(stack >= STACK_MIN);
        // 5.16.0 gave a game 10 KB above 40 KB free and 8 KB otherwise, all of
        // it the game's. No game that fitted may be ended for its depth now.
        CHECK(stack - KEEP_BACK >= (heap > 40 * 1024 ? 10u : 8u) * 1024);
        before = stack;
    }

    // Below the place a game is stopped at there is room for the instruction
    // being run and for the frame that hands a host function over, and even
    // the least stack leaves a game something.
    CHECK(KEEP_BACK >= 8 * FRAME + 512);
    CHECK(STACK_MIN > KEEP_BACK + HOST_ROOM);
    // A host function that is run where it is called has room above the floor.
    CHECK(HOST_ROOM > KEEP_BACK + 1024);
    // Where wasm3's calls are jumps, no honest game is anywhere near.
    CHECK(HOST_DEPTH >= 16 * GAME_DEPTH);

    std::printf("wasm_depth_test: %d checks, %d failures\n", checks, failures);
    return failures ? 1 : 0;
}
