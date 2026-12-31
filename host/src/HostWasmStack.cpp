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

#include "wasm/WasmDepth.h"

/* wasm3's, put there by tools/wasm3_patch.py. */
extern "C" const char* m3_BrainoStackFloor;

/* The host's threads have stacks of megabytes, so the interpreter runs on
 * the one it is called from and nothing is reserved. It has a floor all the
 * same: a function that calls itself for ever would otherwise end the
 * program where a board ends the game. */
namespace WasmStack {

uint32_t reserve(uint32_t) {
    m3_BrainoStackFloor = static_cast<const char*>(__builtin_frame_address(0)) - WasmDepth::HOST_DEPTH;
    return 0;
}
bool needed() { return false; }
void release() { m3_BrainoStackFloor = nullptr; }
uint32_t left() { return WasmDepth::HOST_DEPTH; }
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

bool inCall = false;

}  // namespace

void run(void (*fn)()) {
    signal(SIGALRM, gameHeldTheConsole);
    inCall = true;
    alarm(CALL_ENDS_PROGRAM_S);
    fn();
    alarm(0);
    inCall = false;
}
void onConsole(void (*fn)()) { fn(); }

/* alarm() replaces the one that was running. Outside a call none is, and one
 * begun here would end the program ten seconds later, nobody calling it off. */
void onCard(void (*fn)()) {
    if (!inCall) {
        fn();
        return;
    }
    alarm(CALL_ENDS_PROGRAM_S);
    fn();
    alarm(CALL_ENDS_PROGRAM_S);
}
uint32_t untouched() { return 0; }

}  // namespace WasmStack

#endif  // GUME_CARD_GAMES
