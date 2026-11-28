// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

// Host-side test of src/engine/RecentQuestions.h: the history window that keeps
// a question from coming back too soon.
//
//   g++ -std=c++17 -O2 -Wall -Wextra -I src -I host/shim test/host/recent_questions_test.cpp -o recent_questions_test && ./recent_questions_test
//
// Checked: a fresh window remembers nothing; remember() and recentlyUsed()
// agree, and the window forgets the oldest token after DEPTH more; reset()
// forgets everything; pickIndex() stays in range, handles pools of 0 and 1,
// and, for a pool at least twice the window, never repeats a pick inside the
// window; a picked index is remembered like any other token.
#include "engine/RecentQuestions.h"

#include <cstdio>
#include <cstdlib>

// The shim only declares random(); the test supplies a small deterministic one
// so a failure reproduces.
static unsigned long rngState = 12345UL;
long random(long howBig) {
    if (howBig <= 0) return 0;
    rngState = rngState * 1103515245UL + 12345UL;
    return static_cast<long>((rngState >> 16) % static_cast<unsigned long>(howBig));
}

static int failures = 0;
static int checks = 0;
#define CHECK(cond, ...)                                                      \
    do {                                                                      \
        ++checks;                                                             \
        if (!(cond)) {                                                        \
            ++failures;                                                       \
            printf("FAIL %s:%d: ", __FILE__, __LINE__);                       \
            printf(__VA_ARGS__);                                              \
            printf("\n");                                                     \
        }                                                                     \
    } while (0)

static void tokens() {
    RecentQuestions r;
    CHECK(!r.recentlyUsed(0), "fresh window remembers token 0");
    CHECK(!r.recentlyUsed(7), "fresh window remembers token 7");

    r.remember(7);
    CHECK(r.recentlyUsed(7), "7 is remembered");
    CHECK(!r.recentlyUsed(8), "8 was never remembered");

    // Fill the window: 7 is the oldest of DEPTH tokens, so it is still there.
    for (uint32_t t = 100; t < 100 + RecentQuestions::DEPTH - 1; ++t) r.remember(t);
    CHECK(r.recentlyUsed(7), "7 survives until DEPTH tokens are in");

    // One more pushes the oldest (7) out.
    r.remember(999);
    CHECK(!r.recentlyUsed(7), "7 is forgotten after DEPTH newer tokens");
    CHECK(r.recentlyUsed(999), "the newest token is remembered");
    CHECK(r.recentlyUsed(100), "the second-oldest token is still remembered");

    r.reset();
    CHECK(!r.recentlyUsed(999), "reset forgets 999");
    CHECK(!r.recentlyUsed(100), "reset forgets 100");
}

static void pool_edges() {
    RecentQuestions r;
    CHECK(r.pickIndex(0) == 0, "an empty pool gives 0");
    CHECK(r.pickIndex(1) == 0, "a pool of one gives 0");
    // Neither call may leave a token behind that blocks later picks.
    for (int i = 0; i < 50; ++i) CHECK(r.pickIndex(1) == 0, "pool of one stays 0");
}

static void in_range_for_every_pool() {
    // Small pools: every pick is in range, and a pool of two never gets stuck.
    for (uint16_t pool = 2; pool <= 40; ++pool) {
        RecentQuestions r;
        for (int n = 0; n < 500; ++n) {
            const uint16_t pick = r.pickIndex(pool);
            CHECK(pick < pool, "pool %u pick %u out of range", pool, pick);
        }
    }
}

static void no_repeat_inside_window() {
    // When the pool is at least twice the window, the 40 rejection attempts
    // cannot realistically run out ((DEPTH / pool)^40 <= 1e-12), so a pick must
    // never be one of the previous DEPTH picks. Smaller pools are left out on
    // purpose: there pickIndex() may legitimately give up after 40 attempts and
    // take any value (see the "Exhausted" branch).
    for (uint16_t pool = 2 * RecentQuestions::DEPTH; pool <= 60; ++pool) {
        RecentQuestions r;
        uint16_t history[RecentQuestions::DEPTH] = {};
        for (int n = 0; n < 2000; ++n) {
            const uint16_t pick = r.pickIndex(pool);
            CHECK(pick < pool, "pool %u pick %u out of range", pool, pick);
            const int seenBefore = n < static_cast<int>(RecentQuestions::DEPTH)
                                       ? n
                                       : static_cast<int>(RecentQuestions::DEPTH);
            for (int i = 0; i < seenBefore; ++i) {
                CHECK(history[i] != pick, "pool %u: pick %u repeated within the window at n=%d", pool, pick, n);
            }
            history[n % RecentQuestions::DEPTH] = pick;
        }
    }
}

static void tokens_and_picks_share_history() {
    // pickIndex() records what it returns, so recentlyUsed() sees it.
    RecentQuestions r;
    const uint16_t pick = r.pickIndex(50);
    CHECK(r.recentlyUsed(pick), "a picked index is remembered");
}

int main() {
    tokens();
    pool_edges();
    in_range_for_every_pool();
    no_repeat_inside_window();
    tokens_and_picks_share_history();
    printf("%d checks, %d failures\n", checks, failures);
    return failures ? 1 : 0;
}
