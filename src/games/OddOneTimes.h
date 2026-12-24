// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#pragma once

/* Odd One Out's two modes and the times Timed keeps. Pure C++, no Arduino:
 * test/host/odd_one_course_test.cpp checks it.
 *
 * One blob per player (saveBlob, so profile-scoped, and dropped for Guest)
 * holds the mode the player chose last and their fastest right answer at
 * each level, in milliseconds. 0 is "no right answer timed at this level
 * yet". */

#include <cstddef>
#include <cstdint>
#include <cstdio>

#include "OddOneCourse.h"
#include "ui/Lang.h"

namespace OddOneTimes {

enum class Mode : uint8_t { Timed = 0, Practice = 1 };

constexpr const char* SAVE_KEY = "oddTimes";
constexpr uint8_t SAVE_VERSION = 1;

struct Save {
    uint8_t version;
    uint8_t mode;
    uint16_t bestMs[OddOneCourse::LEVEL_COUNT];
};

/* A blob of another shape, or a version this code does not know, starts
 * over: Timed, nothing timed yet. */
inline void sanitise(Save& s) {
    if (s.version != SAVE_VERSION) {
        s = Save{};
        s.version = SAVE_VERSION;
    }
    if (s.mode > static_cast<uint8_t>(Mode::Practice)) {
        s.mode = static_cast<uint8_t>(Mode::Timed);
    }
}

inline Mode modeOf(const Save& s) {
    return s.mode == static_cast<uint8_t>(Mode::Practice) ? Mode::Practice : Mode::Timed;
}

/* A reaction in microseconds, as milliseconds that fit the blob: never 0
 * (that means "none"), at most 65.535 s. */
inline uint16_t toMs(uint32_t us) {
    const uint32_t ms = us / 1000u;
    if (ms == 0) return 1;
    return ms > 0xFFFFu ? static_cast<uint16_t>(0xFFFFu) : static_cast<uint16_t>(ms);
}

/* What the chart compares: this answer, and the fastest before it. */
struct Result {
    uint16_t youMs;
    uint16_t fastestMs;   // the best before this answer, 0 if there was none
    bool newBest;
};

/* A right answer at `level` took `ms`. Keeps it if it is the fastest, and
 * says what it was measured against. */
inline Result record(Save& s, uint8_t level, uint16_t ms) {
    const uint8_t i = static_cast<uint8_t>(OddOneCourse::clampLevel(level) - 1);
    Result r{ms, s.bestMs[i], false};
    if (r.fastestMs == 0 || ms < r.fastestMs) {
        s.bestMs[i] = ms;
        r.newBest = true;
    }
    return r;
}

/* A bar's length for `ms` when the longer of the times shown fills `full`.
 * Never shorter than `least`, so a quick answer still has a bar to see. */
inline int16_t barWidth(uint16_t ms, uint16_t longestMs, int16_t full, int16_t least) {
    if (longestMs == 0 || ms >= longestMs) return full;
    const int32_t w = static_cast<int32_t>(full) * ms / longestMs;
    return w < least ? least : static_cast<int16_t>(w);
}

/* A time as the chart shows it: tenths of a second, rounded, never 0. */
inline uint16_t tenthsOf(uint16_t ms) {
    const uint16_t t = static_cast<uint16_t>((static_cast<uint32_t>(ms) + 50u) / 100u);
    return t == 0 ? 1 : t;
}

/* "1.2 s" from tenths. A translation may write the point and the unit its
 * own way ("1,2 s"). */
inline void secondsFromTenths(uint32_t tenths, char* out, size_t cap, Lang::Words tr = Lang::asIs) {
    std::snprintf(out, cap, tr("%lu.%lu s"), static_cast<unsigned long>(tenths / 10u),
                  static_cast<unsigned long>(tenths % 10u));
}

/* "1.2 s": seconds to a tenth, rounded, never "0.0 s". */
inline void seconds(uint16_t ms, char* out, size_t cap, Lang::Words tr = Lang::asIs) {
    secondsFromTenths(tenthsOf(ms), out, cap, tr);
}

/* The distance between this answer and the fastest, in the tenths the two
 * bars are labelled with, so the three numbers on the chart always agree:
 * above 0 is behind the fastest, below 0 ahead of it, 0 level with it. */
inline int16_t gapTenths(const Result& r) {
    return static_cast<int16_t>(static_cast<int32_t>(tenthsOf(r.youMs)) - tenthsOf(r.fastestMs));
}

/* The chart's heading, and whether it is good news. With no fastest yet it
 * is the first; otherwise it says how far off, or ahead of, the fastest
 * this answer was -- the number to beat next time. */
inline bool chartHeading(const Result& r, char* out, size_t cap, Lang::Words tr = Lang::asIs) {
    if (r.fastestMs == 0) {
        std::snprintf(out, cap, "%s", tr("New fastest!"));
        return true;
    }
    const int16_t gap = gapTenths(r);
    char amount[36];
    secondsFromTenths(static_cast<uint32_t>(gap < 0 ? -gap : gap), amount, sizeof(amount), tr);
    if (gap < 0) {
        std::snprintf(out, cap, tr("New fastest! %s faster"), amount);
        return true;
    }
    if (gap == 0) {
        std::snprintf(out, cap, "%s", r.newBest ? tr("New fastest, only just!") : tr("Same as your fastest!"));
        return r.newBest;
    }
    std::snprintf(out, cap, tr("%s behind your fastest"), amount);
    return false;
}

}  // namespace OddOneTimes
