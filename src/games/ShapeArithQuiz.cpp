// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#include "ShapeArithQuiz.h"

#include <Arduino.h>

#include "ui/Ui.h"

using ShapeArithCourse::Op;

void ShapeArithQuiz::drawShape(Ui::Renderer& tft, uint8_t shape, int16_t cx, int16_t cy, int16_t r, uint16_t color,
                               bool filled) {
    switch (shape % 4) {
        case 0:
            if (filled) tft.fillCircle(cx, cy, r, color);
            tft.drawCircle(cx, cy, r, filled ? TFT_DARKGREY : color);
            break;
        case 1:
            if (filled) tft.fillRoundRect(cx - r, cy - r, 2 * r, 2 * r, 3, color);
            tft.drawRoundRect(cx - r, cy - r, 2 * r, 2 * r, 3, filled ? TFT_DARKGREY : color);
            break;
        case 2:
            Ui::drawTriangleShape(tft, cx, cy, r + 1, color, filled);
            break;
        default:
            Ui::drawStarShape(tft, cx, cy, r, color, filled);
            break;
    }
}

/* Every place in rows of ten with a gap after the fifth: what there was in
 * the first colour; then what comes, in the second; what goes, crossed out;
 * or what is missing, empty. */
void ShapeArithQuiz::draw(Ui::Renderer& tft, const Quiz::Question& q, const Rect& box) {
    constexpr int16_t R = 7, PITCH = 19, FIVE_GAP = 7, ROW = 20;
    const Op op = static_cast<Op>(q.kind);
    const uint8_t total = static_cast<uint8_t>(op == Op::Add ? q.a + q.b : op == Op::TakeAway ? q.a : q.b);
    const uint8_t cols = total < 10 ? total : 10;
    const uint8_t rows = static_cast<uint8_t>((total + 9) / 10);
    const int16_t width = static_cast<int16_t>((cols - 1) * PITCH + (cols > 5 ? FIVE_GAP : 0));
    const int16_t x0 = static_cast<int16_t>(box.x + (box.w - width) / 2);
    const int16_t y0 = static_cast<int16_t>(box.y + box.h / 2 - (rows - 1) * ROW / 2);
    for (uint8_t i = 0; i < total; ++i) {
        const uint8_t col = static_cast<uint8_t>(i % 10);
        const int16_t cx = static_cast<int16_t>(x0 + col * PITCH + (col >= 5 ? FIVE_GAP : 0));
        const int16_t cy = static_cast<int16_t>(y0 + (i / 10) * ROW);
        const uint8_t shape = static_cast<uint8_t>(q.c);
        if (op == Op::Add) {
            drawShape(tft, shape, cx, cy, R, i < q.a ? COL_FIRST : COL_SECOND, true);
        } else if (op == Op::MakeUp) {
            drawShape(tft, shape, cx, cy, R, i < q.a ? COL_FIRST : Ui::muted(), i < q.a);
        } else if (i < q.a - q.b) {
            drawShape(tft, shape, cx, cy, R, COL_FIRST, true);
        } else {
            drawShape(tft, shape, cx, cy, R, COL_REMOVED, false);
            for (int16_t k = 0; k < 2; ++k) tft.drawLine(cx - R + k, cy + R, cx + R - 1 + k, cy - R, COL_REMOVED);
        }
    }
}
