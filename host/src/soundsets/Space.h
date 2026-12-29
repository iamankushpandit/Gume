// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#pragma once

/* SPACE: night, and a long way off. Two voices a hundredth apart beat
 * against each other, a fifth hangs over them, and nothing is struck: every
 * sound swells in and slides to where it is going. The chords are open fifths
 * with no third, neither glad nor sad, so what a word means is all in which
 * way it slides. */

#include "Scripts.h"

namespace HostSoundSets {
namespace Space {

constexpr uint16_t BASE = timbresOf(6);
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
    /* TAP   */ {38, 0, 101, 200, 45, 5, 0, 80, 150, 60, 25},
    /* TICK  */ {23, 0, 101, 200, 25, 3, 0, 80},
    /* RUN   */ {125, 0, 101, 900, 110, 22, 0, 85, 150, 200, 30},
    /* LONG  */ {205, 0, 101, 900, 140, 26, 0, 85, 150, 300, 30},
    /* DEEP  */ {125, 0, 102, 900, 0, 22, 0, 85, 200, 200, 30},
    /* SWISH */ {78, 0, 101, 40, 160, 22, 0, 60},
    /* PAD   */ {105, 0, 101, 900, 0, 8, 0, 80, 200, 200, 25},
    /* KEYS  */ {300, 80, 101, 900, 0, 12, 40, 80, 200, 300, 20},
};
static_assert(sizeof(TIMBRES) / sizeof(TIMBRES[0]) == END - BASE, "a timbre without a row");

constexpr Segment CUE_TAP[] = {glide(587, 784, 25, 121, TAP)};
constexpr Segment CUE_SELECT[] = {
    glide(392, 587, 60, 123, RUN),
    glide(587, 880, 60, 123, RUN),
};
constexpr Segment CUE_CORRECT[] = {
    glide(392, 587, 110, 178, RUN),
    glide(587, 1175, 150, 178, RUN),
};
constexpr Segment CUE_WRONG[] = {glide(415, 196, 260, 155, DEEP)};
constexpr Segment CUE_REVEAL[] = {glide(294, 1175, 90, 153, RUN)};
constexpr Segment CUE_COIN[] = {
    glide(784, 1175, 40, 134, TAP),
    glide(1047, 1568, 60, 134, TAP),
    glide(1047, 1568, 60, 134, RUN),
};
constexpr Segment CUE_LEVEL_UP[] = {
    glide(294, 392, 110, 170, RUN),
    glide(392, 587, 110, 170, RUN),
    glide(587, 1175, 170, 170, LONG),
};
constexpr Segment CUE_VICTORY[] = {
    glide(196, 392, 90, 126, LONG),
    glide(392, 587, 90, 126, LONG),
    glide(587, 784, 90, 126, LONG),
    glide(784, 1175, 300, 126, LONG),
};
constexpr Segment CUE_GAME_OVER[] = {
    glide(392, 294, 150, 255, DEEP),
    glide(330, 82, 330, 255, DEEP),
};
constexpr Segment CUE_HIGH_SCORE[] = {
    glide(523, 784, 80, 136, RUN),
    glide(784, 1175, 80, 136, RUN),
    glide(1047, 1568, 160, 136, LONG),
    glide(392, 784, 1, 136, LONG),
    glide(784, 1568, 220, 136, LONG),
};
constexpr Segment CUE_COUNTDOWN[] = {glide(880, 880, 30, 111, TAP)};
constexpr Segment CUE_WHOOSH[] = {
    glide(1568, 523, 1, 115, SWISH),
    air(1800, 900, 60, 20),
    air(1000, 700, 60, 22),
};
constexpr Segment CUE_POP[] = {glide(294, 1175, 30, 123, TAP)};
constexpr Segment CUE_STEP[] = {glide(784, 740, 30, 79, TICK)};
constexpr Segment CUE_YOUR_TURN[] = {
    glide(659, 784, 170, 120, LONG),
    glide(659, 784, 200, 120, LONG),
};
constexpr Segment CUE_BELL[] = {
    glide(784, 1175, 290, 155, LONG),
    glide(1175, 784, 290, 155, LONG),
};
constexpr Segment CUE_PAD_1[] = {note(392, 60, 124, PAD)};
constexpr Segment CUE_PAD_2[] = {note(523, 60, 136, PAD)};
constexpr Segment CUE_PAD_3[] = {note(659, 60, 149, PAD)};
constexpr Segment CUE_PAD_4[] = {note(784, 60, 161, PAD)};

constexpr Keys KEYBOARD = keysOn(KEYS, 129);

}  // namespace Space
}  // namespace HostSoundSets
