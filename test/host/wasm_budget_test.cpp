// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

// Host-side test of the memory a game from a card may take
// (src/wasm/WasmBudget.h): what is worked out for games that were measured is
// never less than they took and not much more, a game of a past release still
// starts on the smallest board, one that would leave the console too little
// does not, and a file that ends early or lies is never read past its end. Run
// from the repository's root: the games are the ones under wasm/. That the
// numbers hold on an ESP32's own code is wasm/stuck/on_chip.py's to show.
//
//   g++ -std=c++17 -Wall -Wextra -Isrc -fsanitize=address,undefined test/host/wasm_budget_test.cpp -o /tmp/wasm_budget && /tmp/wasm_budget

#include <cstdint>
#include <cstdio>
#include <fstream>
#include <iterator>
#include <memory>
#include <string>
#include <vector>

#include "wasm/WasmBudget.h"

static int checks = 0, failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        ++checks;                                                       \
        if (!(cond)) {                                                  \
            ++failures;                                                 \
            std::printf("FAIL line %d: %s\n", __LINE__, #cond);         \
        }                                                               \
    } while (0)

using namespace WasmBudget;
using Bytes = std::vector<uint8_t>;

static Bytes fileAt(const char* path) {
    std::ifstream in(path, std::ios::binary);
    return Bytes(std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>());
}

// On the heap at exactly its size, so a byte read past the end is caught.
static bool readExactly(const Bytes& b, size_t n, Parts& out) {
    std::unique_ptr<uint8_t[]> p(new uint8_t[n]);
    for (size_t i = 0; i < n; ++i) p[i] = b[i];
    return read(p.get(), static_cast<uint32_t>(n), out);
}

int main() {
    // What each took in QEMU (29 December 2026; Duel, built again since, on
    // 2 January 2027): the runtime, the module, its
    // memory and its code, from the console's own log. Of these files as they
    // are: one built again is measured again before it is here. Each is also
    // held to its budget as it plays on the chip's code (wasm/stuck/on_chip.py).
    struct Measured {
        const char* path;
        uint32_t memory, took;
    };
    static const Measured GAMES[] = {
        {"wasm/stuck/released/tapsquare-5.16.0.wasm", 2048, 14555},
        {"wasm/duel/duel.wasm", 2048, 23516},
        {"wasm/keeper/keeper.wasm", 2048, 7915},
        {"wasm/stress/stress.wasm", 8192, 25851},
    };
    for (const Measured& g : GAMES) {
        const Bytes b = fileAt(g.path);
        Parts p;
        CHECK(!b.empty());
        CHECK(readExactly(b, b.size(), p));
        const uint32_t needs = playing(p, g.memory);
        std::printf("%s: %u worked out, %u taken\n", g.path, static_cast<unsigned>(needs),
                    static_cast<unsigned>(g.took));
        CHECK(needs >= g.took);
        CHECK(needs <= g.took + g.took / 8);
        // The console refuses by the least it can take: never a game that
        // would fit, to the last byte.
        CHECK(!cannotFit(p, g.memory, g.took + p.file));
        CHECK(atLeast(p, g.memory) <= g.took + p.file);
        CHECK(cannotFit(p, g.memory, atLeast(p, g.memory) - 1));
        // And whoever makes a game is told no wherever the console says it.
        for (uint32_t free = 0; free < 64 * 1024; free += 16) CHECK(!(fits(p, g.memory, free) && cannotFit(p, g.memory, free)));

        // A card pulled out, a worn one: every shorter file, and every byte
        // of the first part of it wrong.
        for (size_t n = 0; n < b.size(); ++n) {
            Parts cut;
            readExactly(b, n, cut);
            CHECK(cut.file == n);
            CHECK(cut.functions <= n && cut.code <= n);
        }
        for (size_t at = 0; at < b.size() && at < 700; ++at) {
            Bytes wrong = b;
            wrong[at] = 0xFF;
            Parts w;
            readExactly(wrong, wrong.size(), w);
            CHECK(w.functions <= 2 * wrong.size() && w.code <= wrong.size());
        }
    }

    // The game of 5.16.0, on people's cards: it starts wherever a small board
    // was found, down to 39 KB, and has to spare. tools/game_maker/test_card.py
    // holds tools/wasm_budget.py to the same number.
    Parts tap;
    const Bytes released = fileAt(GAMES[0].path);
    CHECK(readExactly(released, released.size(), tap));
    CHECK(playing(tap, 2048) == 16096);
    CHECK(fits(tap, 2048, SMALLEST_FREE));
    CHECK(fits(tap, 2048, SMALLEST_FREE - 1024));
    // It must hold on the 4-inch board as 5.16.0 measured it, less this
    // version's 2 KB, in the memory that can be used: not in getFreeHeap()'s.
    CHECK(SMALLEST_FREE <= 39 * 1024 - 6788 - (WasmDepth::GAME_DEPTH + WasmDepth::KEEP_BACK));

    // What is refused: less than a console needs left while it is open, or
    // while it loads, whichever comes first.
    // A card is opened under a game only where the radio's memory is left.
    CHECK(cardFits(CARD + KEEP_FREE, CARD_BLOCK, KEEP_FREE));
    CHECK(!cardFits(CARD + KEEP_FREE - 1, CARD_BLOCK, KEEP_FREE));
    CHECK(!cardFits(CARD + KEEP_FREE, CARD_BLOCK - 1, KEEP_FREE));
    CHECK(!cardFits(64 * 1024, CARD_BLOCK - 1, KEEP_FREE));   // enough, in pieces
    CHECK(!cardFits(0, 0, KEEP_FREE));
    CHECK(CARD_BLOCK == 6248 + 2 * 4136);   // Board::sdHold() asks for two files
    // What wasm/braino.h tells whoever makes a game.
    CHECK(CARD + KEEP_FREE == 17 * 1024 && SMALLEST_FREE == 21 * 1024);
    // And it is asked before the card is touched, by all four that do: only a
    // board could show one that is not.
    {
        const Bytes b = fileAt("src/wasm/WasmFilesEsp32.cpp");
        const std::string source(b.begin(), b.end());
        for (const char* one : {"dataHash", "dataRead", "saveRead", "saveWrite"}) {
            const size_t at = source.find(std::string(" WasmFiles::") + one + "(");
            CHECK(at != std::string::npos);
            const size_t asks = source.find("roomToOpen(", at), holds = source.find("Hold hold;", at);
            CHECK(asks != std::string::npos && holds != std::string::npos && asks < holds);
        }
        // A File is 4 KB more, which cardFits() does not count.
        const size_t play = source.find("bool WasmFiles::dataHash("), end = source.find("lastReadFrom()", play);
        CHECK(source.substr(play, end - play).find("File f ") == std::string::npos);
        const Bytes a = fileAt("src/wasm/WasmApp.cpp");
        const std::string app(a.begin(), a.end());
        const size_t check = app.find("bool filesChecked("), hash = app.find("WasmFiles::dataHash(", check);
        CHECK(hash != std::string::npos && app.substr(check, hash - check).find("Watchdog::Pause") != std::string::npos);
    }

    // The file is read with the card open. Every game that is on people's cards
    // or in this repository can be, on the smallest board.
    CHECK(tap.file + CARD + KEEP_LOADING <= SMALLEST_FREE);
    Parts big;
    big.file = SMALLEST_FREE - CARD - KEEP_LOADING;
    CHECK(fits(big, 0, SMALLEST_FREE));
    ++big.file;
    CHECK(!fits(big, 0, SMALLEST_FREE));
    CHECK(!cannotFit(big, 0, SMALLEST_FREE));   // CARD is not measured: no refusal by it
    CHECK(fits(tap, 2048, 16096 + tap.file + KEEP_LOADING));
    Parts small = tap;   // hardly a file, so what must stay free decides
    small.file = 100;
    CHECK(fits(small, 2048, 16096 + KEEP_FREE));
    CHECK(!fits(small, 2048, 16096 + KEEP_FREE - 1));
    CHECK(!fits(tap, 2048, 16096 + tap.file + KEEP_LOADING - 1));
    Parts data = tap;   // the same code in a file with 20 KB of pictures
    data.file = 20 * 1024;
    CHECK(fits(data, 2048, 16096 + data.file + KEEP_LOADING));
    CHECK(!fits(data, 2048, 16096 + data.file + KEEP_LOADING - 1));
    // The largest a console takes at all does not fit a small board, and does
    // where there is room.
    Parts most;
    most.file = FILE_MAX;
    most.code = FILE_MAX;
    most.functions = 200;
    CHECK(!fits(most, MEMORY_MAX, SMALLEST_FREE));
    CHECK(!fits(most, 0, SMALLEST_FREE));
    CHECK(cannotFit(most, 0, SMALLEST_FREE));
    CHECK(!cannotFit(most, MEMORY_MAX, 4 * 1024 * 1024));
    CHECK(fits(most, MEMORY_MAX, 4 * 1024 * 1024));

    CHECK(memoryFor(0, MEMORY_MAX) == MEMORY_MAX);
    CHECK(memoryFor(1, MEMORY_MAX) == 1024);
    CHECK(memoryFor(1024, MEMORY_MAX) == 1024);
    CHECK(memoryFor(1025, MEMORY_MAX) == 2048);
    CHECK(memoryFor(5000, 4096) == 4096);
    CHECK(memoryFor(4000, 4000) == 4000);
    CHECK(memoryFor(0xFFFFFFFFu, MEMORY_MAX) == MEMORY_MAX);

    std::printf("wasm_budget_test: %d checks, %d failures\n", checks, failures);
    return failures ? 1 : 0;
}
