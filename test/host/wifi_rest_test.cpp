// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

// Host-side test of the Wi-Fi station while a game from a card is open on an
// ESP32 board (src/wasm/WifiRest.h): stopped for as long as the game runs,
// and running again once it has closed, whatever covered the game meanwhile.
//
//   * closed again at once, after the screen saver, after a short sleep and
//     after a long one: the station runs, and was started once;
//   * back in the game after any of those: it is stopped;
//   * opened over the cable on a console that had been asleep for a while:
//     the command wakes it first, so the station runs once the game closes;
//   * a station that was stopped before the game opened is left stopped, and
//     with no station to stop nothing is started;
//   * every order of saver, short sleep, long sleep and a game that failed,
//     up to six of them, ends with the station running.
//
//   g++ -std=c++17 -Wall -Wextra -Isrc test/host/wifi_rest_test.cpp -o /tmp/wifi_rest && /tmp/wifi_rest

#include <cstdio>

#include "wasm/WifiRest.h"

#define CHECK(cond)                                               \
    do {                                                          \
        ++checks;                                                 \
        if (!(cond)) {                                            \
            std::printf("FAILED line %d: %s\n", __LINE__, #cond); \
            ++failures;                                           \
        }                                                         \
    } while (0)

static int checks = 0;
static int failures = 0;

/* The board's switch, as Board::restWifiForSleep() and wakeWifiFromSleep()
 * keep it: stopping what is stopped and starting what runs do nothing. */
struct Station {
    bool there = true;      // Wi-Fi is set up, so there is a station to stop
    bool stopped = false;
    int starts = 0;

    bool resting() const { return stopped; }
    void rest() {
        if (there) stopped = true;
    }
    void wake() {
        if (!stopped) return;
        stopped = false;
        ++starts;
    }
};

/* A console with a card game on it, covered and uncovered as
 * AppRuntimeScreenSaver.cpp does it. */
struct Console {
    Station station;
    WifiRest rest;
    bool plays = true;      // the game runs: it has not failed

    void open() { rest.open(station); }
    void close() { rest.close(station); }
    /* WasmApp::resume(): a game that failed wants nothing stopped. */
    void back() {
        if (plays) rest.back(station);
    }
    /* The saver and the lock screen after it: neither asks for the station. */
    void saver() { back(); }
    /* The panel asleep. The station stops by itself after five minutes, and
     * waking starts it if it is stopped, whoever stopped it. */
    void sleep(bool long_) {
        if (long_) station.rest();
        station.wake();
        back();
    }
};

static void one(const char* what, void (*meanwhile)(Console&)) {
    Console c;
    c.open();
    CHECK(c.station.stopped);
    meanwhile(c);
    CHECK(c.station.stopped);
    const int before = c.station.starts;
    c.close();
    if (c.station.stopped) std::printf("  Wi-Fi is off after: %s\n", what);
    CHECK(!c.station.stopped);
    CHECK(c.station.starts == before + 1);
}

int main() {
    one("nothing", [](Console&) {});
    one("the screen saver", [](Console& c) { c.saver(); });
    one("the screen saver three times", [](Console& c) { c.saver(); c.saver(); c.saver(); });
    one("a short sleep", [](Console& c) { c.sleep(false); });
    one("a long sleep", [](Console& c) { c.sleep(true); });
    one("the saver and then a sleep", [](Console& c) { c.saver(); c.sleep(true); });
    one("a sleep and then the saver", [](Console& c) { c.sleep(false); c.saver(); });

    /* Begun over without having closed: still this game's. */
    {
        Console c;
        c.open();
        c.open();
        CHECK(c.station.stopped);
        c.close();
        CHECK(!c.station.stopped);
    }

    /* Opened over the cable on a console asleep for more than five minutes,
     * its station stopped by the sleep. The command wakes the console before
     * it opens anything (BrainoApp::wakeForCommand()), and that wake is what
     * starts the station; the game then stops it as any game does. Opened
     * with no wake it was the case below: nothing started the station again
     * until the console next slept and woke. That the command keeps to this
     * order is held by the `covered` run of wasm/sandbox/check.py. */
    {
        Console c;
        c.station.rest();
        c.station.wake();
        c.open();
        CHECK(c.station.stopped);
        const int before = c.station.starts;
        c.close();
        CHECK(!c.station.stopped);
        CHECK(c.station.starts == before + 1);
    }

    /* Stopped before the game opened, by something that starts it again
     * itself: a console whose station is on demand (hal/RadioDuty.h), where
     * Board::tickRadioDuty() starts it when it has work. The game closing
     * does not start it. */
    {
        Console c;
        c.station.stopped = true;
        c.open();
        c.close();
        CHECK(c.station.stopped);
        CHECK(c.station.starts == 0);
    }

    /* No Wi-Fi set up: nothing to stop, and nothing is started. */
    {
        Console c;
        c.station.there = false;
        c.open();
        c.saver();
        c.close();
        CHECK(!c.station.stopped);
        CHECK(c.station.starts == 0);
    }

    /* Closed twice: started once. */
    {
        Console c;
        c.open();
        c.close();
        c.close();
        CHECK(c.station.starts == 1);
    }

    /* Every order of what can happen to an open game, up to six long. */
    constexpr int KINDS = 4, LONGEST = 6;
    int orders = 0;
    for (int length = 0; length <= LONGEST; ++length) {
        int all = 1;
        for (int i = 0; i < length; ++i) all *= KINDS;
        for (int n = 0; n < all; ++n) {
            Console c;
            c.open();
            for (int i = 0, rest = n; i < length; ++i, rest /= KINDS) {
                switch (rest % KINDS) {
                    case 0: c.saver(); break;
                    case 1: c.sleep(false); break;
                    case 2: c.sleep(true); break;
                    default: c.plays = false; break;
                }
                if (c.plays) CHECK(c.station.stopped);   // while it runs, it is off
            }
            c.close();
            CHECK(!c.station.stopped);                   // closed, it is on
            ++orders;
        }
    }

    std::printf("wifi_rest_test: %d checks over %d orders, %d failures\n", checks, orders, failures);
    return failures ? 1 : 0;
}
