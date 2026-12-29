// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#include "StateImageQuiz.h"

#include <Arduino.h>

#include "map_n_flag.h"
#include "ui/Ui.h"

namespace {

constexpr int16_t LONGEST = MNF_MAP_BOX;    // the side of the largest outline

/* An outline larger than its box, drawn smaller: a pixel of the small one is
 * ink where any of the artwork's pixels under it is, so a thin line never
 * breaks. Drawn as runs, a line each. The artwork is never resampled
 * anywhere else; Mix Bag has 78 pixels where the outlines are up to 96. */
void drawSmaller(Ui::Renderer& tft, const mnf_img_t& im, const Rect& box, uint16_t ink) {
    const int16_t most = static_cast<int16_t>(im.w > im.h ? im.w : im.h);
    if (most > LONGEST) return;
    const int16_t room = box.w < box.h ? box.w : box.h;
    const int16_t w = static_cast<int16_t>(static_cast<int32_t>(im.w) * room / most);
    const int16_t h = static_cast<int16_t>(static_cast<int32_t>(im.h) * room / most);
    const int16_t x0 = static_cast<int16_t>(box.x + (box.w - w) / 2);
    const int16_t y0 = static_cast<int16_t>(box.y + (box.h - h) / 2);
    uint16_t row[LONGEST];
    for (int16_t y = 0; y < h; ++y) {
        bool on[LONGEST] = {false};
        const int32_t last = (static_cast<int32_t>(y) + 1) * im.h / h;
        for (int32_t sy = static_cast<int32_t>(y) * im.h / h; sy < last; ++sy) {
            mnf_row_rgb565_tint(&im, static_cast<uint16_t>(sy), row, 0x0000, 0xFFFF);
            for (int16_t sx = 0; sx < static_cast<int16_t>(im.w); ++sx) {
                /* Half ink or more, read off the green. */
                if (((row[sx] >> 5) & 0x3F) >= 32) on[static_cast<int32_t>(sx) * w / im.w] = true;
            }
        }
        for (int16_t x = 0; x < w;) {
            if (!on[x]) {
                ++x;
                continue;
            }
            const int16_t from = x;
            while (x < w && on[x]) ++x;
            tft.drawFastHLine(x0 + from, y0 + y, x - from, ink);
        }
    }
}

}   // namespace

void StateImageQuiz::drawFlag(Ui::Renderer& tft, const Quiz::Question& q, const Rect& box) {
    /* Several are white on white at the edge, so a line goes round it. */
    const Rect flag{static_cast<int16_t>(box.x + (box.w - 80) / 2), static_cast<int16_t>(box.y + (box.h - 60) / 2), 80, 60};
    tft.drawRect(flag.x - 1, flag.y - 1, flag.w + 2, flag.h + 2, Ui::outline());
    Ui::drawCountryImageScaled(tft, mnf_state_flag(q.code), flag, Ui::panel(), 1);
}

void StateImageQuiz::drawMap(Ui::Renderer& tft, const Quiz::Question& q, const Rect& box) {
    const mnf_img_t* im = mnf_state_map(q.code);
    if (im == nullptr) return;
    const uint16_t ink = Ui::rgb(36, 132, 204);
    if (im->w <= box.w * tft.imageScaleX() && im->h <= box.h * tft.imageScaleY()) {
        Ui::drawCountryImageTinted(tft, im, box, Ui::panel(), ink);
    } else {
        drawSmaller(tft, *im, box, ink);
    }
}
