// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.


#pragma once

#include "BoardConfig.h"
#include "ui/Ui.h"

#include "MoneyCourse.h"

/* Money's layout: one per canvas, the coins' styles and the colours, shared
 * by MoneyGame.cpp (hit tests) and MoneyDraw.cpp (drawing). */
namespace MoneyLayout {
namespace MC = MoneyCourse;
constexpr uint16_t YELLOW = 0xFEC0;
constexpr uint16_t BLUE = 0x24BD;
constexpr uint16_t GREEN = 0x05D1;
constexpr uint16_t RED = 0xE8E4;

/* The picker: "Which money do you use?" and one button a currency -- two
 * columns of three in landscape, one column of six in portrait. */
constexpr int16_t PICK_TITLE_Y = 44;
inline Rect pickerRect(uint8_t index, int16_t w, int16_t h) {
    if (h > w) {
        return Rect{12, static_cast<int16_t>(60 + index * 42), static_cast<int16_t>(w - 24), 38};
    }
    return Rect{static_cast<int16_t>(12 + (index % 2) * 152), static_cast<int16_t>(62 + (index / 2) * 56),
                144, 48};
}
static_assert(60 + 5 * 42 + 38 + Ui::BUTTON_SHADOW_DY <= GAME_CANVAS_WIDTH, "six currencies fit portrait");
static_assert(62 + 2 * 56 + 48 + Ui::BUTTON_SHADOW_DY <= GAME_CANVAS_HEIGHT, "six currencies fit landscape");

/* The money in play, as a chip in the middle of the header: pressing it
 * brings the picker back. Between "Level 8" and "Streak 99" on the 240px
 * portrait canvas. */
constexpr int16_t CHIP_W = 64;
inline Rect chipRect(int16_t w) {
    return Rect{static_cast<int16_t>((w - CHIP_W) / 2), 33, CHIP_W, 20};
}
static_assert(8 + 56 + 6 < (GAME_CANVAS_HEIGHT - CHIP_W) / 2, "the chip clears Level in portrait");

/* Coins: a radius, how far apart they stand, and the font their value is
 * written in. */
struct CoinStyle {
    int16_t radius, pitch;
    bool centred;
    uint8_t font;
};

/* Two layouts, one per canvas (Game::playsInPortrait()). Landscape is the
 * one this screen always had, number for number. Portrait spends the turned
 * canvas's height on the coins: each pile in its own taller box, the coins
 * bigger and centred in it with their values in font 2 -- a pile to count
 * biggest of all, four across -- the tray of coins to build with bigger and
 * centred, and the answers taller, in font 4.
 * Every draw and every hit test asks layoutFor() with the canvas it has now,
 * so a device pivoted mid-round redraws the same round the other way up. */
struct Layout {
    int16_t lineY;                                  // the line under the header
    Rect totalBox;                                  // How much is this?
    int16_t totalRowPitch;
    CoinStyle totalCoins;
    int16_t optX, optTop, optW, optH, optCol, optRow;   // the four amounts
    uint8_t optFont;
    int16_t makeLineY;                              // Make: "Make 40c   Built 25c"
    uint8_t makeLineFont;
    int16_t builtY;                                 // ... "Built 25c" a line of its own; 0, not
    Rect makeBox;                                   // ... the coins built
    int16_t makeRowPitch;
    CoinStyle makeCoins;
    int16_t trayX, trayY, trayW, trayH, trayStep;   // ... the coins to build with
    bool trayCentred;
    CoinStyle trayCoins;
    Rect clear, done;
    Rect moreLeft, moreRight;                       // Which is worth more?
    int16_t moreRowPitch;
    CoinStyle moreCoins;
    Rect moreButtonLeft, moreButtonRight;
    uint8_t moreFont;
    Rect card;                                      // How much change?
    int16_t priceY, payY;
    uint8_t cardFont;
};

constexpr CoinStyle LAND_COINS = {12, 34, false, 1};

constexpr Layout layoutFor(int16_t w, int16_t h) {
    return h > w
        ? Layout{66,
                 Rect{12, 80, static_cast<int16_t>(w - 24), 116}, 48, CoinStyle{20, 48, true, 2},
                 12, 210, static_cast<int16_t>((w - 36) / 2), 44, static_cast<int16_t>((w - 36) / 2 + 12), 54,
                 4,
                 90, 4, 116,
                 Rect{12, 128, static_cast<int16_t>(w - 24), 94}, 31, CoinStyle{14, 36, true, 2},
                 0, 230, 42, 42, 46, true, CoinStyle{16, 0, false, 2},
                 Rect{12, 280, static_cast<int16_t>((w - 36) / 2), 34},
                 Rect{static_cast<int16_t>(w / 2 + 6), 280, static_cast<int16_t>((w - 36) / 2), 34},
                 Rect{12, 84, static_cast<int16_t>((w - 36) / 2), 140},
                 Rect{static_cast<int16_t>(w / 2 + 6), 84, static_cast<int16_t>((w - 36) / 2), 140},
                 34, CoinStyle{14, 34, true, 2},
                 Rect{12, 240, static_cast<int16_t>((w - 36) / 2), 52},
                 Rect{static_cast<int16_t>(w / 2 + 6), 240, static_cast<int16_t>((w - 36) / 2), 52},
                 4,
                 Rect{12, 84, static_cast<int16_t>(w - 24), 108}, 116, 160, 4}
        : Layout{62,
                 Rect{18, 78, 284, 70}, 30, LAND_COINS,
                 18, 160, 132, 30, 152, 36,
                 2,
                 75, 2, 0,
                 Rect{18, 84, 284, 54}, 25, LAND_COINS,
                 14, 146, 52, 34, 59, false, LAND_COINS,
                 Rect{36, 198, 96, 30}, Rect{188, 198, 96, 30},
                 Rect{14, 72, 140, 88}, Rect{166, 72, 140, 88}, 28, LAND_COINS,
                 Rect{32, 176, 110, 34}, Rect{178, 176, 110, 34},
                 2,
                 Rect{18, 72, 284, 80}, 99, 123, 2};
}

/* How many rows of `style` coins a box holds, and how many across. */
constexpr int16_t coinCols(const Rect& r, const CoinStyle& c) { return static_cast<int16_t>(r.w / c.pitch); }
constexpr int16_t coinRows(const Rect& r, int16_t rowPitch, const CoinStyle& c) {
    return static_cast<int16_t>((r.h - 2 * (c.radius + 2)) / rowPitch + 1);
}

inline constexpr Layout LAND = layoutFor(GAME_CANVAS_WIDTH, GAME_CANVAS_HEIGHT);
inline constexpr Layout PORT = layoutFor(GAME_CANVAS_HEIGHT, GAME_CANVAS_WIDTH);
/* Every pile fits its box in portrait -- a total of up to 8 coins, a pile to
 * compare of up to 9, the coins built up to MAX_BUILT -- so none is dropped,
 * and nothing leaves the canvas or reaches its neighbour. */
static_assert(coinCols(PORT.totalBox, PORT.totalCoins) * coinRows(PORT.totalBox, PORT.totalRowPitch, PORT.totalCoins) >= 8,
              "a total's coins would not all fit the portrait box");
static_assert(coinCols(PORT.moreLeft, PORT.moreCoins) * coinRows(PORT.moreLeft, PORT.moreRowPitch, PORT.moreCoins) >= 9,
              "a pile to compare would not fit the portrait box");
static_assert(coinCols(PORT.makeBox, PORT.makeCoins) * coinRows(PORT.makeBox, PORT.makeRowPitch, PORT.makeCoins) >=
                  MoneyCourse::MAX_BUILT,
              "the coins built would not fit the portrait box");
static_assert(PORT.totalBox.y + PORT.totalBox.h < PORT.optTop &&
                  PORT.card.y + PORT.card.h < PORT.optTop &&
                  PORT.optTop + PORT.optRow + PORT.optH + Ui::BUTTON_SHADOW_DY <= GAME_CANVAS_WIDTH,
              "the portrait amounts would reach the box above them, or leave the canvas");
static_assert(PORT.makeBox.y + PORT.makeBox.h < PORT.trayY &&
                  PORT.trayY + PORT.trayH + Ui::BUTTON_SHADOW_DY < PORT.clear.y &&
                  PORT.clear.y + PORT.clear.h + Ui::BUTTON_SHADOW_DY <= GAME_CANVAS_WIDTH,
              "the portrait Make screen is stacked over itself, or leaves the canvas");
static_assert(5 * PORT.trayStep - (PORT.trayStep - PORT.trayW) <= GAME_CANVAS_HEIGHT - 8 &&
                  2 * (PORT.trayCoins.radius + 2) <= PORT.trayW,
              "five coins to build with would not fit across the portrait canvas");
static_assert(PORT.moreLeft.y + PORT.moreLeft.h < PORT.moreButtonLeft.y &&
                  PORT.moreButtonLeft.y + PORT.moreButtonLeft.h + Ui::BUTTON_SHADOW_DY <= GAME_CANVAS_WIDTH,
              "the portrait Left and Right would reach the piles, or leave the canvas");
static_assert(PORT.makeLineY + 13 < PORT.builtY - 8 && PORT.builtY + 8 < PORT.makeBox.y,
              "the portrait Make and Built lines would touch each other or the box");
/* "Make $1.00", the widest target, is 129px of font 4. */
static_assert(129 <= GAME_CANVAS_HEIGHT - 16, "the portrait target would not fit at font 4");
static_assert(PORT.totalBox.y > PORT.lineY + 4 && PORT.makeLineY > PORT.lineY + 12 &&
                  PORT.moreLeft.y > PORT.lineY + 4 && PORT.card.y > PORT.lineY + 4,
              "the line under the header would touch what is below it");
/* The line is font 1, 6px a character; its longest, "Right amount - now with
 * fewer coins" and "The right pile is worth more - tap", are 35 and 34
 * characters: 210px of the 240 the portrait canvas has. An amount on a
 * button is held to 6 characters by MoneyCourse's test ("$1.95"), at most
 * 14px a character in font 4. */
static_assert(35 * 6 <= GAME_CANVAS_HEIGHT - 16, "the longest line does not fit the portrait canvas");
static_assert(6 * 14 <= PORT.optW - 12, "an amount would not fit its portrait button at font 4");
}   // namespace MoneyLayout
