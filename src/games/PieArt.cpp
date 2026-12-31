// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#include "PieArt.h"

#include <Arduino.h>

#include "FractionsQuiz.h"
#include "PercentQuiz.h"

namespace {
constexpr uint16_t PIE_EMPTY = 0x39EF;
constexpr uint16_t PIE_FILL = 0xFEC0;
constexpr uint16_t PIE_LINE = 0x0843;
constexpr uint16_t PERCENT_FILL = 0xFCA8;       // Ui::rgb(255, 202, 84) - golden/orange
constexpr uint16_t PERCENT_EMPTY = 0x39EF;      // similar to surface
constexpr uint16_t PERCENT_OUTLINE = 0x2478;    // Ui::rgb(36, 132, 204) - blue

int16_t radiusIn(const Rect& box) {
    return static_cast<int16_t>((box.w < box.h ? box.w : box.h) / 2 - PieArt::RIM - 1);
}
}   // namespace

void PieArt::slice(Ui::Renderer& tft, int16_t cx, int16_t cy, int16_t radius, float startAngle, float endAngle,
                   uint16_t color) {
    /* On the circle fillCircle() drew, whatever the panel's shape. */
    const float rx = tft.rimX(radius);
    const float ry = tft.rimY(radius);

    const float step = PI / 24.0f;
    float angle = startAngle;
    while (angle < endAngle) {
        const float next = min(endAngle, angle + step);
        const int16_t x1 = cx + static_cast<int16_t>(cosf(angle) * rx);
        const int16_t y1 = cy + static_cast<int16_t>(sinf(angle) * ry);
        const int16_t x2 = cx + static_cast<int16_t>(cosf(next) * rx);
        const int16_t y2 = cy + static_cast<int16_t>(sinf(next) * ry);
        tft.fillTriangle(cx, cy, x1, y1, x2, y2, color);
        angle = next;
    }
}

void PieArt::pie(Ui::Renderer& tft, int16_t cx, int16_t cy, int16_t radius, uint8_t n, uint8_t d, uint16_t rim) {
    tft.fillCircle(cx, cy, radius + 3, rim);
    tft.fillCircle(cx, cy, radius, PIE_EMPTY);
    for (uint8_t i = 0; i < n; ++i) {
        const float start = -PI / 2.0f + i * TWO_PI / d;
        const float end = -PI / 2.0f + (i + 1) * TWO_PI / d;
        slice(tft, cx, cy, radius, start, end, PIE_FILL);
    }
    tft.drawCircle(cx, cy, radius, PIE_LINE);
    for (uint8_t i = 0; i < d; ++i) {
        const float angle = -PI / 2.0f + i * TWO_PI / d;
        const int16_t x = cx + static_cast<int16_t>(cosf(angle) * tft.rimX(radius));
        const int16_t y = cy + static_cast<int16_t>(sinf(angle) * tft.rimY(radius));
        tft.drawLine(cx, cy, x, y, PIE_LINE);
    }
}

void PieArt::percent(Ui::Renderer& tft, int16_t cx, int16_t cy, int16_t radius, uint8_t percent, uint16_t rim) {
    tft.fillCircle(cx, cy, radius + 3, rim);
    tft.fillCircle(cx, cy, radius, PERCENT_EMPTY);

    if (percent > 0) {
        const float fillAngle = (percent / 100.0f) * TWO_PI;
        slice(tft, cx, cy, radius, -PI / 2.0f, -PI / 2.0f + fillAngle, PERCENT_FILL);
    }

    tft.drawCircle(cx, cy, radius, PERCENT_OUTLINE);

    for (uint8_t i = 0; i < 10; ++i) {
        const float angle = -PI / 2.0f + i * TWO_PI / 10.0f;
        const int16_t x = cx + static_cast<int16_t>(cosf(angle) * tft.rimX(radius));
        const int16_t y = cy + static_cast<int16_t>(sinf(angle) * tft.rimY(radius));
        tft.drawLine(cx, cy, x, y, Ui::rgb(100, 150, 200));
    }
}

void FractionsQuiz::draw(Ui::Renderer& tft, const Quiz::Question& q, const Rect& box) {
    PieArt::pie(tft, static_cast<int16_t>(box.x + box.w / 2), static_cast<int16_t>(box.y + box.h / 2), radiusIn(box),
                static_cast<uint8_t>(q.a), static_cast<uint8_t>(q.b), Ui::surface());
}

void PercentQuiz::draw(Ui::Renderer& tft, const Quiz::Question& q, const Rect& box) {
    PieArt::percent(tft, static_cast<int16_t>(box.x + box.w / 2), static_cast<int16_t>(box.y + box.h / 2),
                    radiusIn(box), static_cast<uint8_t>(q.a), Ui::surface());
}
