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

#include "ui/Type.h"

/* The Android tablets' answer to TypeZoom (src/ui/TypeZoom.h), in one place
 * so that the PC build's preview (BRAINO_TYPE_ZOOM=tablet) and the tablets
 * cannot come to differ.
 *
 * On the Galaxy Tab A (512x384, the game canvas stretched 1.6 times) these
 * make line heights of 26, 46 and 58 of the tablet's pixels for Caption,
 * Text and Display, where all of the growth made 26, 51 and 83: a step of
 * 1 : 1.8 : 2.2 from the help to the answers instead of 1 : 2 : 3.25. The
 * owner chose Text and Display from a sheet of the five quizzes (card 131,
 * 24 December 2026): Display a good deal less than the canvas, so a big
 * answer is big and not shouting.
 *
 * Caption takes all of it, and NO SHARE MAY BE ABOVE 1000. A game fits its
 * words in canvas units, and ScaledRenderer::textWidth() answers in canvas
 * units by dividing out the role's own zoom -- which is the canvas's
 * stretch only while the share is at most all of it. Caption was 1.1 of the
 * growth at first, and then a line fitted to its room was drawn a tenth
 * wider than it: Chess's lobby in French lost about 11 canvas pixels at
 * each edge, as did Roman's help and Vepoly's panel. Under 1000 a word is
 * drawn narrower than it was measured, which only leaves room. */
namespace TypeZoomTablet {

constexpr uint16_t CAPTION = 1000;
constexpr uint16_t TEXT = 900;
constexpr uint16_t DISPLAY = 700;

/* A grown word is placed as its grown cell, and a middle datum by its
 * capitals' middle, so it is centred in its button
 * (TypeZoom::placesGrownCell()). */
constexpr bool PLACES_GROWN_CELL = true;

constexpr uint16_t share(uint8_t role) {
    return role == Ui::Type::Caption ? CAPTION
         : role == Ui::Type::Text    ? TEXT
         : role == Ui::Type::Display ? DISPLAY
                                     : 1000;
}

static_assert(CAPTION <= 1000 && TEXT <= 1000 && DISPLAY <= 1000,
              "a share above 1000 draws a line wider than the game measured it");

}  // namespace TypeZoomTablet
