// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#pragma once

#include "CountingCourse.h"
#include "engine/QuizQuestion.h"

/* Counting's provider (engine/QuizQuestion.h), and the picture of things to count that its
 * own screen and Mix Bag both draw (CountingQuiz.cpp). */
namespace CountingQuiz {

/* How large each kind of picture is drawn. */
struct Sizes {
    /* Single dots: a row, a ten-frame and the scatter grid. */
    int16_t rowR, rowPitch;
    int16_t frameR, framePitch, framePitchY;
    int16_t scatterR, scatterPitch, scatterPitchY, scatterStagger;
    /* To twenty: rows of ten with a gap after the fifth, or each ten wrapped
     * as a five-by-two frame with a gap between the tens. */
    int16_t tenR, tenPitch, tenFiveGap, tenPitchY;
    uint8_t tenWrap;
    int16_t tenBlockGap;
    /* Rods: ten small dots in an outline, then the loose ones three to a row. */
    int16_t rodDotR, rodDotPitch, rodW, rodPitch;
    int16_t onesR, onesPitch, onesGap;
    /* Equal groups: pairs, and fives as dice faces, five a row. */
    int16_t pairW, pairH, pairPitch, pairDotR, pairDotDY, pairPitchY;
    uint8_t pairsARow;
    int16_t fiveBox, fivePitchX, fivePitchY, fiveDotR, fiveDotD;

    constexpr int16_t rodH() const { return static_cast<int16_t>(10 * rodDotPitch + 4); }
};

/* The things to count, centred on (cx, cy). */
void drawThings(Ui::Renderer& tft, const Sizes& l, int16_t cx, int16_t cy, CountingCourse::Picture picture,
                uint8_t shown, uint8_t groupSize, uint32_t places);

void draw(Ui::Renderer& tft, const Quiz::Question& q, const Rect& box);

inline bool make(uint8_t, uint8_t level, uint32_t s, Quiz::Question& q, const Quiz::Speech& say) {
    namespace CC = CountingCourse;
    CC::Question c;
    const uint16_t item = Quiz::pick(s, CC::poolSize(level));
    if (!CC::make(level, item, Quiz::stir(s), c)) return false;
    Quiz::put(q.text, say.tr(CC::askText(c.ask)));
    q.a = c.shown;
    q.b = c.groupSize;
    q.places = c.places;
    q.pictured = q.wide = true;
    q.kind = static_cast<uint8_t>(c.picture);
    return Quiz::numbers(c, q);
}

}   // namespace CountingQuiz
