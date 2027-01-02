// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

// The consoles nearby as a card game is given them (src/wasm/CardSeats.h):
// seats, the head of a saved game, who gives way, and the number both work
// out alike. And how much a game may ask for (src/wasm/CardBudget.h).
//
//   g++ -std=c++17 -Wall -Wextra -Isrc test/host/card_seats_test.cpp -o /tmp/card_seats && /tmp/card_seats
#include <cstdio>
#include <cstring>
#include <set>
#include <string>

#include "wasm/CardBudget.h"
#include "wasm/CardSeats.h"

using namespace CardSeats;

static int checks = 0, failures = 0;
#define CHECK(c) do { ++checks; if (!(c)) { ++failures; std::printf("FAIL %d: %s\n", __LINE__, #c); } } while (0)

static std::string tag(int n) {
    char s[8];
    std::snprintf(s, sizeof(s), "%04X", n);
    return s;
}

static void seats() {
    Table t;
    CHECK(t.idOf(0) == nullptr && t.idOf(-1) == nullptr && t.idOf(8) == nullptr && t.idOf(1 << 30) == nullptr);
    CHECK(t.sit("") == NOBODY && t.sit(nullptr) == NOBODY && t.sit("12G4") == NOBODY && t.sit("12") == NOBODY);
    for (int i = 0; i < SEATS; ++i) CHECK(t.sit(tag(0x1000 + i).c_str()) == i);
    for (int i = 0; i < SEATS; ++i) CHECK(t.sit(tag(0x1000 + i).c_str()) == i && !std::strcmp(t.idOf(i), tag(0x1000 + i).c_str()));
    // All heard: a ninth has no seat, unless it must, and then not one in use.
    CHECK(t.sit("2000") == NOBODY);
    t.playing(0);
    t.asked(1);
    CHECK(t.sit("2000", true) == 2);
    // Not heard any more: its seat goes, but not that of the console it plays.
    t.look();
    for (int i = 2; i < SEATS; ++i) if (i != 5) t.hear(t.idOf(i));
    CHECK(!t.heard(0) && t.heard(2) && !t.heard(5));
    CHECK(t.sit("3000") == 5 && t.sit("3001") == NOBODY);
    CHECK(!std::strcmp(t.idOf(0), "1000") && !std::strcmp(t.idOf(1), "1001"));
    t.asked(NOBODY);
    CHECK(t.sit("3001") == 1 && t.sit("3002") == NOBODY);
}

static void savedGames() {
    Table a;
    uint8_t head[HEAD_MOST];
    a.sit("AAAA");
    CHECK(a.sit("BEEF") == 1);
    CHECK(a.head(1, head) == HEAD_MOST && a.partner() == 1 && a.headBytes() == HEAD_MOST);
    CHECK(head[0] == FORMAT && head[1] == 1 && !std::memcmp(head + 2, "BEEF", 4));

    // Opened again: it has a seat before it is heard, and keeps it after.
    Table b;
    b.readHead(head, sizeof(head));
    const int8_t seat = b.partner();
    CHECK(seat >= 0 && !std::strcmp(b.idOf(seat), "BEEF") && !b.heard(seat));
    for (int i = 0; i < 12; ++i) b.sit(tag(0x4000 + i).c_str(), true);
    CHECK(b.partner() == seat && !std::strcmp(b.idOf(seat), "BEEF"));
    CHECK(b.hear("BEEF") == seat && b.heard(seat));
    b.forget();
    CHECK(b.partner() == NOBODY && b.headBytes() == 0);

    // With nobody, and with a seat that is empty.
    CHECK(a.head(-1, head) == 2 && head[1] == 0 && a.partner() == NOBODY && a.head(7, head) == 2);
    b.readHead(head, 2);
    CHECK(b.partner() == NOBODY && b.headBytes() == 2);

    // What is no head of ours is not taken for one.
    const uint8_t cut[] = {FORMAT, 1, 'B', 'E'}, odd[] = {FORMAT, 1, 'B', 'E', 'X', 'F'}, old[] = {0xE1, 0xD7, 1, 2, 3, 4};
    b.readHead(cut, sizeof(cut));
    CHECK(b.partner() == NOBODY && b.headBytes() == 0);
    b.readHead(odd, sizeof(odd));
    CHECK(b.partner() == NOBODY && b.headBytes() == HEAD_MOST);
    b.readHead(old, sizeof(old));
    CHECK(b.partner() == NOBODY && b.headBytes() == 0);
    for (int got : {-2, -1, 0, 1}) { b.readHead(head, got); CHECK(b.headBytes() == 0); }
    const uint8_t many[] = {FORMAT, 255, 'B', 'E', 'E', 'F'};
    b.readHead(many, sizeof(many));
    CHECK(b.partner() == NOBODY && b.headBytes() == 0);
}

/* Two consoles that ask each other at once: one of them gives way, and only
 * while it is asking that one. */
static void crossed() {
    for (const auto& two : {std::pair<const char*, const char*>{"0A1B", "0A1C"}, {"FFFF", "0000"}, {"9000", "A000"}}) {
        Table x, y;
        const int8_t theirs = x.sit(two.second), ours = y.sit(two.first);
        CHECK(!x.giveWay(theirs, two.first) && !y.giveWay(ours, two.second));
        x.asked(theirs);
        y.asked(ours);
        CHECK(x.giveWay(theirs, two.first) != y.giveWay(ours, two.second));
        CHECK(!x.giveWay(theirs + 1, two.first) && !x.giveWay(NOBODY, two.first) && !x.giveWay(theirs, ""));
        x.asked(NOBODY);
        CHECK(!x.giveWay(theirs, two.first));
    }
}

static void seeds() {
    std::set<uint32_t> seen;
    for (int s = 0; s < 64; ++s) {
        const uint32_t v = seed(static_cast<uint8_t>(s), "0A1B", "7E09");
        CHECK(v == seed(static_cast<uint8_t>(s), "7E09", "0A1B"));
        seen.insert(v);
        seen.insert(seed(static_cast<uint8_t>(s), "0A1B", "7E0A"));
    }
    CHECK(seen.size() == 128);
    CHECK(seed(1, "", "7E09") == 0 && seed(1, "7E09", nullptr) == 0);
}

/* A game that asks for each thing in a loop for a minute. */
static void budgets() {
    using namespace CardBudget;
    for (uint32_t start : {0u, 1u, 0xFFFFF000u}) {
        Used u;
        int had[WHATS] = {};
        for (uint32_t ms = 0; ms < 60000; ++ms) {
            for (int w = 0; w < WHATS; ++w) had[w] += u.take(static_cast<What>(w), start + ms);
        }
        CHECK(had[Cue] >= 16 * 59 && had[Cue] <= 16 * 62);
        CHECK(had[Light] >= 3 * 59 && had[Light] <= 3 * 62);
        CHECK(had[Move] >= 120 && had[Move] <= 240);
    }
    Used u;      // one sort does not use up another
    for (int i = 0; i < 500; ++i) u.take(Cue, 5);
    CHECK(!u.take(Cue, 5) && u.take(Light, 5) && u.take(Move, 5));
    CHECK(u.take(Cue, 1100));
}

int main() {
    seats();
    savedGames();
    crossed();
    seeds();
    budgets();
    if (failures) { std::printf("card_seats: %d of %d FAILED\n", failures, checks); return 1; }
    std::printf("card_seats: all %d good\n", checks);
    return 0;
}
