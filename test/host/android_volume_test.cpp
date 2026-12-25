// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

/* Whose level counts on Android, Braino's or the tablet's (issue 154): the
 * decision behind HostSystemVolumeAndroid.cpp, which needs a tablet to run.
 *
 * Built against host/android/src/AndroidVolumeLevel.h (pure, header-only):
 *
 *   g++ -std=c++17 -O2 -Wall -Wextra -Werror -Ihost/android/src test/host/android_volume_test.cpp -o android_volume_test && ./android_volume_test
 *
 * At a start the tablet's level stands. A level set after it is a choice and
 * reaches the tablet, whether or not the tablet's own has been read by then:
 * a new console's medium is set within a moment of the start, and used to be
 * lost there. And whatever is pressed on either side, in any order, the two
 * end on the same level. */

#include "AndroidVolumeLevel.h"

#include <cstdio>

namespace {

int checks = 0;
int failures = 0;

void check(bool ok, const char* what, int line) {
    ++checks;
    if (ok) return;
    ++failures;
    std::printf("FAILED line %d: %s\n", line, what);
}
#define CHECK(cond) check((cond), #cond, __LINE__)

constexpr int NOTHING = -1;
int wanted(AndroidVolumeLevel& l) {
    int v = 0;
    return l.takeWanted(v) ? v : NOTHING;
}
int outside(AndroidVolumeLevel& l) {
    int v = 0;
    return l.takeOutside(v) ? v : NOTHING;
}

void aStart() {
    AndroidVolumeLevel l;
    l.set(85);                       // what Braino had stored
    CHECK(wanted(l) == NOTHING);     // is not put on the tablet
    l.tabletAt(34);
    CHECK(outside(l) == 34);         // whose own is taken over, once
    CHECK(outside(l) == NOTHING);
    CHECK(wanted(l) == NOTHING);
}

void aNewConsole() {
    AndroidVolumeLevel late;         // the tablet's level is read after the choice
    late.set(85);
    late.set(42);
    late.tabletAt(34);
    CHECK(outside(late) == NOTHING);
    CHECK(wanted(late) == 42);
    CHECK(wanted(late) == NOTHING);

    AndroidVolumeLevel early;        // and before it
    early.set(85);
    early.tabletAt(34);
    early.set(42);
    CHECK(outside(early) == NOTHING);
    CHECK(wanted(early) == 42);
}

void theTabletsKeys() {
    AndroidVolumeLevel l;
    l.set(85);
    l.tabletAt(34);
    CHECK(outside(l) == 34);
    l.tabletAt(51);                  // pressed on the tablet
    CHECK(outside(l) == 51);
    l.tabletAt(57);                  // pressed, and then a level chosen in Braino
    l.set(20);
    CHECK(outside(l) == NOTHING);
    CHECK(wanted(l) == 20);
    l.set(30);                       // chosen, and the tablet's read before it is there
    l.tabletAt(57);
    CHECK(outside(l) == NOTHING);
    CHECK(wanted(l) == 30);
}

/* Both sides, as HostSystemVolumeAndroid.cpp's thread and Board::volume()
 * play them, through every order of six things that can happen. */
struct Sides {
    AndroidVolumeLevel level;
    int braino = 85;
    int tablet = 34;
    int last = 34;                   // what the thread has seen or set

    void begin() { level.set(braino); }
    void read() { level.tabletAt(tablet); }
    void choose(int v) {
        braino = v;
        level.set(v);
    }
    void look() {                    // the thread, once every 300 ms
        int v = 0;
        if (level.takeWanted(v)) {
            if (v != last) tablet = last = v;
        } else if (tablet != last) {
            last = tablet;
            level.tabletAt(tablet);
        }
    }
    void ask() {                     // Board::volume()
        int v = 0;
        if (level.takeOutside(v)) braino = v;
    }
    void happens(int what) {
        switch (what) {
            case 0: choose(20); break;
            case 1: choose(60); break;
            case 2: tablet = 20; break;
            case 3: tablet = 50; break;
            case 4: look(); break;
            default: ask(); break;
        }
    }
};

void everyOrder() {
    constexpr int KINDS = 6;
    constexpr int LONG = 6;
    int orders = 1;
    for (int i = 0; i < LONG; ++i) orders *= KINDS;
    for (int readAt = 0; readAt <= LONG; ++readAt) {   // when the tablet's level is first read
        for (int order = 0; order < orders; ++order) {
            Sides s;
            s.begin();
            for (int i = 0, rest = order; i <= LONG; ++i) {
                if (i == readAt) s.read(), s.last = s.tablet;
                if (i == LONG) break;
                const int what = rest % KINDS;
                rest /= KINDS;
                if (what == 4 && i < readAt) continue;   // the thread looks only once it has read
                s.happens(what);
            }
            for (int i = 0; i < 3; ++i) s.look(), s.ask();
            ++checks;
            if (s.braino != s.tablet) {
                ++failures;
                if (failures < 10) {
                    std::printf("FAILED: order %d, read at %d: Braino at %d, the tablet at %d\n",
                                order, readAt, s.braino, s.tablet);
                }
            }
        }
    }
}

}  // namespace

int main() {
    aStart();
    aNewConsole();
    theTabletsKeys();
    everyOrder();
    std::printf("android_volume: %d checks, %d failures\n", checks, failures);
    return failures ? 1 : 0;
}
