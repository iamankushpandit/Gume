// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

// The one place where a card game's calls are made (src/wasm/CardCalls.cpp).
//
// For every call in the table, worked out from the table itself: it is made
// when each place it is handed is the game's own, to the last byte, and not
// made at all, with the game ended, when a place is outside, runs past the
// end, or is to be written and lies among the game's fixed data. What is only
// read may lie among the fixed data, over two pieces of the file, and is not
// fetched for the asking. A call that is to look at nothing is made wherever
// the place is. The numbers a call gets are the numbers the game gave.
//
//   g++ -std=c++17 -O2 -Wall -Wextra -fsanitize=address,undefined -Isrc -DGUME_CARD_GAMES=1 test/host/card_door_test.cpp src/wasm/CardCalls.cpp -o /tmp/card_door && /tmp/card_door

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

#include "wasm/CardCalls.h"
#include "wasm/CardFiles.h"

using namespace CardCalls;

static int checks = 0, failures = 0;
#define CHECK(cond) do { ++checks; if (!(cond)) { if (++failures < 30) std::printf("FAILED line %d: %s (%s)\n", __LINE__, #cond, now); } } while (0)
static const char* now = "";

/* Every call, doing nothing but saying it was made and with what. */
static int made = 0;
static const char* which = "";
static int32_t got[MOST_NUMBERS];
#define STAND_IN(name) int32_t WasmRun::call_##name(Guest&, const int32_t* a) { ++made; which = #name; memcpy(got, a, sizeof(got)); return 7; }
STAND_IN(screen_w) STAND_IN(screen_h) STAND_IN(millis) STAND_IN(fill_rect) STAND_IN(fill_rects) STAND_IN(button)
STAND_IN(line) STAND_IN(fill_circle) STAND_IN(blit) STAND_IN(sprite) STAND_IN(text) STAND_IN(touch) STAND_IN(keys)
STAND_IN(log) STAND_IN(mark) STAND_IN(file_read) STAND_IN(store_load) STAND_IN(store_save) STAND_IN(table_load)
STAND_IN(table_save) STAND_IN(table_clear) STAND_IN(score_get) STAND_IN(score_best) STAND_IN(sound) STAND_IN(light)
STAND_IN(random) STAND_IN(go_home) STAND_IN(near_count) STAND_IN(near_seat) STAND_IN(near_invite)
STAND_IN(near_invite_for_us) STAND_IN(near_take_join) STAND_IN(near_publish) STAND_IN(near_end) STAND_IN(near_stop)
STAND_IN(near_stop_later) STAND_IN(near_turn_from) STAND_IN(near_silent_ms) STAND_IN(near_away_ms) STAND_IN(near_label) STAND_IN(near_seed) STAND_IN(near_table)
STAND_IN(near_fresh_session) STAND_IN(picture) STAND_IN(fill_shapes)

/* A game with the two memories of one on a card: fixed data in the file, of
 * which pieces come and go, and a block of its own. */
constexpr uint32_t PROGRAM = 0x10000000, PROGRAM_BYTES = 200 * 512, OWN = 0x20000000, OWN_BYTES = 100 * 1024;
struct TwoMemories : Guest {
    std::vector<uint8_t> own = std::vector<uint8_t>(OWN_BYTES);
    int fetched = 0;
    static bool in(uint32_t at, uint32_t n, uint32_t from, uint32_t bytes) { return at - from <= bytes && n <= bytes - (at - from); }
    bool holds(uint32_t at, uint32_t n) const override { return in(at, n, OWN, OWN_BYTES) || in(at, n, PROGRAM, PROGRAM_BYTES); }
    bool read(uint32_t, void*, uint32_t) override { ++fetched; return true; }
    uint8_t* memory(uint32_t at, uint32_t n) override { return in(at, n, OWN, OWN_BYTES) ? &own[at - OWN] : nullptr; }
};

/* One place a call takes, read from its shape by this test's own rules. */
struct Place { char way; int at; uint32_t each, most; int count, w, h; };
static std::vector<Place> placesOf(const std::string& sig, int& numbers) {
    std::vector<Place> out;
    numbers = 0;
    for (size_t k = 2; sig[k] != ')'; ++numbers) {
        if (sig[k] == 'i') { ++k; continue; }
        Place p{sig[k++], numbers, 0, 0, -1, -1, -1};
        p.each = static_cast<uint32_t>(strtoul(&sig[k], nullptr, 10));
        while (isdigit(sig[k])) ++k;
        if (sig[k] == '#') {
            p.count = ++numbers;
            p.most = static_cast<uint32_t>(strtoul(&sig[k += 2], nullptr, 10));
            while (isdigit(sig[k])) ++k;
        } else if (sig[k] == '@') {
            ++k;
            p.w = numbers - 2;
            p.h = numbers - 1;
        }
        out.push_back(p);
    }
    return out;
}

/* Whether the call is made. Made, it was given just these numbers and its
 * answer came back; not made, the game is ended. */
static bool goes(const Link& l, const int32_t* a) {
    TwoMemories g;
    made = 0;
    const int32_t said = make(l, g, a, true);
    CHECK(made == (g.stopped() ? 0 : 1) && !g.fetched);
    if (made) CHECK(said == 7 && !strcmp(which, l.name) && !memcmp(got, a, sizeof(got)));
    return made == 1;
}

static void everyPlaceOfEveryCall() {
    int places = 0;
    for (size_t k = 0; k < COUNT; ++k) {
        const Link& l = CALLS[k];
        now = l.name;
        int numbers = 0;
        const std::vector<Place> all = placesOf(l.sig, numbers);
        char shape[PLAIN];
        CHECK(numbers <= MOST_NUMBERS && plain(l, shape) == numbers);
        CHECK(std::string(shape) == std::string(1, l.sig[0]) + "(" + std::string(static_cast<size_t>(numbers), 'i') + ")");

        int32_t good[MOST_NUMBERS] = {3, 5, 9, 11, 13, 17, 19};
        for (const Place& p : all) good[p.at] = static_cast<int32_t>(OWN + 512 * static_cast<uint32_t>(p.at));
        CHECK(goes(l, good));
        for (const Place& p : all) {
            ++places;
            int32_t a[MOST_NUMBERS];
            memcpy(a, good, sizeof(a));
            const auto at = [&](uint32_t where) { a[p.at] = static_cast<int32_t>(where); return goes(l, a); };
            uint32_t n = p.each;
            if (p.count >= 0) { a[p.count] = 20 < p.most ? 20 : static_cast<int32_t>(p.most); n *= static_cast<uint32_t>(a[p.count]); }
            if (p.w >= 0) { a[p.w] = 31; a[p.h] = 9; n *= 31 * 9; }
            const bool read = p.way == 'r';
            CHECK(at(OWN) && at(OWN + OWN_BYTES - n));
            CHECK(!at(OWN + OWN_BYTES - n + 1) && !at(OWN + OWN_BYTES) && !at(OWN - 1));
            CHECK(!at(0) && !at(0xFFFFFFFFu) && !at(0u - n) && !at(0x30000000));
            CHECK(at(PROGRAM) == read && at(PROGRAM + PROGRAM_BYTES - n) == read);
            CHECK(at(PROGRAM + 512 - n / 2 - 1) == read);          // over two pieces
            CHECK(!at(PROGRAM + PROGRAM_BYTES - n + 1) && !at(PROGRAM - 1));
            /* As much as it will look at, and no more. */
            if (p.count >= 0) {
                for (int32_t none : {0, -1, INT32_MIN}) { a[p.count] = none; CHECK(at(1)); }
                const uint32_t whole = p.most * p.each;
                for (int32_t past : {static_cast<int32_t>(p.most), static_cast<int32_t>(p.most) + 1, INT32_MAX}) {
                    a[p.count] = past;
                    CHECK(at(OWN + OWN_BYTES - whole) && !at(OWN + OWN_BYTES - whole + 1));
                }
            }
            if (p.w >= 0) {
                /* Past 16 bits such a call draws nothing, and looks at nothing. */
                const int32_t none[][2] = {{0, 9}, {9, 0}, {-4, 9}, {-4, -4}, {32768, 2}, {2, INT32_MAX}, {65536, 65536}};
                for (const auto& s : none) { a[p.w] = s[0]; a[p.h] = s[1]; CHECK(at(1)); }
                a[p.w] = a[p.h] = 32767;
                CHECK(!at(OWN));
                a[p.w] = 320; a[p.h] = 160;
                CHECK(at(OWN) && !at(OWN + 2));
            }
        }
    }
    now = "";
    CHECK(places >= 15);
    std::printf("%d calls, %d places\n", static_cast<int>(COUNT), places);
}

/* A game whose listing does not say that it plays with consoles nearby: no
 * such call is made, and it is told that nobody is there. */
static void nobodyNearby() {
    int asked = 0;
    for (size_t k = 0; k < COUNT; ++k) {
        const Link& l = CALLS[k];
        now = l.name;
        const bool gated = !strncmp(l.name, "near_", 5);
        CHECK(gated == (l.kind == CardCalls::Kind::Nearby));
        int numbers = 0;
        int32_t a[MOST_NUMBERS] = {3, 5, 9, 11, 13, 17, 19};
        for (const Place& p : placesOf(l.sig, numbers)) a[p.at] = static_cast<int32_t>(OWN);
        TwoMemories g;
        made = 0;
        const int32_t said = make(l, g, a, false);
        CHECK(!g.stopped() && made == (gated ? 0 : 1));
        if (!gated) continue;
        ++asked;
        const bool none = !strcmp(l.name, "near_table") || !strcmp(l.name, "near_invite") || strstr(l.name, "_ms");
        CHECK(said == (none ? -1 : 0));
    }
    now = "";
    CHECK(asked == 16);
}

/* The figure of the table that only the call itself knows: a piece of a data file. */
static void theFiguresOfTheCalls() {
    int found = 0, numbers = 0;
    for (size_t k = 0; k < COUNT; ++k) {
        const std::string name = now = CALLS[k].name;
        const std::vector<Place> all = placesOf(CALLS[k].sig, numbers);
        if (name == "file_read") {
            ++found;
            CHECK(all.size() == 1 && all[0].way == 'w' && all[0].each == 1 && all[0].most == static_cast<uint32_t>(CardFiles::PIECE_MAX));
        }
    }
    CHECK(found == 1);
    now = "";
}

int main() {
    everyPlaceOfEveryCall();
    nobodyNearby();
    theFiguresOfTheCalls();
    CHECK(CardCalls::fromEarlier("missing imported function") && CardCalls::fromEarlier("function signature mismatch"));
    CHECK(!CardCalls::fromEarlier("unknown opcode") && !CardCalls::fromEarlier(nullptr));
    if (failures) { std::printf("card_door: %d of %d FAILED\n", failures, checks); return 1; }
    std::printf("card_door: all %d good\n", checks);
    return 0;
}
