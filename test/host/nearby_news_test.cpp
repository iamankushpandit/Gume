// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

// Host-side test of engine/NearbyNews.h: when this console says something
// about the others in the room by itself (issue 324). It is pure C++ with no
// Arduino, and this file is what proves that still holds.
//
// It is run by CI (tools/run_host_tests.py). Build and run it with any host
// C++17 compiler:
//
//   g++ -std=c++17 -O2 -Wall -Wextra -I src test/host/nearby_news_test.cpp -o nearby_news_test && ./nearby_news_test
//
// What it checks: everybody there at the start is told once; a console that
// drops out and comes back is not told again until it has been away an hour,
// however often it drops; news comes in one message, fifteen minutes apart at
// the soonest, and only if something is still changed; a beaten score is told
// once; and with the administrator's switch off there is never any news, nor a
// heap of it when the switch goes on again.
#include "engine/NearbyNews.h"

#include <cstdio>

using namespace NearbyNews;

static int failures = 0;
static int checks = 0;
#define CHECK(cond)                                                       \
    do {                                                                  \
        ++checks;                                                         \
        if (!(cond)) {                                                    \
            ++failures;                                                   \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond);   \
        }                                                                 \
    } while (0)

static constexpr uint32_t SECOND = 1000, MINUTE = 60 * SECOND;
/* What is due where every score told of is still ahead. */
static News take(Ledger& l, bool wanted, uint32_t now) {
    return l.take(wanted, now, [](uint8_t, uint32_t) { return true; });
}
static bool none(const News& n) { return n.kind == News::Kind::None; }

/* From `start`, so that every rule is also held across millis() wrapping. */
static void run(uint32_t start) {
    Ledger l;
    uint32_t t = start;

    // The start: everybody nearby is an arrival, once.
    CHECK(l.heard("0BE1", 3, t));
    CHECK(l.heard("7E09", NO_GAME, t + SECOND));
    CHECK(!l.heard("0BE1", 3, t + 2 * SECOND));
    CHECK(none(take(l, true, t + 5 * SECOND)));

    // It drops out and comes back, forty times in forty minutes: nothing.
    for (int i = 0; i < 40; ++i) {
        t += MINUTE;
        l.left("0BE1", t);
        CHECK(!l.heard("0BE1", 3, t + 10 * SECOND));
        CHECK(none(take(l, true, t + 11 * SECOND)));      // nothing has changed either
    }

    // Away one second short of an hour: known. An hour: told again.
    t += MINUTE;
    l.left("0BE1", t);
    CHECK(!l.heard("0BE1", 3, t + ABSENT_MS - SECOND));
    t += ABSENT_MS;
    l.left("0BE1", t);
    l.left("0BE1", t + 30 * MINUTE);                     // said twice, counted from the first
    CHECK(l.heard("0BE1", 4, t + ABSENT_MS));
    t += ABSENT_MS;
    CHECK(none(take(l, true, t)));                        // its game went with its arrival

    // In the room for hours, then gone for a minute: not an hour's absence.
    t += 5 * ABSENT_MS;
    l.left("0BE1", t);
    CHECK(!l.heard("0BE1", 4, t + MINUTE));
    t += MINUTE;

    // News: one message, and the next no sooner than fifteen minutes on.
    CHECK(!l.heard("0BE1", 5, t));
    News n = take(l, true, t);
    CHECK(n.kind == News::Kind::Playing && n.count == 1 && n.firstGame == 5);
    CHECK(strcmp(n.first, "0BE1") == 0);
    const uint32_t told = t;
    l.heard("0BE1", 6, t + SECOND);
    l.heard("7E09", 7, t + SECOND);
    for (uint32_t w = SECOND; w < NEWS_EVERY_MS; w += SECOND) {
        if (!none(take(l, true, told + w))) CHECK(!"news inside fifteen minutes");
    }
    n = take(l, true, told + NEWS_EVERY_MS);
    CHECK(n.kind == News::Kind::Playing && n.count == 2);
    CHECK(n.firstGame == 6 && n.secondGame == 7 && strcmp(n.second, "7E09") == 0);
    t = told + NEWS_EVERY_MS;

    // Changed and changed back, home, or gone: nothing to say.
    l.heard("0BE1", 9, t + SECOND);
    l.heard("0BE1", 6, t + 2 * SECOND);
    l.heard("7E09", NO_GAME, t + SECOND);
    CHECK(none(take(l, true, t + NEWS_EVERY_MS)));
    l.heard("7E09", 8, t + NEWS_EVERY_MS);
    l.left("7E09", t + NEWS_EVERY_MS + SECOND);
    CHECK(none(take(l, true, t + 2 * NEWS_EVERY_MS)));
    // The one across the table is no news to this player.
    l.heard("0BE1", 11, t + 2 * NEWS_EVERY_MS);
    l.known("0BE1");
    CHECK(none(take(l, true, t + 3 * NEWS_EVERY_MS)));
    t += 3 * NEWS_EVERY_MS;

    // A beaten score: once, and before the games, which keep.
    l.beat("0BE1", 4, 120);
    l.heard("0BE1", 12, t);
    n = take(l, true, t);
    CHECK(n.kind == News::Kind::Beat && n.firstGame == 4 && n.score == 120);
    CHECK(none(take(l, true, t + MINUTE)));
    t += NEWS_EVERY_MS;
    n = take(l, true, t);
    CHECK(n.kind == News::Kind::Playing && n.firstGame == 12);
    l.left("0BE1", t);
    l.heard("0BE1", 12, t + MINUTE);
    l.beat("0BE1", 4, 120);                              // heard afresh, told already
    t += NEWS_EVERY_MS + MINUTE;
    CHECK(none(take(l, true, t)));
    l.beat("0BE1", 4, 130);
    CHECK(take(l, true, t).score == 130);
    t += NEWS_EVERY_MS;

    // The switch off: no news, and none saved up.
    l.heard("0BE1", 20, t);
    l.beat("0BE1", 4, 140);
    CHECK(none(take(l, false, t)));
    CHECK(none(take(l, true, t + SECOND)));
    CHECK(l.heard("AAAA", 1, t + SECOND));               // who is nearby has no switch

    // Nearby switched off and on: everybody was known.
    l.everybodyLeft(t + SECOND);
    CHECK(!l.heard("0BE1", 20, t + MINUTE));
}

/* Heard as ahead, and told up to fifteen minutes later: only if it still is,
 * for whoever is playing then. */
static void aScoreBeatenSince() {
    Ledger l;
    uint32_t t = SECOND, mine = 100;
    const auto due = [&](uint32_t at) {
        return l.take(true, at, [&](uint8_t game, uint32_t score) { return game == 4 && score > mine; });
    };
    l.heard("0BE1", 4, t);
    l.beat("0BE1", 4, 120);
    mine = 130;                                          // the player has beaten it since
    CHECK(none(due(t += NEWS_EVERY_MS)));
    CHECK(none(due(t += SECOND)));                       // dropped, not put off
    l.heard("0BE1", 4, t);
    mine = 90;                                           // another player, whom it does beat
    l.beat("0BE1", 4, 120);
    CHECK(due(t += SECOND).score == 120);                // and the wait was not used up on it
}

/* Nearby switched off before an arrival was told: it is one when it is back. */
static void anArrivalNeverTold() {
    Ledger l;
    CHECK(l.heard("7E09", NO_GAME, SECOND));
    CHECK(l.heard("0BE1", NO_GAME, SECOND));
    l.everybodyLeft(2 * SECOND);
    l.untold("7E09");
    CHECK(l.heard("7E09", NO_GAME, 9 * SECOND));
    CHECK(!l.heard("0BE1", NO_GAME, 9 * SECOND));
}

int main() {
    aScoreBeatenSince();
    anArrivalNeverTold();
    run(0);
    run(0xFFFFFFFFu - 30 * MINUTE);

    // More consoles than there are places: whoever is here keeps theirs.
    Ledger l;
    char id[5];
    CHECK(l.heard("HERE", 1, 0));
    for (unsigned i = 0; i < 60; ++i) {
        std::snprintf(id, sizeof(id), "%04X", i);
        CHECK(l.heard(id, 1, i * SECOND));
        l.left(id, i * SECOND + 1);
        CHECK(!l.heard("HERE", 1, i * SECOND + 2));
    }

    std::printf("%d checks, %d failures\n", checks, failures);
    return failures == 0 ? 0 : 1;
}
