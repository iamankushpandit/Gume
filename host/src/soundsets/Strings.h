// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#pragma once

/* STRINGS: a small harp, or a ukulele. A plucked string has every overtone,
 * the high ones gone first; two of them, the second falling faster, are enough
 * for an ear to hear a finger let go of it. It speaks in strums -- a chord with
 * its notes a few hundredths apart -- which nothing struck one at a time does. */

#include "Scripts.h"

namespace HostSoundSets {
namespace Strings {

constexpr uint16_t BASE = timbresOf(5);
enum : uint16_t {
    TAP = BASE,    // a tap
    MUTED,         // a string stopped by the hand
    RUN,           // a note in a run
    LONG,          // the last note, left to ring
    PAD,           // Cinnamon's
    KEYS,          // the piano's, which has to hold
    END
};
/*          decay rel ratio odec glide att sus over  second: ratio decay level */
constexpr TimbreSpec TIMBRES[] = {
    /* TAP   */ {40, 0, 200, 25, 0, 1, 0, 60, 300, 15, 45},
    /* MUTED */ {18, 0, 200, 12, 0, 1, 0, 60, 300, 8, 45},
    /* RUN   */ {130, 0, 200, 80, 0, 1, 0, 60, 300, 45, 45},
    /* LONG  */ {230, 0, 200, 120, 0, 1, 0, 55, 300, 60, 40},
    /* PAD   */ {112, 0, 200, 80, 0, 1, 0, 55, 300, 45, 40},
    /* KEYS  */ {300, 60, 200, 130, 0, 1, 32, 50, 300, 60, 35},
};
static_assert(sizeof(TIMBRES) / sizeof(TIMBRES[0]) == END - BASE, "a timbre without a row");

constexpr Segment CUE_TAP[] = {note(587, 25, 191, TAP)};
constexpr Segment CUE_SELECT[] = {
    note(392, 16, 102, RUN),
    note(587, 16, 102, RUN),
    note(784, 60, 102, RUN),
};
constexpr Segment CUE_CORRECT[] = {
    note(392, 90, 132, RUN),
    note(523, 18, 132, RUN),
    note(659, 18, 132, RUN),
    note(784, 18, 132, RUN),
    note(1047, 130, 132, RUN),
};
constexpr Segment CUE_WRONG[] = {
    note(277, 16, 118, RUN),
    note(294, 130, 118, RUN),
    glide(220, 238, 1, 118, RUN),
    glide(233, 196, 150, 118, RUN),
};
constexpr Segment CUE_REVEAL[] = {  // a finger up the harp
    note(392, 24, 84, RUN),
    note(494, 24, 84, RUN),
    note(587, 24, 84, RUN),
    note(784, 24, 84, RUN),
    note(988, 70, 84, RUN),
};
constexpr Segment CUE_COIN[] = {
    note(784, 16, 147, RUN),
    note(1175, 60, 147, RUN),
};
constexpr Segment CUE_LEVEL_UP[] = {
    note(392, 85, 148, RUN),
    note(494, 85, 148, RUN),
    note(587, 85, 148, RUN),
    note(494, 18, 148, LONG),
    note(587, 18, 148, LONG),
    note(784, 150, 148, LONG),
};
constexpr Segment CUE_VICTORY[] = {
    note(392, 18, 102, RUN),
    note(523, 18, 102, RUN),
    note(659, 130, 102, RUN),
    note(440, 18, 102, RUN),
    note(587, 18, 102, RUN),
    note(698, 130, 102, RUN),
    note(523, 20, 102, LONG),
    note(659, 20, 102, LONG),
    note(784, 20, 102, LONG),
    note(1047, 220, 102, LONG),
};
constexpr Segment CUE_GAME_OVER[] = {
    note(440, 90, 164, RUN),
    note(392, 90, 164, RUN),
    note(330, 100, 164, RUN),
    note(165, 18, 164, RUN),
    note(220, 150, 164, RUN),
};
constexpr Segment CUE_HIGH_SCORE[] = {
    note(523, 18, 104, RUN),
    note(659, 18, 104, RUN),
    note(784, 80, 104, RUN),
    note(587, 18, 104, RUN),
    note(784, 18, 104, RUN),
    note(988, 80, 104, RUN),
    note(659, 18, 104, RUN),
    note(784, 18, 104, RUN),
    note(1047, 18, 104, LONG),
    note(1319, 220, 104, LONG),
};
constexpr Segment CUE_COUNTDOWN[] = {note(880, 30, 157, TAP)};
constexpr Segment CUE_WHOOSH[] = {  // and down it
    note(1047, 15, 255, MUTED),
    note(880, 15, 255, MUTED),
    note(784, 15, 255, MUTED),
    note(659, 15, 255, MUTED),
    note(587, 15, 255, MUTED),
    note(494, 15, 255, MUTED),
    note(392, 15, 255, MUTED),
};
constexpr Segment CUE_POP[] = {
    note(392, 20, 141, MUTED),
    note(784, 30, 141, TAP),
};
constexpr Segment CUE_STEP[] = {note(659, 30, 170, MUTED)};
constexpr Segment CUE_YOUR_TURN[] = {
    note(587, 16, 70, LONG),
    note(880, 150, 70, LONG),
    note(880, 16, 70, LONG),
    note(587, 190, 70, LONG),
};
constexpr Segment CUE_BELL[] = {
    note(784, 18, 102, LONG),
    note(988, 18, 102, LONG),
    note(1175, 215, 102, LONG),
    note(659, 18, 102, LONG),
    note(784, 18, 102, LONG),
    note(988, 160, 102, RUN),
};
constexpr Segment CUE_PAD_1[] = {note(392, 60, 155, PAD)};
constexpr Segment CUE_PAD_2[] = {note(523, 60, 163, PAD)};
constexpr Segment CUE_PAD_3[] = {note(659, 60, 168, PAD)};
constexpr Segment CUE_PAD_4[] = {note(784, 60, 170, PAD)};

constexpr Keys KEYBOARD = keysOn(KEYS, 140);

}  // namespace Strings
}  // namespace HostSoundSets
