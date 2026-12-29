// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#pragma once

/* DRUMS: small hand drums. A skin's overtones are nowhere near a tune's --
 * 1.59 and 2.3 times the note -- and they are gone at once, and the note itself
 * drops as the skin settles. High drums and low ones keep right and wrong
 * apart, and rhythm says the rest: it is the one set that plays patterns
 * rather than tunes. */

#include "Scripts.h"

namespace HostSoundSets {
namespace Drums {

constexpr uint16_t BASE = timbresOf(7);
enum : uint16_t {
    TAP = BASE,    // a tap
    TICK,          // shorter: a counter's hop
    RUN,           // a note in a run
    LONG,          // the last note, left to ring
    DEEP,          // low and slow: wrong, and the end of a game
    PAD,           // Cinnamon's
    KEYS,          // the piano's, which has to hold
    END
};
/*          decay rel ratio odec glide att sus over  second: ratio decay level */
constexpr TimbreSpec TIMBRES[] = {
    /* TAP   */ {36, 0, 159, 18, 14, 1, 0, 60, 230, 8, 45},
    /* TICK  */ {16, 0, 159, 10, 8, 1, 0, 60, 230, 6, 45},
    /* RUN   */ {80, 0, 159, 30, 24, 1, 0, 55, 230, 14, 45},
    /* LONG  */ {150, 0, 159, 45, 30, 1, 0, 50, 230, 18, 40},
    /* DEEP  */ {95, 0, 159, 45, 45, 1, 0, 60, 230, 20, 40},
    /* PAD   */ {105, 0, 159, 30, 0, 1, 0, 45, 230, 14, 35},
    /* KEYS  */ {260, 60, 159, 40, 0, 1, 30, 40, 230, 16, 30},
};
static_assert(sizeof(TIMBRES) / sizeof(TIMBRES[0]) == END - BASE, "a timbre without a row");

constexpr Segment CUE_TAP[] = {glide(660, 440, 25, 251, TAP)};
constexpr Segment CUE_SELECT[] = {
    glide(440, 294, 60, 199, RUN),
    glide(660, 440, 60, 199, LONG),
};
constexpr Segment CUE_CORRECT[] = {
    glide(440, 294, 60, 238, RUN),
    glide(590, 392, 60, 238, RUN),
    glide(590, 392, 90, 238, RUN),
    glide(880, 587, 150, 238, LONG),
};
constexpr Segment CUE_WRONG[] = {
    glide(330, 196, 150, 195, DEEP),
    glide(262, 139, 170, 195, DEEP),
};
constexpr Segment CUE_REVEAL[] = {  // a roll, quickening
    glide(392, 262, 70, 123, RUN),
    glide(494, 330, 50, 123, RUN),
    glide(590, 392, 35, 123, RUN),
    glide(740, 494, 28, 123, RUN),
    glide(990, 659, 90, 123, LONG),
};
constexpr Segment CUE_COIN[] = {
    glide(880, 587, 50, 202, RUN),
    glide(1320, 880, 70, 202, RUN),
};
constexpr Segment CUE_LEVEL_UP[] = {
    glide(440, 294, 110, 209, RUN),
    glide(440, 294, 55, 209, RUN),
    glide(590, 392, 110, 209, RUN),
    glide(590, 392, 55, 209, RUN),
    glide(880, 587, 110, 209, RUN),
    glide(1175, 784, 150, 209, LONG),
};
constexpr Segment CUE_VICTORY[] = {
    glide(392, 262, 110, 213, RUN),
    glide(590, 392, 55, 213, RUN),
    glide(590, 392, 110, 213, RUN),
    glide(392, 262, 110, 213, RUN),
    glide(590, 392, 55, 213, RUN),
    glide(784, 523, 110, 213, RUN),
    glide(590, 392, 1, 213, LONG),
    glide(1175, 784, 250, 213, LONG),
};
constexpr Segment CUE_GAME_OVER[] = {
    glide(590, 392, 130, 236, DEEP),
    glide(440, 294, 140, 236, DEEP),
    glide(330, 196, 150, 236, DEEP),
    glide(247, 131, 200, 236, DEEP),
};
constexpr Segment CUE_HIGH_SCORE[] = {
    glide(590, 392, 45, 194, RUN),
    glide(590, 392, 45, 194, RUN),
    glide(784, 523, 45, 194, RUN),
    glide(784, 523, 45, 194, RUN),
    glide(990, 659, 45, 194, RUN),
    glide(990, 659, 45, 194, RUN),
    glide(1175, 784, 130, 194, RUN),
    glide(784, 523, 65, 194, RUN),
    glide(784, 523, 1, 194, LONG),
    glide(1568, 1047, 220, 194, LONG),
};
constexpr Segment CUE_COUNTDOWN[] = {glide(990, 659, 30, 188, TAP)};
constexpr Segment CUE_WHOOSH[] = {
    glide(1175, 784, 16, 185, TAP),
    glide(990, 659, 16, 185, TAP),
    glide(784, 523, 16, 185, TAP),
    glide(660, 440, 16, 185, TAP),
    glide(494, 330, 16, 190, TICK),
};
constexpr Segment CUE_POP[] = {
    glide(392, 262, 26, 174, TICK),
    glide(880, 587, 30, 174, TAP),
};
constexpr Segment CUE_STEP[] = {glide(784, 523, 30, 201, TICK)};
constexpr Segment CUE_YOUR_TURN[] = {
    glide(880, 587, 80, 157, RUN),
    glide(880, 587, 190, 157, LONG),
    glide(880, 587, 80, 157, RUN),
    glide(880, 587, 200, 157, LONG),
};
constexpr Segment CUE_BELL[] = {
    glide(1175, 784, 75, 178, RUN),
    glide(1175, 784, 75, 178, RUN),
    glide(1175, 784, 160, 178, LONG),
    glide(880, 587, 75, 178, RUN),
    glide(880, 587, 75, 178, RUN),
    glide(880, 587, 200, 178, LONG),
};
constexpr Segment CUE_PAD_1[] = {note(392, 60, 174, PAD)};
constexpr Segment CUE_PAD_2[] = {note(523, 60, 174, PAD)};
constexpr Segment CUE_PAD_3[] = {note(659, 60, 176, PAD)};
constexpr Segment CUE_PAD_4[] = {note(784, 60, 176, PAD)};

constexpr Keys KEYBOARD = keysOn(KEYS, 150);

}  // namespace Drums
}  // namespace HostSoundSets
