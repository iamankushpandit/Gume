// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#pragma once

/* ARCADE: a small handheld of long ago, a square wave softened. A square is
 * its note and the odd ones above it, and one of those -- the third, a third
 * as strong -- is enough to say so without the edge that tires an ear.
 * Its runs are quick, because one voice of those machines had to sound like a
 * chord. None of them is a tune from anywhere: Coin in particular is not the
 * rising fourth everybody knows. */

#include "Scripts.h"

namespace HostSoundSets {
namespace Arcade {

constexpr uint16_t BASE = timbresOf(2);
enum : uint16_t {
    BLIP = BASE,   // a tap
    TICK,          // shorter: a counter's hop
    RUN,           // a note in a quick run
    LONG,          // the last note of one
    SOFT,          // rounder, an octave over it: falls
    FALL,          // the same, held: the end of a game
    SWISH,         // swells and slides
    PAD,           // Cinnamon's
    KEYS,          // the piano's
    END
};
/*          decay rel ratio odec glide att sus over  second: ratio decay level */
constexpr TimbreSpec TIMBRES[] = {
    /* BLIP  */ {34,    0, 300, 900,   0,   1,  0, 33},
    /* TICK  */ {17,    0, 300, 900,   0,   1,  0, 33},
    /* RUN   */ {90,    0, 300, 900,   0,   2,  0, 33},
    /* LONG  */ {200,   0, 300, 300,   0,   2,  0, 33},
    /* SOFT  */ {140,   0, 200, 900,   0,   3,  0, 40},
    /* FALL  */ {90,   60, 200, 900,   0,   3, 62, 40},
    /* SWISH */ {60,    0, 300, 900, 150,  30,  0, 25},
    /* PAD   */ {108,   0, 300, 300,   0,   3,  0, 30},
    /* KEYS  */ {300,  55, 300, 900,   0,   3, 42, 30},
};
static_assert(sizeof(TIMBRES) / sizeof(TIMBRES[0]) == END - BASE, "a timbre without a row");

constexpr Segment CUE_TAP[] = {glide(660, 880, 25, 100, BLIP)};
constexpr Segment CUE_SELECT[] = {
    note(784, 30, 73, RUN),         // G5
    note(1175, 60, 81, SOFT),       // D6
};
constexpr Segment CUE_CORRECT[] = {
    note(659, 40, 69, RUN),         // E5
    note(784, 40, 69, RUN),         // G5
    note(988, 40, 72, RUN),         // B5
    note(1319, 170, 83, LONG),      // E6
};
constexpr Segment CUE_WRONG[] = {
    note(330, 80, 78, SOFT),        // E4, D sharp 4, and a slide off it
    note(311, 80, 78, SOFT),
    glide(294, 208, 200, 92, SOFT),
};
constexpr Segment CUE_REVEAL[] = {
    note(523, 28, 56, RUN),
    note(659, 28, 58, RUN),
    note(784, 28, 60, RUN),
    note(1047, 90, 72, SOFT),
};
constexpr Segment CUE_COIN[] = {
    note(1047, 30, 68, RUN),        // C6
    note(1319, 30, 71, RUN),        // E6
    note(1568, 70, 83, RUN),        // G6
};
constexpr Segment CUE_LEVEL_UP[] = {
    note(587, 45, 70, RUN),         // D5
    note(784, 45, 72, RUN),         // G5
    note(988, 45, 72, RUN),         // B5
    note(784, 45, 72, RUN),         // G5
    note(988, 45, 74, RUN),         // B5
    note(1175, 180, 86, LONG),      // D6
};
constexpr Segment CUE_VICTORY[] = {
    note(523, 60, 78, RUN),         // C5
    note(659, 60, 78, RUN),         // E5
    note(784, 90, 83, RUN),         // G5
    note(659, 60, 78, RUN),         // E5
    note(784, 60, 81, RUN),         // G5
    note(523, 1, 52, LONG),         // C5 under C6
    note(1047, 320, 91, LONG),
};
constexpr Segment CUE_GAME_OVER[] = {
    note(392, 120, 92, FALL),       // G4
    note(330, 120, 92, FALL),       // E4
    note(262, 120, 98, FALL),       // C4
    glide(247, 123, 300, 118, FALL),
};
constexpr Segment CUE_HIGH_SCORE[] = {
    note(784, 50, 72, RUN),         // G5
    note(1047, 50, 72, RUN),        // C6
    note(1319, 50, 75, RUN),        // E6
    note(1047, 50, 72, RUN),        // C6
    note(1319, 50, 75, RUN),        // E6
    note(1568, 90, 80, LONG),       // G6
    note(1047, 1, 54, LONG),        // C6 and G6 together
    note(1568, 220, 75, LONG),
};
constexpr Segment CUE_COUNTDOWN[] = {note(1047, 30, 92, BLIP)};
constexpr Segment CUE_WHOOSH[] = {
    glide(1175, 330, 1, 72, SWISH),
    air(2200, 1400, 50, 12),
    air(1500, 1100, 50, 16),
    air(900, 900, 50, 10),
};
constexpr Segment CUE_POP[] = {glide(294, 1047, 35, 105, BLIP)};
constexpr Segment CUE_STEP[] = {note(784, 30, 95, TICK)};
constexpr Segment CUE_YOUR_TURN[] = {
    note(784, 160, 95, LONG),       // G5, twice
    note(784, 200, 98, LONG),
};
constexpr Segment CUE_BELL[] = {    // two trills, like a toy telephone
    note(1319, 55, 84, RUN), note(1047, 55, 84, RUN),
    note(1319, 55, 84, RUN), note(1047, 55, 84, RUN),
    note(1319, 180, 92, RUN),
    note(1319, 55, 84, RUN), note(1047, 55, 84, RUN),
    note(1319, 55, 84, RUN), note(1047, 55, 84, RUN),
    note(1319, 200, 92, RUN),
};
constexpr Segment CUE_PAD_1[] = {note(392, 60, 103, PAD)};
constexpr Segment CUE_PAD_2[] = {note(523, 60, 103, PAD)};
constexpr Segment CUE_PAD_3[] = {note(659, 60, 104, PAD)};
constexpr Segment CUE_PAD_4[] = {note(784, 60, 103, PAD)};

constexpr Keys KEYBOARD = keysOn(KEYS, 88);

}  // namespace Arcade
}  // namespace HostSoundSets
