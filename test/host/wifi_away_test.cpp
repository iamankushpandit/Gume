// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

/* Why the Wi-Fi station is away (src/hal/WifiAway.h): it comes back when the
 * last reason is over, whatever order they begin and end in.
 *
 *   g++ -std=c++17 -Wall -Wextra -Isrc test/host/wifi_away_test.cpp -o wifi_away_test && ./wifi_away_test
 */

#include <cstdio>

#include "hal/WifiAway.h"

static int failures = 0;
static void check(bool ok, const char* what) {
    if (ok) return;
    ++failures;
    std::printf("FAIL %s\n", what);
}

int main() {
    WifiAway w;
    check(!w.away() && !w.over(WifiAway::Sleep), "a wake from a short sleep brings nothing back");

    w.want(WifiAway::CardGame);
    check(w.away() && w.over(WifiAway::CardGame) && !w.away(), "a game opened and closed");

    /* The console sleeps with the game open, and is woken: the game goes on
     * with its memory. */
    w.want(WifiAway::CardGame);
    w.want(WifiAway::Sleep);
    check(!w.over(WifiAway::Sleep) && w.away(), "woken with the game open: still away");
    check(w.over(WifiAway::CardGame), "the game closed: back");

    /* The game is ended over the cable while the console sleeps. */
    w.want(WifiAway::CardGame);
    w.want(WifiAway::Sleep);
    check(!w.over(WifiAway::CardGame) && w.away(), "the game closed asleep: still away");
    check(w.over(WifiAway::Sleep), "woken: back");

    /* A game begun again without closing says so twice and once is enough. */
    w.want(WifiAway::CardGame);
    w.want(WifiAway::CardGame);
    check(w.over(WifiAway::CardGame) && !w.over(WifiAway::CardGame), "back once");

    /* On demand: work that is due comes before every reason. */
    w.want(WifiAway::Duty);
    w.want(WifiAway::CardGame);
    check(w.over(WifiAway::Any) && !w.away(), "work is due: back whatever wanted it away");
    check(!w.over(WifiAway::CardGame), "and the game that closes later owes nothing");

    if (!failures) std::puts("wifi_away_test: ok");
    return failures ? 1 : 0;
}
