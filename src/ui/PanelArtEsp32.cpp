// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

/* The ESP32 boards' answer to PanelArt: the one-bit mask is the art here,
 * drawn one mask pixel to one panel pixel, so there is nothing better to
 * draw. */

#include "ui/PanelArt.h"

bool PanelArt::drawLogo(TFT_eSPI&, uint8_t, float, float, float, const uint8_t*, int16_t,
                        int16_t, int16_t, uint16_t) {
    return false;
}

bool PanelArt::drawLetters(TFT_eSPI&, const char*, float, float, float, uint16_t) {
    return false;   // the panel's fonts have no such signs; the mask is drawn
}

bool PanelArt::drawCapsules(TFT_eSPI&, const float*, uint16_t, uint16_t) {
    return false;   // the panel's pixels are the finest there are
}

bool PanelArt::drawArc(TFT_eSPI&, int16_t, int16_t, int16_t, int16_t, int16_t, uint16_t) {
    return false;
}

int16_t PanelArt::finePixels(TFT_eSPI&) { return 1; }

bool PanelArt::drawFineRow(TFT_eSPI&, int32_t, int32_t, const uint16_t*, uint16_t) { return false; }

bool PanelArt::drawPicture(TFT_eSPI&, uint8_t, float, float, float, float, float, uint16_t) {
    return false;   // the mask was drawn for these pixels
}

bool PanelArt::drawImage(Ui::Renderer&, const void*, int16_t, int16_t, int16_t, int16_t, uint16_t,
                         uint16_t) {
    return false;   // map-n-flag's picture was made for these pixels
}

bool PanelArt::drawsEveryLetter() { return false; }

bool PanelArt::zoomsText() { return false; }   // the fonts are bitmaps

void PanelArt::setTextZoom(TFT_eSPI&, uint16_t) {}
