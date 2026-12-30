// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

// Covers: progress

// Host-side test of engine/PlayRecord: the weekly record of ordinary play the
// Progress app is made of. PlayRecord is pure C++ with no Arduino in it, and
// this file is what proves that still holds.
//
// It is run by CI (tools/run_host_tests.py). Build and run it with any host
// C++17 compiler:
//
//   g++ -std=c++17 -O2 -Wall -Wextra -I src src/engine/PlayRecord.cpp src/engine/PracticeLog.cpp test/host/play_record_test.cpp -o play_record_test && ./play_record_test
//
// What it checks. A month and more of made-up play, thousands of visits, is
// added both to the record and to a plain list of answers, and every number
// the record holds is the list's: tried, right and points, a game a week. Weeks begin on Monday; a gap leaves empty weeks; nothing outlives
// eight. A date put right, back or forward. A console with no date counts
// periods, and the first real date follows them; one that had a date and has
// lost it moves no week. A write waits for a pause. A player's level is moved
// only by the course, never by practice at another level. A full file gives
// up the game played longest ago. Counting stops instead of wrapping. And the
// note a game leaves (engine/Heard.h): one a frame, the ladder's level before
// it moved, and another game's question kept under that game.

#include "engine/Course.h"
#include "engine/PlayRecord.h"
#include "engine/PracticeLog.h"

#include <cstdio>
#include <cstring>
#include <map>
#include <random>
#include <vector>

using namespace PlayRecord;

static int failures = 0;
static int checks = 0;
#define CHECK(c) do { ++checks; if (!(c)) { ++failures; std::printf("FAIL line %d: %s\n", __LINE__, #c); } } while (0)

static File f;

static Tally tally(uint16_t key, uint8_t level, uint8_t levels, uint8_t tried, uint8_t right, bool course = true) {
    return Tally{key, level, levels, course, tried, right, 0,
                 static_cast<uint16_t>(right * pointsAt(level, levels))};
}

static void aMonthOfPlay() {
    struct Said { uint16_t day, key; uint32_t tried, right, points; };
    std::mt19937 rng(329);
    for (int run = 0; run < 40; ++run) {
        reset(f);
        std::vector<Said> said;
        uint16_t day = static_cast<uint16_t>(700 + rng() % 7);
        const uint16_t first = day;
        while (day < first + 75) {
            for (unsigned v = rng() % 4; v > 0; --v) {
                const uint16_t key = static_cast<uint16_t>(1 + rng() % 15);
                const uint8_t levels = static_cast<uint8_t>(2 + key % 11);
                const uint8_t level = static_cast<uint8_t>(1 + rng() % levels);
                const uint8_t tried = static_cast<uint8_t>(1 + rng() % 30);
                const uint8_t right = static_cast<uint8_t>(rng() % (tried + 1));
                const Tally t = tally(key, level, levels, tried, right);
                add(f, t, day);
                said.push_back({day, key, tried, right, t.points});
            }
            day = static_cast<uint16_t>(day + 1 + (rng() % 9 == 0 ? rng() % 12 : 0));
        }
        turnTo(f, day);
        for (uint16_t key = 1; key <= 15; ++key) {
            const Game* g = find(f, key);
            for (uint8_t w = 0; w < WEEKS; ++w) {
                uint32_t tried = 0, right = 0, points = 0;
                for (const Said& s : said) {
                    if (s.key != key || (s.day - 1) / 7 != (day - 1) / 7 - w) continue;
                    tried += s.tried;
                    right += s.right;
                    points += s.points;
                }
                if (g == nullptr) {
                    CHECK(tried == 0);
                    continue;
                }
                CHECK(g->week[w].tried == tried);
                CHECK(g->week[w].right == right);
                CHECK(g->week[w].points == points);
            }
        }
        CHECK(valid(f));
    }
}

static void weeks() {
    CHECK(weekOf(Practice::dateKey(2024, 1, 1)) == 1);    // a Monday
    CHECK(weekOf(Practice::dateKey(2024, 1, 7)) == 1);
    CHECK(weekOf(Practice::dateKey(2024, 1, 8)) == 2);
    CHECK(weekOf(Practice::dateKey(2026, 12, 27)) + 1 == weekOf(Practice::dateKey(2026, 12, 28)));

    reset(f);
    add(f, tally(5, 1, 5, 10, 7), 701);
    add(f, tally(5, 1, 5, 10, 7), 701 + 21);
    CHECK(find(f, 5)->week[0].tried == 10 && find(f, 5)->week[1].tried == 0 && find(f, 5)->week[3].tried == 10);
    turnTo(f, 701 + 21 + 7 * 7);
    CHECK(find(f, 5)->week[7].tried == 10 && find(f, 5)->week[0].tried == 0);
    turnTo(f, 701 + 21 + 7 * 8);
    CHECK(find(f, 5)->week[7].tried == 0);
    CHECK(find(f, 5)->last == 722);                       // that it was played is not forgotten
    turnTo(f, 30000);
    CHECK(find(f, 5)->last == 722 && find(f, 5)->level == 1);

    /* The clock a little back: the newest week. Far back: a week of its own. */
    reset(f);
    add(f, tally(5, 1, 5, 3, 3), 800);
    add(f, tally(5, 1, 5, 4, 4), 790);
    CHECK(find(f, 5)->week[0].tried == 7 && f.week == weekOf(800));
    add(f, tally(5, 1, 5, 9, 9), 300);
    CHECK(find(f, 5)->week[0].tried == 9 && find(f, 5)->week[1].tried == 7 && f.week == weekOf(300));
}

static void noDate() {
    reset(f);
    for (int i = 0; i < 12; ++i) add(f, tally(9, 2, 4, 10, 6), 0);
    /* 50 answers fill a period: 50, 50, 20. */
    CHECK(f.week == (UNDATED | 3));
    CHECK(find(f, 9)->week[0].tried == 20 && find(f, 9)->week[1].tried == 50 && find(f, 9)->week[2].tried == 50);
    CHECK((find(f, 9)->last & UNDATED) != 0);
    add(f, tally(9, 2, 4, 1, 1), 1000);
    CHECK(f.week == weekOf(1000) && find(f, 9)->week[0].tried == 1 && find(f, 9)->week[1].tried == 20);
    add(f, tally(9, 2, 4, 2, 1), 0);                      // the date lost again
    CHECK(f.week == weekOf(1000) && find(f, 9)->week[0].tried == 3 && find(f, 9)->week[1].tried == 20);
    CHECK(find(f, 9)->last == (UNDATED | 1000));

    /* A board that finds its Wi-Fi every other day, for two weeks: a start
     * without the date moves no week, however many there are. */
    reset(f);
    for (uint16_t d = 0; d < 14; ++d) add(f, tally(9, 2, 4, 20, 12), d % 2 == 0 ? static_cast<uint16_t>(701 + d) : 0);
    CHECK(find(f, 9)->week[0].tried + find(f, 9)->week[1].tried == 14 * 20);
    /* 701 is a Monday, so its Sunday is a day with a date and the next Monday
     * is one without: counted in the week before, and in no other. */
    CHECK(find(f, 9)->week[1].tried == 160 && find(f, 9)->week[0].tried == 120);
    CHECK(find(f, 9)->week[2].tried == 0);
    reset(f);
    for (uint16_t w = 0; w < WEEKS; ++w) add(f, tally(9, 2, 4, 30, 20), static_cast<uint16_t>(701 + 7 * w));
    for (int i = 0; i < 4; ++i) add(f, tally(9, 2, 4, 5, 5), 0);
    for (uint8_t w = 0; w < WEEKS; ++w) CHECK(find(f, 9)->week[w].tried == (w == 0 ? 50 : 30));
    add(f, tally(9, 2, 4, 5, 5), static_cast<uint16_t>(701 + 7 * WEEKS));
    CHECK(find(f, 9)->week[1].tried == 50 && find(f, 9)->week[2].tried == 30);

    /* Which was played later. */
    CHECK(order(UNDATED | 3) < order(1000) && order(1000) < order(UNDATED | 1000) && order(UNDATED | 1000) < order(1001));
}

/* A write waits for a pause, and only then happens. */
static void pause() {
    Pause p;
    for (uint32_t i = 0; i < 19; ++i) p.heard(1, 1000 * i);
    CHECK(!p.due(1000000));                               // nineteen answers wait for the end of the visit
    p.heard(1, 20000);
    CHECK(!p.due(20000) && !p.due(20000 + Pause::QUIET_MS - 1) && p.due(20000 + Pause::QUIET_MS));
    CHECK(!p.due(19999));                                 // the clock read just before the answer
    p.touched(21000);                                     // a finger on the screen: not now
    CHECK(!p.due(20000 + Pause::QUIET_MS) && p.due(21000 + Pause::QUIET_MS));
    p.written();
    CHECK(!p.due(90000));
    p.heard(Pause::ENOUGH, 0xFFFFFF00u);                  // a game won, as the clock comes round
    CHECK(!p.due(0xFFFFFF00u) && p.due(0xFFFFFF00u + Pause::QUIET_MS));
    for (int i = 0; i < 100; ++i) p.heard(Pause::ENOUGH, 0);
    CHECK(p.due(Pause::QUIET_MS));                        // it never wraps
}

static void levels() {
    reset(f);
    add(f, tally(3, 4, 8, 10, 6), 701);
    add(f, tally(3, 4, 8, 10, 5), 703);
    const Game* g = find(f, 3);
    CHECK(g->level == 4 && g->levels == 8 && g->since == 701 && g->levelTried == 20 && g->levelRight == 11);
    add(f, tally(3, 1, 8, 10, 10, false), 704);           // practised an easy level
    CHECK(g->level == 4 && g->levelTried == 20 && g->week[0].tried == 20 && g->week[0].points == 11 * pointsAt(4, 8));
    CHECK(g->week[0].besideTried == 10 && g->week[0].besideRight == 10);
    add(f, tally(3, 4, 8, 5, 5, false), 704);             // practised this one: it counts
    CHECK(g->levelTried == 25 && g->since == 701 && g->week[0].tried == 25);
    add(f, tally(3, 5, 8, 1, 1), 705);
    CHECK(g->level == 5 && g->since == 705 && g->levelTried == 1 && g->levelRight == 1);

    CHECK(pointsAt(1, 8) == 10 && pointsAt(8, 8) == 20 && pointsAt(1, 1) == 10 && pointsAt(9, 8) == 20);
    for (uint8_t n = 2; n < 64; ++n) {
        for (uint8_t l = 2; l <= n; ++l) CHECK(pointsAt(l, n) >= pointsAt(static_cast<uint8_t>(l - 1), n));
    }
}

static void full() {
    reset(f);
    for (uint8_t i = 0; i < GAMES; ++i) add(f, tally(static_cast<uint16_t>(100 + i), 1, 3, 1, 1), static_cast<uint16_t>(900 + (i + 5) % GAMES));
    /* The one played longest ago is the one with (i + 5) % GAMES == 0. */
    const uint16_t gone = static_cast<uint16_t>(100 + GAMES - 5);
    CHECK(find(f, gone) != nullptr);
    add(f, tally(500, 1, 3, 1, 1), 930);
    CHECK(find(f, gone) == nullptr && find(f, 500) != nullptr);
    int kept = 0;
    for (uint8_t i = 0; i < GAMES; ++i) kept += find(f, static_cast<uint16_t>(100 + i)) != nullptr;
    CHECK(kept == GAMES - 1);

    reset(f);
    for (int i = 0; i < 400; ++i) add(f, tally(7, 20, 20, 25, 25), 900);
    CHECK(find(f, 7)->week[0].tried == MOST && find(f, 7)->week[0].right == MOST);
    CHECK(find(f, 7)->week[0].points == 20 * MOST);
    CHECK(find(f, 7)->levelRight <= find(f, 7)->levelTried);

    f.version = VERSION + 1;
    CHECK(!valid(f));
    CHECK(find(f, 0) == nullptr);
}

static void notes() {
    Heard::take();
    Course::Ladder l;
    l.start(5, 2);
    for (int i = 0; i < 5; ++i) l.answer(true);
    CHECK(l.answer(true) == Course::Ladder::Step::Up);
    Heard::Note n = Heard::take();
    CHECK(n.what == Heard::What::Right && n.level == 2 && n.levels == 5 && n.course && n.id == nullptr);
    CHECK(Heard::take().what == Heard::What::Nothing);

    Heard::answerOf("roman", 3, 6);
    l.answer(false);                                       // the asking game's own ladder
    n = Heard::take();
    CHECK(n.what == Heard::What::Wrong && std::strcmp(n.id, "roman") == 0 && n.level == 3 && n.levels == 6 && !n.course);
    l.answer(true);
    CHECK(Heard::take().id == nullptr);                    // and only the one

    Heard::finished(Heard::What::Won);
    n = Heard::take();
    CHECK(n.what == Heard::What::Won && n.level == 0);
}

int main() {
    CHECK(sizeof(File) == 1028);
    CHECK(sizeof(File) <= sizeof(Practice::Log));          // it is read into those bytes
    aMonthOfPlay();
    weeks();
    noDate();
    pause();
    levels();
    full();
    notes();
    std::printf("%d checks, %d failures\n", checks, failures);
    return failures == 0 ? 0 : 1;
}
