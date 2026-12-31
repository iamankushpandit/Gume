// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#pragma once

/* WOODEN: a marimba, a bar struck with a soft mallet. A marimba's bar is cut
 * so its first overtone is two octaves up, and that overtone is gone within a
 * few hundredths of a second; the knock is all in the first moment. Bars do
 * not glide, so a contour here is spelled in notes. */

#include "Scripts.h"

namespace HostSoundSets {
namespace Wooden {

constexpr uint16_t BASE = timbresOf(1);
enum : uint16_t {
    TAP = BASE,    // a fingertip on the edge of a bar
    KNOCK,         // shorter: a counter put down
    BAR,           // a bar in a run
    LONG,          // the last bar, left to ring
    PAD,           // Cinnamon's
    KEYS,          // the piano's, which has to hold
    END
};
/*          decay rel ratio odec glide att sus over  second: ratio decay level */
constexpr TimbreSpec TIMBRES[] = {
    /* TAP   */ {46,    0, 400,  12,   0,   1,  0, 45},
    /* KNOCK */ {19,    0, 276,   8,   0,   1,  0, 50},
    /* BAR   */ {125,   0, 400,  24,   0,   1,  0, 35},
    /* LONG  */ {215,   0, 400,  36,   0,   2,  0, 30},
    /* PAD   */ {112,   0, 400,  30,   0,   2,  0, 30},
    /* KEYS  */ {300,  70, 400,  34,   0,   2, 32, 30},
};
static_assert(sizeof(TIMBRES) / sizeof(TIMBRES[0]) == END - BASE, "a timbre without a row");

constexpr Segment CUE_TAP[] = {note(784, 25, 100, TAP)};
constexpr Segment CUE_SELECT[] = {
    note(587, 50, 90, BAR),         // D5
    note(880, 60, 96, BAR),         // A5
};
constexpr Segment CUE_CORRECT[] = {
    note(659, 85, 97, BAR),         // E5
    note(988, 85, 99, BAR),         // B5
    note(1319, 150, 101, BAR),       // E6
};
constexpr Segment CUE_WRONG[] = {
    note(392, 130, 105, BAR),       // G4
    note(233, 150, 131, BAR),       // and down to B-flat 3
};
constexpr Segment CUE_REVEAL[] = {  // a quick roll upwards
    note(523, 35, 74, BAR),
    note(784, 35, 78, BAR),
    note(1047, 90, 86, BAR),
};
constexpr Segment CUE_COIN[] = {
    note(988, 50, 90, BAR),         // B5
    note(1568, 80, 97, BAR),        // G6
};
constexpr Segment CUE_LEVEL_UP[] = {
    note(392, 75, 102, BAR),         // G4
    note(494, 75, 100, BAR),         // B4
    note(587, 75, 100, BAR),         // D5
    note(784, 150, 115, LONG),       // G5
};
constexpr Segment CUE_VICTORY[] = {
    note(523, 100, 97, BAR),        // C5
    note(659, 100, 97, BAR),        // E5
    note(784, 100, 97, BAR),        // G5
    note(523, 1, 69, LONG),         // C5 and C6 struck together
    note(1047, 300, 106, LONG),
};
constexpr Segment CUE_GAME_OVER[] = {
    note(392, 110, 125, BAR),       // G4
    note(330, 110, 128, BAR),       // E4
    note(262, 120, 135, BAR),       // C4
    note(196, 180, 160, BAR),       // G3
};
constexpr Segment CUE_HIGH_SCORE[] = {
    note(784, 60, 83, BAR),         // G5
    note(1047, 60, 83, BAR),        // C6
    note(1319, 60, 83, BAR),        // E6
    note(1568, 120, 90, LONG),      // G6
    note(1047, 1, 74, LONG),        // then C6 and G6 struck together
    note(1568, 200, 83, LONG),
};
constexpr Segment CUE_COUNTDOWN[] = {note(1175, 30, 100, TAP)};
constexpr Segment CUE_WHOOSH[] = {  // a mallet drawn down the bars
    note(1319, 20, 125, TAP),
    note(1175, 20, 125, TAP),
    note(988, 20, 125, KNOCK),
    note(784, 20, 125, KNOCK),
    note(659, 20, 125, KNOCK),
    note(523, 20, 120, KNOCK),
};
constexpr Segment CUE_POP[] = {
    note(523, 24, 84, KNOCK),       // C5
    note(1047, 30, 98, TAP),        // C6
};
constexpr Segment CUE_STEP[] = {note(880, 30, 92, KNOCK)};
constexpr Segment CUE_YOUR_TURN[] = {
    note(784, 160, 96, LONG),       // G5, twice
    note(784, 200, 98, LONG),
};
constexpr Segment CUE_BELL[] = {
    note(1319, 290, 140, LONG),     // E6
    note(1047, 290, 140, LONG),     // C6
};
constexpr Segment CUE_PAD_1[] = {note(392, 60, 118, PAD)};
constexpr Segment CUE_PAD_2[] = {note(523, 60, 114, PAD)};
constexpr Segment CUE_PAD_3[] = {note(659, 60, 112, PAD)};
constexpr Segment CUE_PAD_4[] = {note(784, 60, 110, PAD)};

constexpr Keys KEYBOARD = keysOn(KEYS, 110);

}  // namespace Wooden
}  // namespace HostSoundSets
