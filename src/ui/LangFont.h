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

class TFT_eSPI;

/* Text the panel driver cannot draw by itself: accents, Cyrillic and
 * Devanagari, among the driver's own characters and to their metrics.
 *
 * TFT_eSPI's fonts 1, 2 and 4 hold ASCII and nothing else. The letters they
 * lack are small one-bit pictures made by tools/gen_lang.py at those three
 * sizes, and this puts the two together: the driver draws every ASCII
 * character exactly as it always did, the rest are drawn here, and width()
 * adds up the same advances draw() moves by -- so Ui::fitted(), wrapping and
 * centring are right for both.
 *
 * TftRenderer sends only text that is not plain ASCII here, so an English
 * screen never reaches this file. A platform whose driver draws every letter
 * from a real typeface (PanelArt::drawsEveryLetter()) does not either. */
namespace LangFont {

int16_t width(TFT_eSPI& tft, const char* text, uint8_t font, uint8_t size);

/** TFT_eSPI::drawString() for such text: the same datums, the same filled or
 *  clear background (clear when `fg` is `bg`). Returns the advance. */
int16_t draw(TFT_eSPI& tft, const char* text, int32_t x, int32_t y, uint8_t font,
             uint8_t size, uint8_t datum, uint16_t fg, uint16_t bg);

}  // namespace LangFont
