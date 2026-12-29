// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#pragma once

/* BELLS: a music box, a thin steel tooth plucked and left to ring. A bar
 * that is not tuned like a marimba's sounds its second mode at 2.76 times the
 * note and its third at 5.4, and those two are what an ear calls metal and
 * glass. Its notes sit high and tumble over each other, and the end of a game
 * is the spring running down. */

#include "Scripts.h"

namespace HostSoundSets {
namespace Bells {

constexpr uint16_t BASE = timbresOf(3);
enum : uint16_t {
    TAP = BASE,    // a tap
    TICK,          // shorter: a counter's hop
    RUN,           // a note in a run
    LONG,          // the last note, left to ring
    PAD,           // Cinnamon's
    KEYS,          // the piano's, which has to hold
    END
};
/*          decay rel ratio odec glide att sus over  second: ratio decay level */
constexpr TimbreSpec TIMBRES[] = {
    /* TAP   */ {36, 0, 276, 14, 0, 1, 0, 40, 540, 6, 15},
    /* TICK  */ {16, 0, 276, 8, 0, 1, 0, 40},
    /* RUN   */ {115, 0, 276, 50, 0, 1, 0, 30, 540, 18, 14},
    /* LONG  */ {215, 0, 276, 90, 0, 1, 0, 28, 540, 30, 12},
    /* PAD   */ {112, 0, 276, 60, 0, 1, 0, 28, 540, 20, 12},
    /* KEYS  */ {300, 70, 276, 70, 0, 1, 32, 26, 540, 20, 10},
};
static_assert(sizeof(TIMBRES) / sizeof(TIMBRES[0]) == END - BASE, "a timbre without a row");

constexpr Segment CUE_TAP[] = {note(1319, 25, 113, TAP)};
constexpr Segment CUE_SELECT[] = {
    note(1047, 45, 79, RUN),
    note(1319, 60, 79, RUN),
};
constexpr Segment CUE_CORRECT[] = {
    note(1047, 60, 86, RUN),
    note(784, 60, 86, RUN),
    note(1319, 60, 86, RUN),
    note(1568, 140, 86, RUN),
};
constexpr Segment CUE_WRONG[] = {
    note(622, 120, 75, RUN),
    note(440, 150, 75, RUN),
};
constexpr Segment CUE_REVEAL[] = {
    note(784, 28, 58, RUN),
    note(988, 28, 58, RUN),
    note(1175, 28, 58, RUN),
    note(1568, 90, 58, RUN),
};
constexpr Segment CUE_COIN[] = {
    note(1175, 45, 94, RUN),
    note(1568, 70, 94, TAP),
    note(1568, 60, 94, RUN),
};
constexpr Segment CUE_LEVEL_UP[] = {
    note(784, 62, 87, RUN),
    note(1175, 62, 87, RUN),
    note(988, 62, 87, RUN),
    note(1319, 62, 87, RUN),
    note(1568, 150, 87, LONG),
};
constexpr Segment CUE_VICTORY[] = {
    note(1047, 85, 72, RUN),
    note(784, 85, 72, RUN),
    note(1047, 85, 72, RUN),
    note(1319, 85, 72, RUN),
    note(1047, 1, 72, LONG),
    note(1568, 280, 72, LONG),
};
constexpr Segment CUE_GAME_OVER[] = {  // the spring runs down
    note(784, 80, 94, RUN),
    note(659, 100, 94, RUN),
    note(523, 125, 94, RUN),
    note(392, 160, 94, RUN),
};
constexpr Segment CUE_HIGH_SCORE[] = {
    note(1047, 45, 72, RUN),
    note(1319, 45, 72, RUN),
    note(1175, 45, 72, RUN),
    note(1568, 45, 72, RUN),
    note(1319, 45, 72, RUN),
    note(1568, 90, 72, RUN),
    note(784, 1, 72, LONG),
    note(1047, 1, 72, LONG),
    note(1568, 200, 72, LONG),
};
constexpr Segment CUE_COUNTDOWN[] = {note(1568, 30, 102, TAP)};
constexpr Segment CUE_WHOOSH[] = {  // a finger down the comb
    note(1568, 18, 156, TICK),
    note(1319, 18, 156, TICK),
    note(1175, 18, 156, TICK),
    note(1047, 18, 156, TICK),
    note(880, 18, 156, TICK),
    note(784, 18, 156, TICK),
};
constexpr Segment CUE_POP[] = {
    note(784, 24, 84, TICK),
    note(1568, 30, 84, TAP),
};
constexpr Segment CUE_STEP[] = {note(1175, 30, 102, TICK)};
constexpr Segment CUE_YOUR_TURN[] = {
    note(1175, 160, 62, LONG),
    note(1175, 200, 62, LONG),
};
constexpr Segment CUE_BELL[] = {
    note(1568, 1, 95, LONG),
    note(988, 280, 95, LONG),
    note(1568, 1, 95, LONG),
    note(988, 280, 95, LONG),
};
constexpr Segment CUE_PAD_1[] = {note(392, 60, 130, PAD)};
constexpr Segment CUE_PAD_2[] = {note(523, 60, 132, PAD)};
constexpr Segment CUE_PAD_3[] = {note(659, 60, 133, PAD)};
constexpr Segment CUE_PAD_4[] = {note(784, 60, 133, PAD)};

constexpr Keys KEYBOARD = keysOn(KEYS, 115);

}  // namespace Bells
}  // namespace HostSoundSets
