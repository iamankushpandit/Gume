// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#pragma once

#include "ui/Ui.h"

/* The signs that Ui.h's badges draw once they know the state: the signal is
 * read from the radio and the battery from the board, in Ui.cpp, and how that
 * looks is here. Everything that is only a drawing is declared in Ui.h. */

namespace Ui {

constexpr int16_t WIFI_W = 17;   // the fan's own shape: wider than the box, by its arcs
constexpr int16_t SD_W = 11;     // a card is taller than it is wide

/* `lit` 1 is the dot, and each one more an arc, to 4. Down is every part
 * unlit and the slash. Centred on (cx, cy). */
void drawWifiSign(Ui::Renderer& tft, int16_t cx, int16_t cy, bool up, uint8_t lit, uint16_t bg);

/* The SD card, its left top corner at (x, y): full for a card that is in,
 * an outline with the slash for an empty slot. */
void drawSdSign(Ui::Renderer& tft, int16_t x, int16_t y, bool card, uint16_t bg);

/* The whole badge in `ink`. The caller says when it is low, which is a shape
 * here, and passes the red. */
void drawBatterySign(Ui::Renderer& tft, int16_t cx, int16_t cy, int8_t percent, bool low,
                     bool charging, uint16_t ink, uint16_t bg);
int16_t batterySignWidth(Ui::Renderer& tft);

}   // namespace Ui
