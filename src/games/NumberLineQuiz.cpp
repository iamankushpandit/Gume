// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#include "NumberLineQuiz.h"

#include <Arduino.h>

#include "ui/Ui.h"

namespace NLC = NumberLineCourse;

namespace {
uint16_t frogFill() { return Ui::rgb(80, 230, 80); }
uint16_t hopColour() { return Ui::rgb(255, 200, 0); }
constexpr uint16_t YELLOW = 0xFEC0;

int16_t numToX(const NumberLineQuiz::Sizes& l, const NLC::Question& q, int16_t n) {
    const int16_t span = static_cast<int16_t>(q.hi - q.lo);
    return static_cast<int16_t>(l.lineX0 + (static_cast<int32_t>(n - q.lo) * l.lineSpan) / span);
}

/* Where the frog stands after `step` hops of the question. */
int16_t positionAfter(const NLC::Question& q, uint8_t step) {
    if (q.viaTen) {
        if (step == 0) return q.start;
        if (step == 1) return 10;
        return q.landing();
    }
    const int16_t d = static_cast<int16_t>(q.hop * step);
    return static_cast<int16_t>(q.add ? q.start + d : q.start - d);
}
}   // namespace

uint8_t NumberLineQuiz::arcs(const NLC::Question& q) {
    if (q.ask == NLC::Ask::Nearest) return 0;
    return q.viaTen ? 2 : q.hops;
}

void NumberLineQuiz::drawLine(Ui::Renderer& tft, const Sizes& l, const NLC::Question& q, uint8_t step, bool solved,
                              uint16_t ground) {
    for (uint8_t i = 0; i < step; ++i) {
        Ui::drawHopArc(tft, numToX(l, q, positionAfter(q, i)),
                       numToX(l, q, positionAfter(q, i + 1)), l.lineY, l.arcH, hopColour());
    }

    const int16_t right = static_cast<int16_t>(l.lineX0 + l.lineSpan + 4);
    tft.drawLine(static_cast<int16_t>(l.lineX0 - 4), l.lineY, right, l.lineY, Ui::text());
    tft.drawLine(static_cast<int16_t>(right - 2), static_cast<int16_t>(l.lineY - 5), right, l.lineY,
                 Ui::text());
    tft.drawLine(static_cast<int16_t>(right - 2), static_cast<int16_t>(l.lineY + 5), right, l.lineY,
                 Ui::text());
    tft.setTextDatum(TC_DATUM);
    tft.setTextColor(Ui::text(), ground);
    uint8_t index = 0;
    for (int16_t v = q.lo; v <= q.hi; v = static_cast<int16_t>(v + q.tick), ++index) {
        const int16_t tx = numToX(l, q, v);
        const bool labelled = index % q.labelEvery == 0;
        tft.drawLine(tx, static_cast<int16_t>(l.lineY - (labelled ? 6 : 4)), tx,
                     static_cast<int16_t>(l.lineY + (labelled ? 6 : 4)), Ui::text());
        if (labelled) {
            char label[6];
            snprintf(label, sizeof(label), "%d", v);
            tft.drawString(label, tx, static_cast<int16_t>(l.lineY + 9), Ui::Type::Caption);
        }
    }

    /* How many hops: the mark to hop to is ringed. Nearest ten, once
     * answered: the ten it is nearest is ringed. */
    if (q.ask == NLC::Ask::Hops) {
        const int16_t rx = numToX(l, q, q.landing());
        tft.drawCircle(rx, l.lineY, 6, YELLOW);
        tft.drawCircle(rx, l.lineY, 7, YELLOW);
    } else if (q.ask == NLC::Ask::Nearest && solved) {
        const int16_t rx = numToX(l, q, q.answer);
        tft.drawCircle(rx, l.lineY, 6, Ui::success());
        tft.drawCircle(rx, l.lineY, 7, Ui::success());
    }

    const int16_t at = positionAfter(q, step);
    const int16_t dx = numToX(l, q, at);
    const int16_t fy = static_cast<int16_t>(l.lineY - l.frogDy);
    tft.fillCircle(dx, fy, l.frogR, frogFill());
    tft.drawCircle(dx, fy, l.frogR, Ui::text());
    tft.setTextColor(TFT_BLACK, frogFill());
    tft.setTextDatum(MC_DATUM);
    char label[6];
    snprintf(label, sizeof(label), "%d", at);
    tft.drawString(label, dx, fy, Ui::Type::Caption);
    tft.setTextDatum(TL_DATUM);
}

void NumberLineQuiz::draw(Ui::Renderer& tft, const Quiz::Question& q, const Rect& box) {
    NLC::Question c;
    if (!NLC::make(q.level, q.a, 0, c)) return;
    /* 40 rows: the frog's head to the foot of the labels. */
    const int16_t top = static_cast<int16_t>(box.y + (box.h - 40) / 2);
    const Sizes l{static_cast<int16_t>(top + 22), static_cast<int16_t>(box.x + 12), static_cast<int16_t>(box.w - 24),
                  16, 8, 13};
    /* The first level's frog has hopped already; from the second the hops are
     * the question. */
    drawLine(tft, l, c, c.watchFirst ? arcs(c) : 0, false, Ui::panel());
}
