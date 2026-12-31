// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#include "TimeQuiz.h"

#include <Arduino.h>

#include "ui/Ui.h"

namespace {
constexpr uint16_t CLOCK_FACE = 0xF7BE;
constexpr uint16_t HAND = 0x0843;
constexpr uint16_t MINUTE_HAND = 0xE8E4;
}

void TimeQuiz::drawClock(Ui::Renderer& tft, int16_t cx, int16_t cy, int16_t radius, uint16_t shown,
                         bool minuteMarks) {
    /* Everything drawn against the face -- numerals, tick lengths, hands -- is
     * proportional to the radius and moves with it (32 and 22 at radius 43);
     * if you change one, change them all, or the hands leave the dial. */
    const int16_t numeralInset = static_cast<int16_t>(radius * 32 / 43);
    const int16_t hourHand = static_cast<int16_t>(radius * 22 / 43);
    const int16_t minuteHand = static_cast<int16_t>(radius * 32 / 43);

    tft.fillCircle(cx, cy, static_cast<int16_t>(radius + RIM), Ui::surface());
    tft.fillCircle(cx, cy, radius, CLOCK_FACE);
    tft.drawCircle(cx, cy, radius, Ui::outline());

    tft.setTextColor(HAND, CLOCK_FACE);
    tft.setTextDatum(MC_DATUM);
    tft.drawString("12", cx, cy - numeralInset, Ui::Type::Text);
    tft.drawString("3", cx + numeralInset, cy, Ui::Type::Text);
    tft.drawString("6", cx, cy + numeralInset, Ui::Type::Text);
    tft.drawString("9", cx - numeralInset, cy, Ui::Type::Text);

    for (uint8_t i = 0; i < 12; ++i) {
        const float angle = -PI / 2.0f + i * PI / 6.0f;
        const int16_t x1 = cx + static_cast<int16_t>(cosf(angle) * (radius - 8));
        const int16_t y1 = cy + static_cast<int16_t>(sinf(angle) * (radius - 8));
        const int16_t x2 = cx + static_cast<int16_t>(cosf(angle) * (radius - 3));
        const int16_t y2 = cy + static_cast<int16_t>(sinf(angle) * (radius - 3));
        tft.drawLine(x1, y1, x2, y2, HAND);
    }
    /* From "Any minute" on, the sixty minutes are marked round the rim:
     * counting on from a numeral needs something to count. Short, and
     * outside the numerals, so the face still reads at a glance. */
    if (minuteMarks) {
        for (uint8_t i = 0; i < 60; ++i) {
            if (i % 5 == 0) continue;
            const float angle = -PI / 2.0f + i * PI / 30.0f;
            tft.drawLine(cx + static_cast<int16_t>(cosf(angle) * (radius - 5)),
                         cy + static_cast<int16_t>(sinf(angle) * (radius - 5)),
                         cx + static_cast<int16_t>(cosf(angle) * (radius - 2)),
                         cy + static_cast<int16_t>(sinf(angle) * (radius - 2)), HAND);
        }
    }

    const uint8_t hour = shown / 60;
    const uint8_t minute = shown % 60;
    const float hourAngle = -PI / 2.0f + (hour + minute / 60.0f) * PI / 6.0f;
    const float minuteAngle = -PI / 2.0f + minute * PI / 30.0f;
    const int16_t hx = cx + static_cast<int16_t>(cosf(hourAngle) * hourHand);
    const int16_t hy = cy + static_cast<int16_t>(sinf(hourAngle) * hourHand);
    const int16_t mx = cx + static_cast<int16_t>(cosf(minuteAngle) * minuteHand);
    const int16_t my = cy + static_cast<int16_t>(sinf(minuteAngle) * minuteHand);
    /* The hour hand is two lines a pixel apart, which at 1:1 are one hand two
     * pixels wide. On a stretched canvas -- a tablet, the 4-inch board -- a
     * line stays one panel pixel thick while the pixel between the two grows,
     * so the hand was two thin lines with a gap down the middle. So it is
     * offered first as one round-ended stroke down the middle of those two
     * lines, which a stretched canvas draws in the panel's own pixels; at 1:1
     * nobody takes it and the lines are drawn as they always were. The
     * minute hand is one line, offered the same way so that it is as thin
     * beside the hour hand on a tablet as it is on a board. */
    const float hand[5] = {cx + 1.0f, cy + 0.5f, hx + 1.0f, hy + 0.5f, 1.0f};
    if (!tft.drawCapsulesArt(hand, 1, HAND)) {
        tft.drawLine(cx, cy, hx, hy, HAND);
        tft.drawLine(cx + 1, cy, hx + 1, hy, HAND);
    }
    const float minuteStroke[5] = {cx + 0.5f, cy + 0.5f, mx + 0.5f, my + 0.5f, 0.5f};
    if (!tft.drawCapsulesArt(minuteStroke, 1, MINUTE_HAND)) {
        tft.drawLine(cx, cy, mx, my, MINUTE_HAND);
    }
    tft.fillCircle(cx, cy, 4, HAND);
    tft.setTextDatum(TL_DATUM);
}

void TimeQuiz::draw(Ui::Renderer& tft, const Quiz::Question& q, const Rect& box) {
    const int16_t radius = static_cast<int16_t>(((box.w < box.h ? box.w : box.h) - 1) / 2 - RIM);
    drawClock(tft, static_cast<int16_t>(box.x + box.w / 2), static_cast<int16_t>(box.y + box.h / 2), radius, q.a,
              q.b != 0);
}
