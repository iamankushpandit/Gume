// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

// The dots every quiz shows beside its level (src/games/LevelGoal.h) against
// the ladder that decides the level: full dots and "n more" are the meter's
// after every answer, and a player who gives n right answers in a row moves
// up on the n-th and not before.
//
//   g++ -std=c++17 -Wall -Wextra -Isrc test/host/level_goal_test.cpp -o level_goal_test

#include "games/LevelGoal.h"

#include <stdio.h>

static int failures = 0;
static void check(bool ok, const char* what, int a, int b) {
    if (ok) return;
    ++failures;
    printf("FAIL %s (%d, %d)\n", what, a, b);
}

int main() {
    using Course::Ladder;
    unsigned seed = 161;
    Ladder ladder;
    ladder.start(5, 0);
    check(LevelGoal::full(ladder, false) == 0, "a visit starts with no dot full", 0, 0);
    check(LevelGoal::toGo(ladder) == LevelGoal::DOTS, "and a whole row to go", LevelGoal::toGo(ladder), 0);

    for (int i = 0; i < 20000; ++i) {
        seed = seed * 1103515245u + 12345u;
        const bool right = ((seed >> 16) & 7) < 5;
        const uint8_t before = LevelGoal::full(ladder, false);
        const uint8_t levelBefore = ladder.level();
        const Ladder::Step step = ladder.answer(right);
        const int full = LevelGoal::full(ladder, false), toGo = LevelGoal::toGo(ladder);
        check(full >= 0 && full <= LevelGoal::DOTS, "never more dots than the row has", full, i);
        check(full == (ladder.meter() > 0 ? ladder.meter() : 0), "the full dots are the meter", full, ladder.meter());
        check(LevelGoal::full(ladder, step == Ladder::Step::Up) == LevelGoal::DOTS || step != Ladder::Step::Up,
              "a step up shows a whole row", full, i);
        if (step == Ladder::Step::Stay && right && ladder.meter() > 0 && before < LevelGoal::DOTS) {
            check(full == before + 1, "a right answer fills one", before, full);
        }
        if (step == Ladder::Step::Stay && !right) {
            check(full == (before > 2 ? before - 2 : 0), "a miss empties two", before, full);
        }
        /* "n more to Level m": exactly n, whatever came before. */
        if (!ladder.atTop()) {
            Ladder ahead = ladder;
            for (int n = 1; n <= toGo; ++n) {
                const Ladder::Step s = ahead.answer(true);
                check((s == Ladder::Step::Up) == (n == toGo), "n more right answers move up on the n-th", n, toGo);
            }
            check(ahead.level() == ladder.level() + 1, "to the level the words name", ahead.level(), levelBefore);
        } else if (((seed >> 20) & 31) == 0) {
            ladder.setLevel(1);   // and climb again
        }
    }
    printf(failures ? "%d failed\n" : "level goal: ok\n", failures);
    return failures ? 1 : 0;
}
