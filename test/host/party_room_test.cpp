// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

// Host-side test of engine/PartyRoom.h: party mode's seats, names, reconnects
// and buzz order. Run by CI through tools/run_host_tests.py; by hand:
//
//   g++ -std=c++17 -O2 -Wall -Wextra -I src test/host/party_room_test.cpp -o party_room_test && ./party_room_test
#include "engine/PartyRoom.h"

#include <cstdio>
#include <cstring>

static int failures = 0, checks = 0;
#define CHECK(c)                                                         \
    do {                                                                 \
        ++checks;                                                        \
        if (!(c)) {                                                      \
            ++failures;                                                  \
            std::printf("FAIL line %d: %s\n", __LINE__, #c);             \
        }                                                                \
    } while (0)

static void names() {
    char out[Party::NAME_CHARS + 1];
    CHECK(Party::Room::cleanName("  Anna  ", out) && std::strcmp(out, "Anna") == 0);
    CHECK(Party::Room::cleanName("Big   Ben", out) && std::strcmp(out, "Big Ben") == 0);
    CHECK(!Party::Room::cleanName("   ", out));
    CHECK(!Party::Room::cleanName(nullptr, out));
    CHECK(Party::Room::cleanName("<b>\"x\"</b>", out) && std::strcmp(out, "bx/b") == 0);
    CHECK(Party::Room::cleanName("abcdefghijklmnopqrstuvwxyz", out) && std::strlen(out) == Party::NAME_CHARS);
    CHECK(Party::Room::cleanName("Zo\xc3\xab", out) && std::strcmp(out, "Zo") == 0);
}

static void seats() {
    Party::Room r;
    int seat = -1;
    CHECK(r.join(0, 101, "Anna", 0, seat) == Party::Join::Joined && seat == 0);
    CHECK(r.join(0, 102, "Anna", 0, seat) == Party::Join::Joined && seat == 1);
    CHECK(std::strcmp(r.player(1).name, "Anna 2") == 0);
    CHECK(r.join(0, 103, "  ", 0, seat) == Party::Join::NoName);
    for (int i = 2; i < Party::MAX_PLAYERS; ++i) {
        char n[8];
        std::snprintf(n, sizeof n, "P%d", i);
        CHECK(r.join(0, 200 + i, n, 0, seat) == Party::Join::Joined && seat == i);
    }
    CHECK(r.seated() == Party::MAX_PLAYERS);
    CHECK(r.join(0, 999, "Late", 0, seat) == Party::Join::Full);

    /* A dropped phone keeps its seat through the grace and gets it back. */
    r.award(0, 3);
    r.drop(0, 1000);
    CHECK(r.connected() == Party::MAX_PLAYERS - 1);
    CHECK(r.join(0, 999, "Late", 1500, seat) == Party::Join::Full);
    CHECK(r.expire(1000 + Party::RECONNECT_GRACE_MS - 1) == 0);
    CHECK(r.join(101, 0, "ignored", 2000, seat) == Party::Join::Rejoined && seat == 0);
    CHECK(r.player(0).points == 3 && std::strcmp(r.player(0).name, "Anna") == 0);

    /* Past the grace it is free for somebody new. */
    r.drop(0, 5000);
    CHECK(r.expire(5000 + Party::RECONNECT_GRACE_MS) == 1);
    CHECK(r.join(101, 0, "", 70000, seat) == Party::Join::NoName);   // old token is gone
    CHECK(r.join(0, 300, "Late", 70000, seat) == Party::Join::Joined && seat == 0);
    CHECK(r.player(0).points == 0);

    /* One that only went quiet keeps it for longer, points and all... */
    r.award(1, 5);
    r.drop(1, 100000, true);
    CHECK(r.expire(100000 + Party::ASLEEP_GRACE_MS - 1) == 0);
    CHECK(r.join(102, 0, "", 100000 + Party::ASLEEP_GRACE_MS - 1, seat) == Party::Join::Rejoined && seat == 1);
    CHECK(r.player(1).points == 5);
    /* ...but not from somebody new in a full room, after the shorter grace,
     * who gets the seat that has been empty longest. */
    r.drop(1, 1000000, true);
    r.drop(4, 1002000, true);
    CHECK(r.full(1000000 + Party::RECONNECT_GRACE_MS - 1) && !r.makeRoom(1000000 + Party::RECONNECT_GRACE_MS - 1));
    CHECK(!r.full(1000000 + Party::RECONNECT_GRACE_MS));
    /* A name typed wholly in Hindi or Russian is none here, and takes no seat. */
    CHECK(r.join(0, 302, "\xD0\x90\xD0\xBD\xD1\x8F", 1070000, seat) == Party::Join::NoName && r.valid(1) && r.valid(4));
    CHECK(r.join(0, 301, "New", 1070000, seat) == Party::Join::Joined && seat == 1 && r.player(1).points == 0);
    CHECK(r.valid(4) && !r.makeRoom(1002000));      // one seat for one newcomer
    CHECK(r.join(204, 0, "", 1070000, seat) == Party::Join::Rejoined && seat == 4);

    /* Leaving frees the seat at once. */
    r.leave(3);
    CHECK(!r.valid(3) && r.seated() == Party::MAX_PLAYERS - 1);
}

static void buzzer() {
    Party::Room r;
    int a, b, c;
    r.join(0, 1, "A", 0, a);
    r.join(0, 2, "B", 0, b);
    r.join(0, 3, "C", 0, c);
    CHECK(!r.buzz(a, 10));                 // no round open
    r.openRound();
    CHECK(r.round() == 1 && r.roundOpen());
    CHECK(r.buzz(b, 500));
    CHECK(!r.buzz(b, 400));                // once a round
    CHECK(r.buzz(c, 480));                 // stamped earlier: goes first
    CHECK(r.buzz(a, 620));
    CHECK(r.buzzCount() == 3);
    CHECK(r.buzzSeat(0) == c && r.buzzSeat(1) == b && r.buzzSeat(2) == a);
    CHECK(r.buzzBehindMs(1) == 20 && r.buzzBehindMs(2) == 140 && r.buzzBehindMs(0) == 0);
    CHECK(r.rankOf(a) == 2 && r.rankOf(7) == -1);
    r.drop(a, 700);
    r.leave(b);
    CHECK(r.buzzCount() == 2 && r.buzzSeat(1) == a);   // a dropped buzz stands, a leaver's goes
    r.closeRound();
    CHECK(!r.buzz(c, 800));
    r.openRound();
    CHECK(r.buzzCount() == 0 && r.round() == 2);
    CHECK(!r.buzz(a, 900));                // a's phone is gone
    CHECK(r.buzz(c, 900));
}

int main() {
    names();
    seats();
    buzzer();
    std::printf("party_room_test: %d checks, %d failures\n", checks, failures);
    return failures == 0 ? 0 : 1;
}
