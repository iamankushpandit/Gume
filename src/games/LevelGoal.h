// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#pragma once

#include "engine/Course.h"

#include <stddef.h>
#include <stdint.h>

namespace Ui {
class Renderer;
}
struct Rect;

/* HOW FAR THE NEXT LEVEL IS, the same on every quiz with a ladder.
 *
 * A row of dots beside the level: one for each step Course::Ladder takes to
 * move up, full for each one in hand. A right answer fills one and a miss
 * empties two, because that is what the ladder does; under zero they are all
 * empty, and that a level can also go down is not said before it happens. A
 * full dot is a disc and an empty one a ring, so the row does not rest on
 * colour. At the highest level there is nothing to climb to, and the row's
 * place says "Top level".
 *
 * The same thing in words is "3 more to Level 2" (words()), where a screen
 * has room for the whole of it in every language.
 *
 * Each screen keeps one of these beside its ladder and calls draw() on every
 * pass; it paints only the dots that changed. forget() after anything has
 * cleared the row -- a full repaint, or a header wiped under it. */
class LevelGoal {
public:
    static constexpr uint8_t DOTS = Course::Ladder::UP_AT;
    static constexpr int16_t DOT_R = 3;
    static constexpr int16_t DOT_STEP = 9;
    static constexpr int16_t DOT_D = 2 * DOT_R + 1;
    static constexpr int16_t ROW_W = (DOTS - 1) * DOT_STEP + DOT_D;

    /** Full dots. `justUp` while the answer that moved the level up is still
     * on show: the row is full then, and starts again with the next question. */
    static uint8_t full(const Course::Ladder& ladder, bool justUp) {
        if (justUp) return DOTS;
        return ladder.meter() > 0 ? static_cast<uint8_t>(ladder.meter()) : 0;
    }

    /** Right answers still to give. More than DOTS after misses. */
    static uint8_t toGo(const Course::Ladder& ladder) {
        return static_cast<uint8_t>(Course::Ladder::UP_AT - ladder.meter());
    }

    /** "3 more to Level 2". False, and nothing written, at the highest level. */
    static bool words(const Course::Ladder& ladder, char* out, size_t size);

    /** The row itself, its first dot's left edge at x. */
    static void drawDots(Ui::Renderer& tft, int16_t x, int16_t cy, uint8_t fullDots);

    void forget() { drawn_ = NOT_DRAWN; }

    /** In `room`, from its left edge and in the middle of its height. */
    void draw(Ui::Renderer& tft, const Course::Ladder& ladder, bool justUp, const Rect& room);

private:
    static constexpr uint8_t NOT_DRAWN = 0xFF;
    static constexpr uint8_t TOP = 0xFE;
    uint8_t drawn_ = NOT_DRAWN;
};
