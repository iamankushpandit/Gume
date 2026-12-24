// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

// Covers: scores

// Host-side test of engine/PracticeLog: the record of practice that the
// Scores app charts, day by day and level by level. PracticeLog is pure C++
// with no Arduino in it, and this file is what proves that still holds.
//
// It is run by CI (tools/run_host_tests.py). Build and run it with any host
// C++17 compiler:
//
//   g++ -std=c++17 -O2 -Wall -Wextra -I src src/engine/PracticeLog.cpp test/host/practice_log_test.cpp -o practice_log_test && ./practice_log_test
//
// What it checks. Dates: every day from 2024 to 2099 turns into a key and
// back, keys rise with the date, and leap days are where they should be. The
// ring: answers on the same day add up, a new day starts a new entry, the
// thirty-first day drops the oldest, entries read back oldest first, counts
// stop at 255 instead of wrapping, each answer's time capped. Validity: a fresh log is valid only for its
// own shape. Overall: days merged across levels match a brute-force sum,
// with more distinct days than the ring holds; sessions order before dates.
// And the size: the file is the same 2,192 bytes on every platform.

#include "engine/PracticeLog.h"

#include <cstdio>
#include <cstring>
#include <map>
#include <random>

using namespace Practice;

static int failures = 0;
static int checks = 0;

#define CHECK(cond, ...)                                                  \
    do {                                                                  \
        ++checks;                                                         \
        if (!(cond)) {                                                    \
            ++failures;                                                   \
            std::printf("FAIL %s:%d: %s -- ", __FILE__, __LINE__, #cond); \
            std::printf(__VA_ARGS__);                                     \
            std::printf("\n");                                            \
        }                                                                 \
    } while (0)

static Log log_;

static void testSize() {
    CHECK(sizeof(Day) == 6, "Day is %zu bytes", sizeof(Day));
    CHECK(sizeof(Log) == 2192, "Log is %zu bytes", sizeof(Log));
}

static void testDates() {
    CHECK(dateKey(2024, 1, 1) == 1, "2024-01-01 is key %u", dateKey(2024, 1, 1));
    CHECK(dateKey(2024, 2, 29) + 1 == dateKey(2024, 3, 1), "the leap day of 2024");
    CHECK(dateKey(2025, 2, 28) + 1 == dateKey(2025, 3, 1), "2025 has no leap day");
    CHECK(dateKey(2023, 12, 31) == 1, "before the epoch clamps to day 1");
    static const int dim[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    uint16_t prev = 0;
    for (int y = 2024; y <= 2099; ++y) {
        const bool leap = (y % 4 == 0 && y % 100 != 0) || y % 400 == 0;
        for (int m = 1; m <= 12; ++m) {
            const int days = dim[m - 1] + (m == 2 && leap ? 1 : 0);
            for (int d = 1; d <= days; ++d) {
                const uint16_t k = dateKey(y, m, d);
                CHECK(k == static_cast<uint16_t>(prev + 1), "%04d-%02d-%02d is key %u after %u", y, m, d, k, prev);
                CHECK(!isSession(k), "a date is not a session");
                int yy, mm, dd;
                dateOf(k, yy, mm, dd);
                CHECK(yy == y && mm == m && dd == d, "key %u reads back %04d-%02d-%02d", k, yy, mm, dd);
                prev = k;
            }
        }
    }
}

static void testRing() {
    reset(log_, 6);
    CHECK(valid(log_, 6), "a fresh log is valid for its own shape");
    CHECK(!valid(log_, 7), "and not for another game's");
    add(log_, 2, 100, true, 30);
    add(log_, 2, 100, false, 50);
    add(log_, 2, 100, true, 20);
    const LevelLog& l2 = log_.level[1];
    CHECK(l2.count == 1, "one day so far, %u", l2.count);
    const Summary s = newest(l2);
    CHECK(s.tried == 3 && s.right == 2 && s.tenths == 100, "3 tried, 2 right, 10 s: %u %u %u",
          static_cast<unsigned>(s.tried), static_cast<unsigned>(s.right), static_cast<unsigned>(s.tenths));
    CHECK(s.percent() == 67 && s.pace() == 33, "67%% at 3.3 s: %u %u", s.percent(), s.pace());

    add(log_, 0, 100, true, 1);
    add(log_, 7, 100, true, 1);
    add(log_, 1, 0, true, 1);
    CHECK(log_.level[0].count == 0, "level 0, a level past the game's and key 0 are refused");

    reset(log_, 6);
    for (uint16_t day = 1; day <= 45; ++day) add(log_, 3, day, day % 2 == 0, day);
    const LevelLog& l3 = log_.level[2];
    CHECK(l3.count == DAYS, "the ring holds thirty days, %u", l3.count);
    for (uint8_t i = 0; i < DAYS; ++i) {
        CHECK(at(l3, i).key == 16 + i, "oldest first: entry %u is day %u", i, at(l3, i).key);
    }

    reset(log_, 6);
    for (int i = 0; i < 400; ++i) add(log_, 1, 5, true, 60000);
    const Day& big = at(log_.level[0], 0);
    CHECK(big.tried == 255 && big.right == 255 && big.tenths == 255u * MAX_ANSWER_TENTHS,
          "a full day stops, each answer's time capped: %u %u %u", big.tried, big.right, big.tenths);

    /* A day that filled up keeps the pace it had: answers past 255 are not
     * counted, and neither is their time. */
    reset(log_, 6);
    for (int i = 0; i < 255; ++i) add(log_, 1, 5, i % 2 == 0, 20);
    for (int i = 0; i < 50; ++i) add(log_, 1, 5, false, 250);
    const Summary full = newest(log_.level[0]);
    CHECK(full.tried == 255 && full.right == 128 && full.pace() == 20,
          "after 255 the day is closed: %u %u %u", static_cast<unsigned>(full.tried),
          static_cast<unsigned>(full.right), full.pace());
}

static void testOverall() {
    std::mt19937 rng(7);
    for (int round = 0; round < 200; ++round) {
        reset(log_, 12);
        std::map<uint16_t, Summary> truth;
        /* Up to 60 distinct days across the levels, some of them sessions. */
        for (int n = 0; n < 900; ++n) {
            const uint8_t level = static_cast<uint8_t>(1 + rng() % 12);
            const bool session = round % 3 == 0 && rng() % 5 == 0;
            const uint16_t key = session ? static_cast<uint16_t>(SESSION_BIT | (1 + rng() % 20))
                                         : static_cast<uint16_t>(1 + rng() % 60);
            add(log_, level, key, rng() % 3 != 0, static_cast<uint16_t>(rng() % 90));
        }
        /* The truth is what the rings kept, summed per day. */
        for (uint8_t L = 0; L < 12; ++L) {
            const LevelLog& lvl = log_.level[L];
            for (uint8_t i = 0; i < lvl.count; ++i) {
                const Day& d = at(lvl, i);
                Summary& s = truth[d.key];
                s.right += d.right;
                s.tried += d.tried;
                s.tenths += d.tenths;
            }
        }
        uint16_t keys[DAYS];
        Summary sums[DAYS];
        const uint8_t n = overall(log_, keys, sums);
        CHECK(n == (truth.size() < DAYS ? truth.size() : DAYS), "round %d: %u days of %zu", round, n,
              truth.size());
        /* Order: sessions first, then dates, each rising -- and they are the
         * newest of their kind. */
        for (uint8_t i = 1; i < n; ++i) {
            const bool ok = (isSession(keys[i - 1]) && !isSession(keys[i])) ||
                            (isSession(keys[i - 1]) == isSession(keys[i]) && keys[i - 1] < keys[i]);
            CHECK(ok, "round %d: %u before %u", round, keys[i - 1], keys[i]);
        }
        for (uint8_t i = 0; i < n; ++i) {
            const Summary& t = truth[keys[i]];
            CHECK(t.right == sums[i].right && t.tried == sums[i].tried && t.tenths == sums[i].tenths,
                  "round %d day %u: summed in full", round, keys[i]);
        }
        /* Every day left out is older than every day kept. */
        if (n > 0) {
            for (const auto& kv : truth) {
                bool kept = false;
                for (uint8_t i = 0; i < n; ++i) kept = kept || keys[i] == kv.first;
                if (kept) continue;
                const uint16_t k = kv.first, first = keys[0];
                const bool older = (isSession(k) && !isSession(first)) ||
                                   (isSession(k) == isSession(first) && k < first);
                CHECK(older, "round %d: day %u left out but newer than %u", round, k, first);
            }
        }
    }
}

int main() {
    testSize();
    testDates();
    testRing();
    testOverall();
    std::printf("%d checks, %d failures\n", checks, failures);
    return failures == 0 ? 0 : 1;
}
