// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#include "FingersQuiz.h"

#include <Arduino.h>

#include "ui/Ui.h"

using Lang::trc;

namespace {
constexpr uint16_t SKIN_UP   = 0xFDB6;   // warm skin tone, raised
constexpr uint16_t SKIN_DOWN = 0x9CD3;   // dimmed, folded down
constexpr uint16_t NAIL      = 0xFEDA;
}   // namespace

/* Course finger i: 0..4 the left hand from the thumb, 5..9 the right hand
 * from the thumb. The left thumb is drawn at the left end of its hand and
 * the right thumb at the right end of its, so the two hands mirror. */
int16_t FingersQuiz::fingerX(const Sizes& l, uint8_t idx) {
    if (idx < 5) return static_cast<int16_t>(l.handX[0] + idx * l.fingerPitch);
    return static_cast<int16_t>(l.handX[1] + (4 - (idx - 5)) * l.fingerPitch);
}

void FingersQuiz::drawHand(Ui::Renderer& tft, const Sizes& l, uint8_t hand, uint16_t raised, uint16_t ground) {
    const int16_t palmTop = l.palmTop[hand];
    const int16_t x0 = l.handX[hand];
    const int16_t palmX = static_cast<int16_t>(x0 - 4);
    const int16_t palmW = l.palmW();
    const int16_t palmH = static_cast<int16_t>(l.palmH + 6);
    tft.fillRect(palmX, l.clearTop(hand), palmW, static_cast<int16_t>(l.tallest() - 5), ground);
    tft.fillRoundRect(palmX, static_cast<int16_t>(palmTop - 6), palmW, palmH, 8, SKIN_UP);
    tft.drawRoundRect(palmX, static_cast<int16_t>(palmTop - 6), palmW, palmH, 8, Ui::outline());

    /* As round as Fingers' own, less on Mix Bag's thin ones. */
    const int16_t round = min<int16_t>(9, static_cast<int16_t>(l.fingerW / 2 - 1));
    const int16_t nail = min<int16_t>(3, static_cast<int16_t>((l.fingerW - 10) / 2));
    for (uint8_t d = 0; d < 5; ++d) {
        const uint8_t idx = static_cast<uint8_t>(hand * 5 + d);
        const bool up = ((raised >> idx) & 1U) != 0;
        const int16_t x = fingerX(l, idx);
        const int16_t top = static_cast<int16_t>(palmTop - (up ? l.len[d] : l.stub));
        const int16_t h = static_cast<int16_t>(palmTop + 4 - top);
        const uint16_t col = up ? SKIN_UP : SKIN_DOWN;
        tft.fillRoundRect(x, top, l.fingerW, h, round, col);
        tft.drawRoundRect(x, top, l.fingerW, h, round, Ui::outline());
        if (up) {
            // A nail on the tip reads as "up" at a glance.
            tft.fillRoundRect(static_cast<int16_t>(x + 5), static_cast<int16_t>(top + 5),
                              static_cast<int16_t>(l.fingerW - 10), 8, nail, NAIL);
        }
    }
    if (l.labelDy == 0) return;
    /* Labels sit ON the palms. Above the hands they collided with the middle
     * fingertip. */
    tft.setTextDatum(MC_DATUM);
    tft.setTextColor(Ui::rgb(150, 90, 88), SKIN_UP);
    tft.drawString(hand == 0 ? trc("a hand", "Left") : trc("a hand", "Right"),
                   static_cast<int16_t>(x0 + 2 * l.fingerPitch + l.fingerW / 2),
                   static_cast<int16_t>(palmTop + l.labelDy), Ui::Type::Text);
    tft.setTextDatum(TL_DATUM);
}

void FingersQuiz::draw(Ui::Renderer& tft, const Quiz::Question& q, const Rect& box) {
    /* The two hands side by side, 200 by 40, without their names. */
    const int16_t x = static_cast<int16_t>(box.x + (box.w - 200) / 2 + 4);
    const int16_t palm = static_cast<int16_t>(box.y + (box.h - 40) / 2 + 27);
    const Sizes l{{x, static_cast<int16_t>(x + 110)}, {palm, palm}, 13, 14, 17, {17, 23, 26, 23, 18}, 8, 0};
    for (uint8_t hand = 0; hand < 2; ++hand) drawHand(tft, l, hand, q.a, Ui::panel());
}
