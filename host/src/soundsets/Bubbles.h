// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#pragma once

/* BUBBLES: drops falling into water. What a drop says is a bubble closing: a
 * round note that slides UP as it goes, over in a few hundredths of a second.
 * Every note here slides, good ones up into place, and they fall unevenly, as
 * drops do. What is wrong goes down instead: a glug. */

#include "Scripts.h"

namespace HostSoundSets {
namespace Bubbles {

constexpr uint16_t BASE = timbresOf(4);
enum : uint16_t {
    TAP = BASE,    // a tap
    TICK,          // shorter: a counter's hop
    RUN,           // a note in a run
    LONG,          // the last note, left to ring
    DEEP,          // low and slow: wrong, and the end of a game
    SWISH,         // swells and slides
    PAD,           // Cinnamon's
    KEYS,          // the piano's, which has to hold
    END
};
/*          decay rel ratio odec glide att sus over  second: ratio decay level */
constexpr TimbreSpec TIMBRES[] = {
    /* TAP   */ {36, 0, 200, 10, 32, 1, 0, 15},
    /* TICK  */ {17, 0, 200, 8, 18, 1, 0, 15},
    /* RUN   */ {88, 0, 200, 20, 45, 2, 0, 18},
    /* LONG  */ {185, 0, 200, 30, 55, 2, 0, 18},
    /* DEEP  */ {125, 0, 200, 60, 120, 5, 0, 35},
    /* SWISH */ {58, 0, 200, 60, 150, 28, 0, 20},
    /* PAD   */ {108, 0, 200, 30, 0, 2, 0, 35},
    /* KEYS  */ {300, 60, 200, 40, 0, 2, 38, 30},
};
static_assert(sizeof(TIMBRES) / sizeof(TIMBRES[0]) == END - BASE, "a timbre without a row");

constexpr Segment CUE_TAP[] = {glide(420, 1047, 25, 111, TAP)};
constexpr Segment CUE_SELECT[] = {
    glide(392, 784, 70, 75, RUN),
    glide(587, 1175, 60, 75, LONG),
};
constexpr Segment CUE_CORRECT[] = {
    glide(330, 659, 55, 100, RUN),
    glide(440, 880, 95, 100, RUN),
    glide(392, 784, 45, 100, RUN),
    glide(659, 1319, 150, 100, RUN),
};
constexpr Segment CUE_WRONG[] = {  // glug, glug
    glide(494, 294, 130, 99, DEEP),
    glide(294, 165, 170, 99, DEEP),
};
constexpr Segment CUE_REVEAL[] = {
    glide(262, 523, 45, 70, RUN),
    glide(392, 784, 30, 70, RUN),
    glide(523, 1047, 55, 70, RUN),
    glide(784, 1568, 80, 70, RUN),
};
constexpr Segment CUE_COIN[] = {
    glide(659, 1319, 65, 96, RUN),
    glide(784, 1568, 70, 96, RUN),
};
constexpr Segment CUE_LEVEL_UP[] = {
    glide(294, 587, 90, 103, RUN),
    glide(392, 784, 45, 103, RUN),
    glide(392, 784, 90, 103, RUN),
    glide(494, 988, 45, 103, RUN),
    glide(587, 1175, 150, 103, LONG),
};
constexpr Segment CUE_VICTORY[] = {
    glide(262, 523, 70, 88, RUN),
    glide(330, 659, 45, 88, RUN),
    glide(392, 784, 110, 88, RUN),
    glide(330, 659, 45, 88, RUN),
    glide(392, 784, 70, 88, RUN),
    glide(523, 1047, 60, 88, LONG),
    glide(659, 1319, 260, 88, LONG),
};
constexpr Segment CUE_GAME_OVER[] = {
    glide(523, 392, 90, 120, DEEP),
    glide(440, 330, 100, 120, DEEP),
    glide(349, 247, 110, 120, DEEP),
    glide(262, 131, 160, 120, DEEP),
};
constexpr Segment CUE_HIGH_SCORE[] = {
    glide(523, 1047, 45, 89, RUN),
    glide(392, 784, 70, 89, RUN),
    glide(659, 1319, 45, 89, RUN),
    glide(523, 1047, 70, 89, RUN),
    glide(784, 1568, 90, 89, RUN),
    glide(523, 1047, 45, 89, LONG),
    glide(784, 1568, 200, 89, LONG),
};
constexpr Segment CUE_COUNTDOWN[] = {glide(587, 1175, 30, 105, TAP)};
constexpr Segment CUE_WHOOSH[] = {  // poured out
    glide(1319, 330, 1, 158, SWISH),
    air(1500, 900, 50, 14),
    air(1000, 800, 50, 18),
    air(600, 600, 50, 12),
};
constexpr Segment CUE_POP[] = {glide(262, 1319, 30, 107, TAP)};
constexpr Segment CUE_STEP[] = {glide(523, 988, 30, 103, TICK)};
constexpr Segment CUE_YOUR_TURN[] = {
    glide(440, 880, 160, 80, LONG),
    glide(440, 880, 200, 80, LONG),
};
constexpr Segment CUE_BELL[] = {
    glide(659, 1319, 75, 95, RUN),
    glide(659, 1319, 215, 95, LONG),
    glide(523, 1047, 75, 95, RUN),
    glide(523, 1047, 215, 95, LONG),
};
constexpr Segment CUE_PAD_1[] = {note(392, 60, 129, PAD)};
constexpr Segment CUE_PAD_2[] = {note(523, 60, 130, PAD)};
constexpr Segment CUE_PAD_3[] = {note(659, 60, 130, PAD)};
constexpr Segment CUE_PAD_4[] = {note(784, 60, 130, PAD)};

constexpr Keys KEYBOARD = keysOn(KEYS, 109);

}  // namespace Bubbles
}  // namespace HostSoundSets
