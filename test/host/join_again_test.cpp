// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

/* When a console asks for its network again (src/hal/JoinAgain.h): a second
 * after a refusal, ten after silence, later and later while nothing comes of
 * it, and never while it is connected or was told to stop.
 *
 *   g++ -std=c++17 -Wall -Wextra -Isrc test/host/join_again_test.cpp -o join_again_test && ./join_again_test
 */

#include <cstdint>
#include <cstdio>
#include <initializer_list>

#include "hal/JoinAgain.h"

using Do = JoinAgain::Do;

static int failures = 0;
static void check(bool ok, const char* what) {
    if (ok) return;
    ++failures;
    std::printf("FAIL %s\n", what);
}

/* Ticks every 20 ms until something is to be done; how long that took, or
 * `most` if nothing was. */
static uint32_t until(JoinAgain& j, uint32_t& now, uint32_t refusals, uint32_t most, Do& what) {
    const uint32_t from = now;
    for (; now - from < most; now += 20) {
        what = j.tick(now, false, refusals);
        if (what != Do::Nothing) return now - from;
    }
    what = Do::Nothing;
    return most;
}

int main() {
    for (uint32_t start : {1000u, 0xFFFFF000u}) {   // and round the clock's end
        uint32_t now = start, refusals = 7;
        Do what;
        JoinAgain j;
        check(until(j, now, refusals, 3600000, what) == 3600000, "nobody asked: nothing is asked again");

        /* Refused, asked a second later, joined. */
        j.asked(now, refusals);
        now += 400;
        ++refusals;
        uint32_t took = until(j, now, refusals, 60000, what);
        check(what == Do::Ask && took == JoinAgain::REFUSED_MS, "refused: asked again after a second");
        j.asked(now, refusals);
        /* The try under way is not taken for refused because the last was. */
        check(j.tick(now + 2000, false, refusals) == Do::Nothing, "a try under way is left alone");
        now += 2000;
        check(j.tick(now, true, refusals) == Do::Joined, "joined, and said");
        check(j.tick(now + 20, true, refusals) == Do::Nothing, "and said once");
        now += 3600000;
        check(j.tick(now, true, refusals) == Do::Nothing, "connected: nothing to do for an hour");

        /* Lost, and refused on the way back. */
        check(j.tick(now += 20, false, refusals) == Do::Nothing, "lost: the platform tries first");
        ++refusals;
        took = until(j, now, refusals, 60000, what);
        check(what == Do::Ask && took == JoinAgain::REFUSED_MS, "lost and refused: asked again after a second");

        /* A password that was changed: later and later, never given up. */
        uint32_t last = 0;
        bool grew = true;
        for (int i = 0; i < 40; ++i) {
            j.asked(now, refusals);
            now += 300;
            ++refusals;
            took = until(j, now, refusals, 3600000, what);
            grew = grew && what == Do::Ask && took >= last && took <= JoinAgain::MOST_MS;
            last = took;
        }
        check(grew && last == JoinAgain::MOST_MS, "refused for ever: each wait longer, to five minutes");

        /* Once it is on, the waits begin again. */
        j.asked(now, refusals);
        check(j.tick(now += 20, true, refusals) == Do::Joined, "on at last");
        j.asked(now, refusals);
        took = until(j, now, refusals, 60000, what);
        check(what == Do::Ask && took == JoinAgain::SILENT_MS, "silence: asked again after ten seconds");

        j.stop();
        ++refusals;
        check(until(j, now, refusals, 3600000, what) == 3600000 && !j.watching(), "told to stop: nothing");
    }
    if (!failures) std::puts("join_again_test: ok");
    return failures ? 1 : 0;
}
