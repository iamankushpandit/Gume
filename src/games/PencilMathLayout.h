// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#pragma once

#include "engine/Game.h"
#include "ui/Ui.h"

/* Where everything on the Pencil Math screen goes, as one function of the
 * canvas it has now -- 320x240 landscape or 240x320 portrait. Every draw and
 * every hit test asks layoutFor() with display().width()/height(), so the
 * device can be turned in the middle of a sum and the same sum is drawn the
 * other way up.
 *
 * Landscape: the squared paper on the left, the digit pad on the right in a
 * calculator's 3x4, the hint strip across the bottom. Portrait: the paper on
 * top, the strip under it, and the pad as two rows of five along the bottom,
 * where a thumb is. The header row -- the operation and level chip that goes
 * back to the choice of sum, the stars, Hint -- is the same in both. */
namespace PencilMathLayout {

struct Layout {
    bool tall;
    Rect chip;     // "Adding L3": back to the choice of sum
    Rect hint;     // Hint, or Show me on a taught level
    int16_t starsRight;   // the star count is right-aligned here
    Rect sheet;    // the area the paper is centred in
    Rect strip;    // the words
    int16_t keyX, keyY, keyW, keyH, keyGap;
    Rect pick;     // the area the four operations share on the choice screen
};

constexpr int16_t HEADER_Y = 32;
constexpr int16_t HEADER_H = 24;

constexpr Layout layoutFor(int16_t w, int16_t h) {
    return w > h
        ? Layout{false,
                 Rect{8, HEADER_Y, 120, HEADER_H},
                 Rect{static_cast<int16_t>(w - 8 - 66), HEADER_Y, 66, HEADER_H},
                 static_cast<int16_t>(w - 8 - 66 - 8),
                 Rect{8, 60, 180, 138},
                 Rect{8, 200, static_cast<int16_t>(w - 16), static_cast<int16_t>(h - 202)},
                 194, 60, 36, 31, 4,
                 Rect{8, 60, static_cast<int16_t>(w - 16), static_cast<int16_t>(h - 66)}}
        : Layout{true,
                 Rect{8, HEADER_Y, 120, HEADER_H},
                 Rect{static_cast<int16_t>(w - 8 - 66), HEADER_Y, 66, HEADER_H},
                 static_cast<int16_t>(w - 8 - 66 - 6),
                 Rect{8, 69, static_cast<int16_t>(w - 16), 139},
                 Rect{8, 210, static_cast<int16_t>(w - 16), 36},
                 8, 250, 41, 31, 4,
                 Rect{8, 60, static_cast<int16_t>(w - 16), static_cast<int16_t>(h - 66)}};
}

/* The pad: a calculator's 7 8 9 over 0 in landscape, 1-5 over 6-0 upright. */
constexpr Rect keyRect(const Layout& l, uint8_t digit) {
    return l.tall
        ? Rect{static_cast<int16_t>(l.keyX + ((digit + 9) % 10 % 5) * (l.keyW + l.keyGap)),
               static_cast<int16_t>(l.keyY + ((digit + 9) % 10 / 5) * (l.keyH + l.keyGap)),
               l.keyW, l.keyH}
        : digit == 0
            ? Rect{l.keyX, static_cast<int16_t>(l.keyY + 3 * (l.keyH + l.keyGap)),
                   static_cast<int16_t>(3 * l.keyW + 2 * l.keyGap), l.keyH}
            : Rect{static_cast<int16_t>(l.keyX + ((digit - 1) % 3) * (l.keyW + l.keyGap)),
                   static_cast<int16_t>(l.keyY + (2 - (digit - 1) / 3) * (l.keyH + l.keyGap)),
                   l.keyW, l.keyH};
}

/* One of the four operations on the choice screen: a column of four in
 * both orientations -- wide and short on its side, with the level beside the
 * name; narrower and taller upright, with the level under it. Two by two was
 * tried on its side and left too little width for "Take away" at font 4. */
constexpr Rect pickRect(const Layout& l, uint8_t index) {
    return Rect{l.pick.x, static_cast<int16_t>(l.pick.y + index * (l.pick.h / 4)), l.pick.w,
                static_cast<int16_t>(l.pick.h / 4 - 7)};
}

constexpr Layout LAND = layoutFor(GAME_CANVAS_WIDTH, GAME_CANVAS_HEIGHT);
constexpr Layout PORT = layoutFor(GAME_CANVAS_HEIGHT, GAME_CANVAS_WIDTH);

static_assert(LAND.chip.y >= TOP_BAR_HEIGHT && PORT.chip.y >= TOP_BAR_HEIGHT,
              "the header row runs under the top bar");
static_assert(LAND.chip.x + LAND.chip.w < LAND.starsRight - 30 &&
                  PORT.chip.x + PORT.chip.w < PORT.starsRight - 26,
              "no room for the stars between the chip and Hint");
static_assert(LAND.sheet.y >= HEADER_Y + HEADER_H + Ui::BUTTON_SHADOW_DY &&
                  PORT.sheet.y >= HEADER_Y + HEADER_H + Ui::BUTTON_SHADOW_DY,
              "the paper overlaps the header row's buttons");
static_assert(LAND.sheet.x + LAND.sheet.w < LAND.keyX, "the paper runs into the pad");
static_assert(LAND.strip.y >= LAND.sheet.y + LAND.sheet.h &&
                  LAND.strip.y >= LAND.keyY + 4 * (LAND.keyH + LAND.keyGap) - LAND.keyGap +
                                      Ui::BUTTON_SHADOW_DY,
              "the strip overlaps the paper or the pad");
static_assert(LAND.keyX + 3 * LAND.keyW + 2 * LAND.keyGap + Ui::BUTTON_SHADOW_DX <= GAME_CANVAS_WIDTH,
              "the pad runs off the side");
static_assert(LAND.strip.y + LAND.strip.h <= GAME_CANVAS_HEIGHT, "the strip runs off the bottom");
static_assert(PORT.strip.y >= PORT.sheet.y + PORT.sheet.h && PORT.keyY >= PORT.strip.y + PORT.strip.h,
              "portrait strips overlap");
static_assert(PORT.keyX + 5 * PORT.keyW + 4 * PORT.keyGap + Ui::BUTTON_SHADOW_DX <= GAME_CANVAS_HEIGHT,
              "the portrait pad runs off the side");
static_assert(PORT.keyY + 2 * PORT.keyH + PORT.keyGap + Ui::BUTTON_SHADOW_DY <= GAME_CANVAS_WIDTH,
              "the portrait pad runs off the bottom");
static_assert(LAND.keyW >= 28 && LAND.keyH >= 28 && PORT.keyW >= 28 && PORT.keyH >= 28,
              "a key is too small for a finger");
static_assert(LAND.strip.h >= 32 && PORT.strip.h >= 32, "the strip cannot hold two lines of font 2");
static_assert(LAND.strip.y + 40 <= GAME_CANVAS_HEIGHT && PORT.strip.y + 40 <= PORT.keyY,
              "two lines of Hindi, 20 rows each with their marks, do not fit under the strip's top");
static_assert(LAND.pick.h / 4 - 7 >= 32 && PORT.pick.h / 4 - 7 >= 50,
              "a choice is too short for its name, or upright for its two lines");

}  // namespace PencilMathLayout
