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
 * make line heights of 28, 46 and 58 of the tablet's pixels for Caption,
 * Text and Display, where all of the growth made 26, 51 and 83: a step of
 * 1 : 1.6 : 2 from the help to the answers instead of 1 : 2 : 3.25. The
 * owner chose it from a sheet of the five quizzes (card 131, 24 December
 * 2026). Caption grows a little more than the canvas, so a help line under
 * a question is read rather than peered at; Display a good deal less, so a
 * big answer is big and not shouting. Caption was 1.15 on that sheet; it
 * came down to 1.1 when the owner found Roman's help line close against
 * the question's box under it. */
namespace TypeZoomTablet {

constexpr uint16_t CAPTION = 1100;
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

}  // namespace TypeZoomTablet
