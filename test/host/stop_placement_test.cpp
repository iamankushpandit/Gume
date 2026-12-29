// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

/* When the d-pad's selector is placed, and on what (issue 302): one rule for
 * the boards and for Linux.
 *
 *   g++ -std=c++17 -Wall -Wextra -Isrc test/host/stop_placement_test.cpp -o stop_placement_test
 */
#include <cstdio>

#include "ui/FocusMath.h"
#include "ui/StopPlacement.h"

static int checks = 0, failures = 0;
#define CHECK(x) do { ++checks; if (!(x)) { ++failures; std::printf("line %d: %s\n", __LINE__, #x); } } while (0)

using Ui::StopPlacement;
using Do = StopPlacement::Do;
using FocusMath::Box;

static Box box(int x, int y, int w, int h, bool header = false, bool tab = false) {
    Box b;
    b.x0 = static_cast<int16_t>(x);
    b.y0 = static_cast<int16_t>(y);
    b.x1 = static_cast<int16_t>(x + w - 1);
    b.y1 = static_cast<int16_t>(y + h - 1);
    b.header = header;
    b.tab = tab;
    return b;
}

int main() {
    /* A new screen is placed once, and one that says nothing more is left. */
    {
        StopPlacement p;
        CHECK(p.frame(0, 0, false) == Do::Fresh);
        CHECK(p.frame(0, 0, false) == Do::Nothing);
        CHECK(p.frame(1, 0, false) == Do::Fresh);
        CHECK(p.frame(1, 0, false) == Do::Nothing);
        /* The game behind Carry on? is another screen, named or not. */
        CHECK(p.frame(2, 1, false) == Do::Fresh);
        CHECK(p.frame(2, 1, false) == Do::Nothing);
        /* A step of the setup, or a tab, names its own. */
        CHECK(p.frame(2, 2, false) == Do::Move);
        CHECK(p.frame(2, 2, false) == Do::Nothing);
    }
    /* The saver, sleep and the lock screen, one after another: let go once,
     * and back once, even if the screen named something as it was covered. */
    {
        StopPlacement p;
        p.frame(5, 3, false);
        CHECK(p.frame(5, 3, true) == Do::Away);
        for (int i = 0; i < 100; ++i) CHECK(p.frame(5, 3, true) == Do::Nothing);
        CHECK(p.frame(5, 4, false) == Do::Back);
        CHECK(p.frame(5, 4, false) == Do::Nothing);
        /* Idle ended the administrator's session: another screen comes up. */
        CHECK(p.frame(5, 4, true) == Do::Away);
        CHECK(p.frame(6, 4, false) == Do::Fresh);
        CHECK(p.frame(6, 4, false) == Do::Nothing);
    }
    /* On what: the topmost row, then its leftmost; never the header, and not
     * the tabs while there is anything under them. */
    {
        Box s[5] = {box(5, 5, 20, 18, true), box(0, 32, 64, 20, false, true), box(64, 32, 64, 20, false, true),
                    box(164, 58, 144, 28), box(8, 60, 144, 28)};
        CHECK(FocusMath::firstToGoOn(s, 5) == 4);
        CHECK(FocusMath::firstToGoOn(s, 4) == 3);
        CHECK(FocusMath::firstToGoOn(s, 3) == 1);   // nothing but tabs
        CHECK(FocusMath::firstToGoOn(s, 1) == -1);  // nothing but the header
        CHECK(FocusMath::firstToGoOn(s, 0) == -1);
        /* A wide button at the top is before a small one lower and nearer the
         * corner, which is where the boards used to go instead. */
        Box t[2] = {box(8, 100, 30, 30), box(100, 40, 212, 30)};
        CHECK(FocusMath::firstToGoOn(t, 2) == 1);
    }
    std::printf("stop_placement_test: %d checks, %d failures\n", checks, failures);
    return failures != 0;
}
