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
// less, the same board gives no less than it did with 5.16.0, and there is
// always room below the place a game is stopped at. Run from the repository's
// root: how much less heap a board has now is read from README's RAM figure,
// which tools/check_docs.py holds to the build. That a game is stopped there is
// wasm/stuck/check.py's to show, and wasm/stuck/on_chip.py's on an ESP32's
// own code.
//
//   g++ -std=c++17 -Wall -Wextra -Isrc test/host/wasm_depth_test.cpp -o /tmp/wasm_depth && /tmp/wasm_depth

#include <cstdint>
#include <cstdio>
#include <fstream>
#include <string>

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

/* The static RAM of 5.16.0's 2.8-inch image, from its README. */
static constexpr uint32_t RAM_5_16_0 = 101628;

/* This version's, from the guide's "At a glance" table: "| RAM | 103,324 / ...". 0 when it
 * is not there. */
static uint32_t ramNow() {
    std::ifstream in("docs/guide/07-01-at-a-glance.md");
    for (std::string line; std::getline(in, line);) {
        if (line.rfind("| RAM | ", 0) != 0) continue;
        uint32_t n = 0;
        for (size_t i = 8; i < line.size() && line[i] != ' '; ++i) {
            if (line[i] >= '0' && line[i] <= '9') n = n * 10 + static_cast<uint32_t>(line[i] - '0');
        }
        return n;
    }
    return 0;
}

int main() {
    // What this version takes from every board's heap that 5.16.0 did not.
    const uint32_t now = ramNow();
    CHECK(now > 0);
    const uint32_t taken = now > RAM_5_16_0 ? now - RAM_5_16_0 : 0;
    std::printf("static RAM: %u now, %u in 5.16.0: %u less heap\n", static_cast<unsigned>(now),
                static_cast<unsigned>(RAM_5_16_0), static_cast<unsigned>(taken));

    // The plain boards have about 39 to 47 KB free with a game about to load: a
    // game may use all it was promised, and what is kept back is beside that,
    // not out of it.
    for (uint32_t kb = 39; kb <= 47; ++kb) {
        CHECK(stackFor(kb * 1024) - KEEP_BACK == GAME_DEPTH);
        // Loading takes about 24 KB besides, and the radio must be left some.
        CHECK(kb * 1024 - stackFor(kb * 1024) >= 27 * 1024);
    }

    uint32_t before = 0;
    for (uint32_t heap = 0; heap <= 300 * 1024; heap += 512) {
        const uint32_t stack = stackFor(heap);
        CHECK(stack >= before);           // more memory never means a shallower game
        CHECK(stack % 1024 == 0);         // it is stepped down by whole KB when it does not fit
        CHECK(stack >= STACK_MIN);
        before = stack;
    }

    // 5.16.0 gave a game 10 KB above 40 KB free and 8 KB otherwise, all of it
    // the game's. The board that had `heap` then has `taken` less now, and no
    // game that fitted there may be ended for its depth.
    for (uint32_t heap = 24 * 1024; heap <= 300 * 1024; heap += 16) {
        CHECK(stackFor(heap - taken) - KEEP_BACK >= (heap > 40 * 1024 ? 10u : 8u) * 1024);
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
