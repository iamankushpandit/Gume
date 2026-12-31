// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#include "ColorMixQuiz.h"

#include <Arduino.h>

#include "ColourNames.h"
#include "ui/Ui.h"

void ColorMixQuiz::draw(Ui::Renderer& tft, const Quiz::Question& q, const Rect& box) {
    constexpr int16_t W = 58, LINE = 10, SIGN = 72;
    /* Upright there is height for a name on two lines, and less width for it
     * on one: "amarillo anaranjado" is wider than half that strip. */
    const uint8_t rows = box.h >= 60 ? 2 : 1;
    const int16_t h = static_cast<int16_t>(box.h - rows * LINE);
    const int16_t mid = static_cast<int16_t>(box.x + box.w / 2);
    const int16_t half = static_cast<int16_t>(box.w / 2 - 4);
    const uint8_t shown[2] = {static_cast<uint8_t>(q.a), static_cast<uint8_t>(q.b)};
    tft.setTextColor(Ui::text(), Ui::panel());
    tft.setTextDatum(MC_DATUM);
    for (uint8_t k = 0; k < 2; ++k) {
        const int16_t x = static_cast<int16_t>(k == 0 ? mid - SIGN / 2 - W : mid + SIGN / 2);
        tft.fillRoundRect(x, box.y, W, h, 6, ColorMixCourse::SWATCHES[shown[k]].fill);
        /* A pixel inside its fill, so it is not a stop for the selector. */
        tft.drawRoundRect(x + 1, box.y + 1, W - 2, h - 2, 5, Ui::outline());
        char lines[2][52];
        const uint8_t wrapped = Ui::wrapLines(tft, colourName(shown[k]), half, Ui::Type::Caption, lines, rows);
        for (uint8_t i = 0; i < wrapped && i < rows; ++i) {
            /* Under the middle of its swatch, or as near as keeps it whole. */
            const int16_t reach = static_cast<int16_t>((tft.textWidth(lines[i], Ui::Type::Caption) + 1) / 2);
            int16_t at = static_cast<int16_t>(x + W / 2);
            if (at - reach < box.x) at = static_cast<int16_t>(box.x + reach);
            if (at + reach > box.x + box.w) at = static_cast<int16_t>(box.x + box.w - reach);
            tft.drawString(lines[i], at, box.y + h + LINE / 2 + i * LINE, Ui::Type::Caption);
        }
    }
    tft.drawString(q.c ? "+ ? =" : "+", mid, box.y + h / 2, Ui::Type::Display);
    tft.setTextDatum(TL_DATUM);
}
