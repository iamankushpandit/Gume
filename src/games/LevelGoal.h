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

    /** "3 more to Level 2", where `width` holds the whole of it in Text. False
     * where it does not, and at the highest level: the screen says its shorter
     * line then, and never draws `out`. */
    static bool words(Ui::Renderer& tft, const Course::Ladder& ladder, int16_t width, char* out,
                      size_t size);

    /** The row itself, its first dot's left edge at x. */
    static void drawDots(Ui::Renderer& tft, int16_t x, int16_t cy, uint8_t fullDots);

    void forget() { drawn_ = NOT_DRAWN; }

    /** In `room`, from its left edge and in the middle of its height: the
     * dots that changed, or at the highest level "Top level" where it fits
     * whole and a full row where it does not. A room narrower than ROW_W gets
     * no dots -- a row cut short would say a shorter way. */
    void draw(Ui::Renderer& tft, const Course::Ladder& ladder, bool justUp, const Rect& room);

    /** The same from x `from` to `to`, on the row of Ui::Type::Text at rowY. */
    void between(Ui::Renderer& tft, const Course::Ladder& ladder, bool justUp, int16_t from,
                 int16_t to, int16_t rowY);

    /** The same on a row with "Level n" at levelX and `right` ending at
     * rightEdge, both in Ui::Type::Text: the dots stand between the two. */
    void beside(Ui::Renderer& tft, const Course::Ladder& ladder, bool justUp, int16_t levelX,
                uint8_t level, int16_t rightEdge, const char* right, int16_t rowY);

    /** The room for the dots right of a level that is a button. */
    static Rect besideButton(const Rect& button, int16_t rightEdge);

    /** The words centred in `room`, in `font` where they fit it whole, else
     * in Caption, else not at all. The caller has cleared the room. */
    static void line(Ui::Renderer& tft, const Course::Ladder& ladder, const Rect& room, uint8_t font);

    /** The words wrapped down a column, all of them or none -- "Level up!"
     * while the row is full. */
    static void column(Ui::Renderer& tft, const Course::Ladder& ladder, bool justUp, const Rect& room);

    /** The dots and the words together, centred in `room`: for a screen with
     * a line of its own to spare and no place beside the level. `banner`
     * stands in the words' place: a new level's name, over its first
     * question. */
    void row(Ui::Renderer& tft, const Course::Ladder& ladder, bool justUp, const Rect& room,
             const char* banner = nullptr);

private:
    /** The words, unmeasured: only for the calls here that measure them. */
    static bool say(const Course::Ladder& ladder, char* out, size_t size);

    static constexpr uint8_t NOT_DRAWN = 0xFF;
    static constexpr uint8_t TOP = 0xFE;
    uint8_t drawn_ = NOT_DRAWN;
};
