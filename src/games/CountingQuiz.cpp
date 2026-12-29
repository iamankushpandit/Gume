// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#include "CountingQuiz.h"

#include <Arduino.h>

#include "ui/Ui.h"

using CountingCourse::Picture;
using CountingQuiz::Sizes;

namespace {
constexpr uint16_t DOT_COLORS[5] = {0xE8E4, 0x24BD, 0x05D1, 0xFEC0, 0xAA9F};

void dot(Ui::Renderer& tft, int16_t x, int16_t y, int16_t r, uint16_t colour) {
    tft.fillCircle(x, y, r, colour);
    tft.drawCircle(x, y, r, TFT_DARKGREY);
}

/* A frame of `cols` x `rows` slots: the first `filled` are dots, the rest
 * empty rings, so seven on a ten-frame is also three short of ten. Each five
 * is one colour. A row of `cols` may be wrapped every `wrap` slots into a
 * block of its own, with `blockGap` more below it before the next row. */
void drawFrame(Ui::Renderer& tft, int16_t cx, int16_t cy, uint8_t filled, uint8_t cols, uint8_t rows,
               uint8_t wrap, int16_t pitch, int16_t fiveGap, int16_t pitchY, int16_t blockGap,
               int16_t r) {
    const uint8_t lines = static_cast<uint8_t>(cols / wrap);
    const int16_t width = (wrap - 1) * pitch + (wrap > 5 ? fiveGap : 0);
    const int16_t height = (rows * lines - 1) * pitchY + (rows - 1) * blockGap;
    const int16_t x0 = cx - width / 2;
    const int16_t y0 = cy - height / 2;
    for (uint8_t i = 0; i < cols * rows; ++i) {
        const uint8_t row = i / cols;
        const uint8_t col = (i % cols) % wrap;
        const uint8_t line = static_cast<uint8_t>(row * lines + (i % cols) / wrap);
        const int16_t x = x0 + col * pitch + (col >= 5 ? fiveGap : 0);
        const int16_t y = y0 + line * pitchY + row * blockGap;
        if (i < filled) {
            dot(tft, x, y, r, DOT_COLORS[(i / 5) % 5]);
        } else {
            tft.drawCircle(x, y, r, Ui::outline());
        }
    }
}

void drawRow(Ui::Renderer& tft, const Sizes& l, int16_t cx, int16_t cy, uint8_t count) {
    const int16_t x0 = cx - (count - 1) * l.rowPitch / 2;
    for (uint8_t i = 0; i < count; ++i) {
        dot(tft, x0 + i * l.rowPitch, cy, l.rowR, DOT_COLORS[i % 5]);
    }
}

void drawScatter(Ui::Renderer& tft, const Sizes& l, int16_t cx, int16_t cy, uint32_t places) {
    constexpr uint8_t COLS = CountingCourse::SCATTER_COLS;
    constexpr uint8_t ROWS = CountingCourse::SCATTER_ROWS;
    const int16_t x0 = cx - ((COLS - 1) * l.scatterPitch + l.scatterStagger) / 2;
    const int16_t y0 = cy - (ROWS - 1) * l.scatterPitchY / 2;
    uint8_t drawn = 0;
    for (uint8_t cell = 0; cell < CountingCourse::SCATTER_CELLS; ++cell) {
        if ((places & (1UL << cell)) == 0) continue;
        const uint8_t row = cell / COLS;
        const int16_t x = x0 + (cell % COLS) * l.scatterPitch + (row % 2) * l.scatterStagger;
        dot(tft, x, y0 + row * l.scatterPitchY, l.scatterR, DOT_COLORS[drawn % 5]);
        ++drawn;
    }
}

void drawRods(Ui::Renderer& tft, const Sizes& l, int16_t cx, int16_t cy, uint8_t number) {
    constexpr int16_t ONES_COLS = 3;
    const uint8_t tens = number / 10;
    const uint8_t ones = number % 10;
    const uint8_t onesCols = ones < ONES_COLS ? ones : ONES_COLS;
    const int16_t rodH = l.rodH();
    int16_t width = (tens - 1) * l.rodPitch + l.rodW;
    if (ones > 0) width += l.onesGap + (onesCols - 1) * l.onesPitch + 2 * l.onesR;
    const int16_t x0 = cx - width / 2;
    const int16_t top = cy - rodH / 2;
    for (uint8_t t = 0; t < tens; ++t) {
        const int16_t x = x0 + t * l.rodPitch;
        /* An outline alone, never a fill and an outline of one rectangle:
         * that pair is what the d-pad selector takes for a control. */
        tft.drawRoundRect(x, top, l.rodW, rodH, 3, Ui::outline());
        for (uint8_t d = 0; d < 10; ++d) {
            tft.fillCircle(x + l.rodW / 2, top + 2 + l.rodDotPitch / 2 + d * l.rodDotPitch,
                           l.rodDotR, DOT_COLORS[1]);
        }
    }
    if (ones == 0) return;
    const uint8_t rows = (ones + ONES_COLS - 1) / ONES_COLS;
    const int16_t ox = x0 + (tens - 1) * l.rodPitch + l.rodW + l.onesGap + l.onesR;
    const int16_t oy = cy - (rows - 1) * l.onesPitch / 2;
    for (uint8_t i = 0; i < ones; ++i) {
        dot(tft, ox + (i % ONES_COLS) * l.onesPitch, oy + (i / ONES_COLS) * l.onesPitch, l.onesR,
            DOT_COLORS[0]);
    }
}

void drawGroups(Ui::Renderer& tft, const Sizes& l, int16_t cx, int16_t cy, uint8_t groups, uint8_t size) {
    if (size == 2) {
        /* Left-aligned in rows, as the fives are, where a row cannot hold ten. */
        const uint8_t cols = groups < l.pairsARow ? groups : l.pairsARow;
        const uint8_t rows = (groups + l.pairsARow - 1) / l.pairsARow;
        const int16_t x0 = cx - ((cols - 1) * l.pairPitch + l.pairW) / 2;
        const int16_t y0 = cy - ((rows - 1) * l.pairPitchY + l.pairH) / 2;
        for (uint8_t g = 0; g < groups; ++g) {
            const int16_t x = x0 + (g % l.pairsARow) * l.pairPitch;
            const int16_t y = y0 + (g / l.pairsARow) * l.pairPitchY;
            const int16_t mid = y + l.pairH / 2;
            tft.drawRoundRect(x, y, l.pairW, l.pairH, 4, Ui::outline());
            dot(tft, x + l.pairW / 2, mid - l.pairDotDY, l.pairDotR, DOT_COLORS[g % 5]);
            dot(tft, x + l.pairW / 2, mid + l.pairDotDY, l.pairDotR, DOT_COLORS[g % 5]);
        }
        return;
    }
    /* Fives, left-aligned in rows so seven fives read as five and two. */
    constexpr uint8_t FIVES_A_ROW = 5;
    static constexpr int8_t FACE[5][2] = {{-1, -1}, {1, -1}, {0, 0}, {-1, 1}, {1, 1}};
    const uint8_t cols = groups < FIVES_A_ROW ? groups : FIVES_A_ROW;
    const uint8_t rows = (groups + FIVES_A_ROW - 1) / FIVES_A_ROW;
    const int16_t x0 = cx - ((cols - 1) * l.fivePitchX + l.fiveBox) / 2;
    const int16_t y0 = cy - ((rows - 1) * l.fivePitchY + l.fiveBox) / 2;
    for (uint8_t g = 0; g < groups; ++g) {
        const int16_t x = x0 + (g % FIVES_A_ROW) * l.fivePitchX;
        const int16_t y = y0 + (g / FIVES_A_ROW) * l.fivePitchY;
        tft.drawRoundRect(x, y, l.fiveBox, l.fiveBox, 4, Ui::outline());
        for (uint8_t d = 0; d < 5; ++d) {
            dot(tft, x + l.fiveBox / 2 + FACE[d][0] * l.fiveDotD,
                y + l.fiveBox / 2 + FACE[d][1] * l.fiveDotD, l.fiveDotR, DOT_COLORS[g % 5]);
        }
    }
}

}   // namespace

void CountingQuiz::drawThings(Ui::Renderer& tft, const Sizes& l, int16_t cx, int16_t cy, Picture picture,
                              uint8_t shown, uint8_t groupSize, uint32_t places) {
    switch (picture) {
        case Picture::Row:
            drawRow(tft, l, cx, cy, shown);
            break;
        case Picture::Fives:
            drawFrame(tft, cx, cy, shown, CountingCourse::FIVES_PER_ROW, CountingCourse::FIVES_ROWS,
                      CountingCourse::FIVES_PER_ROW, l.framePitch, 0, l.framePitchY, 0, l.frameR);
            break;
        case Picture::Scatter:
            drawScatter(tft, l, cx, cy, places);
            break;
        case Picture::Tens:
            drawFrame(tft, cx, cy, shown, CountingCourse::TENS_PER_ROW, CountingCourse::TENS_ROWS,
                      l.tenWrap, l.tenPitch, l.tenFiveGap, l.tenPitchY, l.tenBlockGap, l.tenR);
            break;
        case Picture::Rods:
            drawRods(tft, l, cx, cy, shown);
            break;
        case Picture::Groups:
            drawGroups(tft, l, cx, cy, shown / groupSize, groupSize);
            break;
    }
}

void CountingQuiz::draw(Ui::Renderer& tft, const Quiz::Question& q, const Rect& box) {
    /* Everything Counting can show, in 208 by 40: the smaller of the two
     * strips Mix Bag gives a wide picture, one each way up. */
    static constexpr Sizes SMALL{8, 22,
                                 8, 24, 20,
                                 6, 28, 13, 8,
                                 8, 19, 8, 20, 10, 0,
                                 1, 3, 8, 12,
                                 5, 12, 10,
                                 14, 36, 20, 5, 9, 0, 10,
                                 19, 28, 20, 2, 5};
    drawThings(tft, SMALL, static_cast<int16_t>(box.x + box.w / 2), static_cast<int16_t>(box.y + box.h / 2),
               static_cast<Picture>(q.kind), static_cast<uint8_t>(q.a), static_cast<uint8_t>(q.b), q.places);
}
