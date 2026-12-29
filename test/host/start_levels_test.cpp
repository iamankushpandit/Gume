// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

/* The sound and the brightness a new console starts with (issue 154): which
 * console is a new one, and where the middle of a slider is.
 *
 * Built against src/hal/StartLevels.h and src/engine/SetupFlow.h, both pure:
 *
 *   g++ -std=c++17 -O2 -Wall -Wextra -Werror -I src test/host/start_levels_test.cpp -o start_levels_test && ./start_levels_test
 *
 * A new console is the one whose first-time setup begins at its first
 * question, for every stage that can be stored and every number of players:
 * one in use that is given this firmware, with no volume and no brightness
 * stored, keeps the loudest and the brightest it has been at. That Board
 * stores the two levels, that Skip and Leave setup leave them and that Reset
 * device brings them back is for tools/walk_test.py and
 * tools/walk_consoles_test.py, which start the program itself. */

#include "engine/SetupFlow.h"
#include "hal/StartLevels.h"

#include <cstdio>

namespace {

int checks = 0;
int failures = 0;

void check(bool ok, const char* what, int a = 0, int b = 0) {
    ++checks;
    if (ok) return;
    ++failures;
    std::printf("FAILED: %s (%d, %d)\n", what, a, b);
}

/* The two rules are written apart, because src/hal knows nothing of
 * src/engine; here they are one. */
void newIsWhereTheSetupBegins() {
    for (int stage = 0; stage <= 255; ++stage) {
        for (int players = 0; players <= 5; ++players) {
            const auto s = static_cast<uint8_t>(stage);
            const auto n = static_cast<uint8_t>(players);
            const bool begins = SetupFlow::atBoot(s, players > 0) == SetupFlow::AtBoot::Run &&
                                s == SetupFlow::STAGE_NONE;
            check(StartLevels::newConsole(s, n) == begins,
                  "a new console is not where the setup begins (stage, players)", stage, players);
        }
    }
}

void consolesInUse() {
    using StartLevels::newConsole;
    check(newConsole(SetupFlow::STAGE_NONE, 0), "nothing recorded and nobody on it is new");
    check(!newConsole(SetupFlow::STAGE_NONE, 1), "one from before the setup existed, updated, is in use");
    check(!newConsole(SetupFlow::STAGE_OFFER, 1), "one waiting to offer the tour is in use");
    check(!newConsole(SetupFlow::STAGE_DONE, 3), "one that has been set up is in use");
    check(!newConsole(static_cast<uint8_t>(SetupFlow::Step::Sound), 1), "one half way through its setup is in use");

    using StartLevels::lettersStartOff;
    check(lettersStartOff(true, false, true), "a new console with a keyboard starts with its letter search off");
    check(!lettersStartOff(true, false, false), "a new console with none starts with it on");
    check(!lettersStartOff(true, true, true), "a choice made is kept");
    check(!lettersStartOff(false, false, true), "a console in use that is updated keeps what it had");
}

/* Every ceiling a board states (include/boards/, host/boards/host.h), and the
 * brightness slider's 25 to 100. */
void middles() {
    using StartLevels::middle;
    check(middle(0, 85) == 42, "the codec boards' and the PC's sound", middle(0, 85));
    check(middle(0, 75) == 37, "the built-in DAC boards' sound", middle(0, 75));
    check(middle(0, 50) == 25, "the Attaky Core's sound", middle(0, 50));
    check(middle(25, 100) == 62, "the brightness", middle(25, 100));
    for (int least = 0; least <= 100; ++least) {
        for (int most = least; most <= 100; ++most) {
            const int m = middle(static_cast<uint8_t>(least), static_cast<uint8_t>(most));
            check(m - least == (most - least) / 2, "not the middle (least, most)", least, most);
        }
    }
}

}  // namespace

int main() {
    newIsWhereTheSetupBegins();
    consolesInUse();
    middles();
    std::printf("start_levels: %d checks, %d failures\n", checks, failures);
    return failures ? 1 : 0;
}
