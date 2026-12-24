// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#if GUME_CARD_GAMES

#include "wasm/WasmStack.h"

#include <signal.h>
#include <unistd.h>

/* The host's threads have stacks of megabytes, so the interpreter runs on
 * the one it is called from and nothing is reserved. */
namespace WasmStack {

uint32_t reserve(uint32_t) { return 0; }
void release() {}
namespace {

/* The last resort, which nothing should reach. The firmware stops a game
 * three seconds into any call, loading included -- at its next call, its
 * next loop back edge or its next host call (WasmApp.cpp, WasmGuard.h,
 * tools/wasm3_patch.py) -- and goes home, and every host function bounds
 * what a game may ask of it (WasmClip.h). If something still held a call
 * this long it would be a defect in that, and here the program leaves, and
 * a card image starts it again (braino-run is respawned), rather than the
 * console being held until its power is cut. */
constexpr unsigned CALL_ENDS_PROGRAM_S = 10;

void gameHeldTheConsole(int) {
    static const char said[] = "[wasm] a game held the console: leaving\n";
    (void)!write(STDERR_FILENO, said, sizeof said - 1);
    _exit(3);
}

}  // namespace

void run(void (*fn)()) {
    signal(SIGALRM, gameHeldTheConsole);
    alarm(CALL_ENDS_PROGRAM_S);
    fn();
    alarm(0);
}
void onConsole(void (*fn)()) { fn(); }

/* alarm() replaces the one that was running. */
void onCard(void (*fn)()) {
    alarm(CALL_ENDS_PROGRAM_S);
    fn();
    alarm(CALL_ENDS_PROGRAM_S);
}
uint32_t untouched() { return 0; }

}  // namespace WasmStack

#endif  // GUME_CARD_GAMES
