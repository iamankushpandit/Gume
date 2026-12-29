// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#pragma once

#include "FingersCourse.h"
#include "engine/QuizQuestion.h"

/* Fingers' provider (engine/QuizQuestion.h), and the hands its own screen and
 * Mix Bag both draw (FingersQuiz.cpp). */
namespace FingersQuiz {

/* Where the two hands stand and how large they are. */
struct Sizes {
    int16_t handX[2];               // each hand's first finger column, from the left
    int16_t palmTop[2];             // each hand's palm, under its fingers
    int16_t palmH;
    int16_t fingerW, fingerPitch;
    /* Finger lengths, thumb -> little. The middle finger is tallest, which
     * makes the hand read as a hand and separates the tips much further
     * apart than the old flat row of circles ever did. */
    int16_t len[5];
    int16_t stub;                   // a folded-down finger
    int16_t labelDy;                // the hand's name, down from its palm top; 0 for none

    constexpr int16_t tallest() const { return len[2]; }
    constexpr int16_t palmW() const { return static_cast<int16_t>(4 * fingerPitch + fingerW + 8); }
    /* What drawHand() clears above a palm before painting the fingers. */
    constexpr int16_t clearTop(uint8_t hand) const {
        return static_cast<int16_t>(palmTop[hand] - tallest() - 1);
    }
};

/** The left edge of course finger 0..9. */
int16_t fingerX(const Sizes& l, uint8_t idx);
/** One hand whole, over a strip cleared to `ground`. */
void drawHand(Ui::Renderer& tft, const Sizes& l, uint8_t hand, uint16_t raised, uint16_t ground);

/* a: the fingers that are up. */
void draw(Ui::Renderer& tft, const Quiz::Question& q, const Rect& box);

/* The questions answered with a number; showing a number with the hands is
 * its own screen's. */
inline bool make(uint8_t, uint8_t level, uint32_t s, Quiz::Question& q, const Quiz::Speech& say) {
    namespace FC = FingersCourse;
    FC::Question c;
    const uint16_t item = Quiz::pick(s, FC::poolSize(level));
    if (!FC::make(level, item, Quiz::stir(s), c) || FC::showsWithHands(c.ask)) return false;
    Quiz::put(q.text, c.ask == FC::Ask::HowManyDown ? say.tr("How many are down?")
                      : c.ask == FC::Ask::InAll     ? say.tr("How many in all?")
                                                    : say.tr("How many fingers?"));
    q.pictured = q.wide = true;
    q.a = c.raised;
    return Quiz::numbers(c, q);
}

}   // namespace FingersQuiz
