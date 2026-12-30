// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#pragma once

#include <stdint.h>

/* The console's type scale: three sizes, each with a job, and nothing else.
 *
 * The owner looked at the console in 2026-12 and saw a clutter of text sizes:
 * a screen's words came in whatever font its author reached for, and help
 * sentences were set in the 8px font to make them fit. So every piece of
 * writing has one of three roles, named here, and a screen says which:
 *
 *   Display  26px (font 4)  the one headline on a screen, a score, a big
 *                           number or answer -- at most one or two a screen
 *   Text     16px (font 2)  everything that is read: questions, labels,
 *                           buttons, list rows, sentences of help
 *   Caption   8px (font 1)  a unit, a key, a tag beside a number, the small
 *                           print under a control -- never a sentence
 *
 * Three rules hold the scale together, and only the first is a machine's:
 *
 *  - A role, never a number. tools/check_type.py counts the literal font
 *    numbers a screen still passes, and the count may only fall.
 *  - Text never shrinks to Caption to fit. Wrap it; if it still does not
 *    fit, make the layout give it room; and only then say it in fewer
 *    words. Shrinking is how the console got its clutter.
 *  - No sentence in Caption. A sentence is something a young player reads,
 *    and 8px is for the eye that already knows what it is looking at.
 *
 * The sizes are the panel's bitmap fonts (TFT_eSPI's GLCD, font 2 and
 * font 4); a fourth would cost several KB of flash in every language, on a
 * budget that has almost none left. A platform that draws from a typeface
 * grows all three together with the panel (see Ui::ScaledRenderer). */
namespace Ui {
namespace Type {

constexpr uint8_t Display = 4;
constexpr uint8_t Text = 2;
constexpr uint8_t Caption = 1;

/* How tall a role's letters stand, in pixels at size 1: the font's cell. A
 * line pitch is this plus the gap the screen wants between lines. */
constexpr int16_t height(uint8_t role) {
    return role == Display ? 26 : role == Text ? 16 : 8;
}

/* Rows a Caption line needs clear over and under its cell: Hindi's vowel signs
 * as a tablet draws them, the tallest there is (tools/quiz_fit_test.py). */
constexpr int16_t CAPTION_OVER = 4;
constexpr int16_t CAPTION_UNDER = 5;

}  // namespace Type
}  // namespace Ui
