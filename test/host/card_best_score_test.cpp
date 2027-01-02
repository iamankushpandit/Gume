// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

// What a card game has kept while it is open: a best score is held where
// there is no room to open the card, and nothing that could not be read is
// ever written over (src/wasm/CardSaves.h). Run from the repository's root:
//
//   g++ -std=c++17 -Wall -Wextra -Werror -Isrc test/host/card_best_score_test.cpp -o /tmp/card_best_score && /tmp/card_best_score

#include <cstdio>
#include <fstream>
#include <iterator>
#include <string>

#include "wasm/CardSaves.h"

using namespace CardSaves;

static int checks = 0, failures = 0;
#define CHECK(cond)                                             \
    do {                                                        \
        ++checks;                                               \
        if (!(cond)) {                                          \
            ++failures;                                         \
            std::printf("FAIL line %d: %s\n", __LINE__, #cond); \
        }                                                       \
    } while (0)

/* A card with one score's file on it, and a board that has room to open it or
 * has not. The calls are WasmPlay.cpp's, in its order. */
struct Card {
    bool room = true;
    int32_t size = NOT_THERE;
    uint8_t raw[SCORE_BYTES] = {0, 0, 0, 0};
    int writes = 0;

    void put(uint32_t v) {
        Best b;
        b.value = v;
        b.bytes(raw);
        size = SCORE_BYTES;
    }
    uint32_t has() const {
        Best b;
        b.read(size, raw);
        return b.value;
    }
    void open(Best& b) {
        b = Best();
        b.read(room ? size : NOT_READ, raw);
    }
    bool score(Best& b, uint32_t v, bool lower = false) {
        if (!b.known) b.read(room ? size : NOT_READ, raw);
        if (!b.offer(v, lower)) return false;
        if (room) write(b);
        return true;
    }
    void close(Best& b) {
        if (b.held && b.stillBest(room ? size : NOT_READ, raw)) write(b);
    }
    void write(Best& b) {
        put(b.value);
        ++writes;
        b.held = false;
    }
};

static std::string fileAt(const char* path) {
    std::ifstream in(path, std::ios::binary);
    return std::string(std::istreambuf_iterator<char>(in), {});
}

int main() {
    Best b;
    {   // a small board: no room while the game is open, and room as it closes
        Card card;
        card.put(20);
        card.open(b);
        card.room = false;
        CHECK(b.known && b.value == 20);
        CHECK(!card.score(b, 19) && !card.score(b, 20) && !b.held);
        CHECK(card.score(b, 25) && card.score(b, 70000) && !card.score(b, 30));
        CHECK(card.writes == 0 && card.has() == 20);
        card.room = true;
        card.close(b);
        CHECK(card.writes == 1 && card.has() == 70000 && !b.held);
        card.close(b);
        CHECK(card.writes == 1);
    }
    {   // the first score there ever was, 0 included
        Card card;
        card.open(b);
        card.room = false;
        CHECK(card.score(b, 0) && !card.score(b, 0));
        card.room = true;
        card.close(b);
        CHECK(card.size == SCORE_BYTES && card.has() == 0);
    }
    {   // room all along: written at once, and nothing at the end
        Card card;
        card.put(5);
        card.open(b);
        CHECK(card.score(b, 6) && card.writes == 1 && card.has() == 6 && !b.held);
        card.close(b);
        CHECK(card.writes == 1);
    }
    {   // could not be read, and a moment later could be written: the review's case
        Card card;
        card.put(90);
        card.room = false;
        card.open(b);
        CHECK(!b.known && !card.score(b, 10) && !b.held);
        card.room = true;
        CHECK(!card.score(b, 10) && card.has() == 90 && card.writes == 0);
        CHECK(card.score(b, 91) && card.has() == 91);
    }
    {   // the lower the better
        Card card;
        card.put(40);
        card.open(b);
        card.room = false;
        CHECK(!card.score(b, 41, true) && card.score(b, 39, true));
        card.room = true;
        card.close(b);
        CHECK(card.has() == 39);
    }
    {   // another card by the time it closes, or none: a better score stays
        Card card;
        card.open(b);
        card.room = false;
        CHECK(card.score(b, 10));
        card.close(b);
        CHECK(card.writes == 0 && b.held);
        card.room = true;
        card.put(50);
        card.close(b);
        CHECK(card.writes == 0 && card.has() == 50);
        card.put(3);
        card.close(b);
        CHECK(card.has() == 10);
    }
    {   // a file cut short is no score
        const uint8_t raw[SCORE_BYTES] = {9, 9, 0, 0};
        b = Best();
        b.read(2, raw);
        CHECK(b.known && !b.some && b.value == 0 && b.offer(1, false));
    }

    // A slot that could not be read is not written until it has been.
    Slots s;
    for (uint8_t i = 0; i < 5; ++i) CHECK(s.mayWrite(i));
    s.loaded(2, NOT_READ);
    s.loaded(4, NOT_READ);
    CHECK(s.mayWrite(0) && !s.mayWrite(2) && s.mayWrite(3) && !s.mayWrite(4));
    s.loaded(2, 12);
    s.loaded(4, NOT_THERE);
    CHECK(s.mayWrite(2) && s.mayWrite(4));

    // Where the console does it, which only a small board could show: read
    // before the game takes its memory, written once it has given it back and
    // before the Wi-Fi station takes some.
    const std::string app = fileAt("src/wasm/WasmApp.cpp");
    // One close for every way out, and for a game started over.
    const size_t start = app.find("void WasmApp::start("), end = app.find("void WasmApp::close("), load = app.find("void WasmApp::load(");
    CHECK(start != std::string::npos && end != std::string::npos && load != std::string::npos);
    const size_t reads = app.find("readBest();", start), stack = app.find("WasmStack::reserve(", start);
    CHECK(reads != std::string::npos && reads < stack);
    const size_t player = app.find("run.player = ", start);
    CHECK(player != std::string::npos && player < reads);
    const size_t frees = app.find("giveBack();", end), writes = app.find("writeBest();", end),
                 station = app.find("wakeWifi(WifiAway::CardGame);", end), leaves = app.find("WasmFiles::opening(nullptr)", end);
    CHECK(station != std::string::npos);
    CHECK(writes != std::string::npos && frees < writes && writes < station && writes < leaves && leaves < start);
    CHECK(app.find("{ close(host, true); }", app.find("void WasmApp::end(")) < app.find("\n", app.find("void WasmApp::end(")));
    // And a game started over writes before anything of it is asked again.
    const size_t again = app.find("close(host, false);", load);
    CHECK(again < app.find("start(host);", load) && app.find("writeBest();", start) == std::string::npos);
    // Every slot is asked before it is written.
    const std::string play = fileAt("src/wasm/WasmPlay.cpp");
    const size_t save = play.find("bool putOnCard("), asks = play.find("mayWrite(", save),
                 puts = play.find("saveWrite(", save);
    CHECK(save != std::string::npos && asks != std::string::npos && asks < puts);

    std::printf("card_best_score_test: %d checks, %d failures\n", checks, failures);
    return failures ? 1 : 0;
}
