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

#include "ui/Renderer.h"
#include "ui/Type.h"
#include "ui/Ui.h"

/* WHERE A PICTURE OF A CARD GAME'S SHOULD BE AND IS NOT: missing, damaged, or
 * no memory for it just now. The console fills the place itself, for every
 * game: the theme's ground and an outline, a small picture broken in two, and
 * the words under it where there is room for all of them. Never the picture
 * that stood there before, which a player would take for this one, and never
 * the half that came.
 *
 * Every pixel of the place is painted and none beside it, but by whatever the
 * renderer's viewport cuts off. */
namespace NoPicture {

struct Colours { uint16_t ground, edge, sign, words; };

constexpr uint8_t MOST_LINES = 3;
constexpr int32_t AIR = 4;         // between the outline and anything in it
constexpr int32_t LEAST_SIGN = 12, MOST_SIGN = 48;

/* How large the sign is, and whether the words go under it. `lines` of them,
 * each `lineH` tall and none wider than `widest`; 0 when they need more. */
struct Look { int32_t sign, signY; bool words; };

inline Look look(int32_t w, int32_t h, int32_t widest, int32_t lines, int32_t lineH) {
    const int32_t shorter = w < h ? w : h;
    int32_t sign = shorter / 2;
    if (sign > MOST_SIGN) sign = MOST_SIGN;
    const int32_t under = lines * lineH + AIR;
    if (lines > 0 && widest <= w - 2 * AIR) {
        int32_t beside = h - 2 * AIR - under;      // what is left for the sign
        if (beside > sign) beside = sign;
        if (beside >= LEAST_SIGN) return {beside, (h - beside - under) / 2, true};
    }
    if (sign < LEAST_SIGN) return {0, 0, false};   // a place too small for anything
    return {sign, (h - sign) / 2, false};
}

/* A picture torn from top to bottom: a hill in each half and the sun in the
 * right one, all taken out of a plate so that the tear is seen the whole way.
 * `s` by `s` at (x, y). */
inline void sign(Ui::Renderer& d, int32_t x, int32_t y, int32_t s, const Colours& c) {
    const int32_t line = s / 16 + 1, tall = s * 3 / 4, top = y + (s - tall) / 2;
    d.fillRect(x, top, s, tall, c.sign);
    const int32_t foot = top + tall - line - 1;
    d.fillTriangle(x + line, foot, x + s / 5, top + tall / 2, x + s * 3 / 8 - 1, foot, c.ground);
    d.fillTriangle(x + s * 5 / 8, foot, x + s * 4 / 5, top + tall * 3 / 5, x + s - 1 - line, foot, c.ground);
    const int32_t sun = s / 12 + 1;
    d.fillCircle(x + s * 3 / 4, top + tall / 4 + 1, sun, c.ground);
    /* The tear: down one way, back and down again, in the ground's colour. */
    const int32_t gap = s / 9 + 1, turn = s / 7 + 1;
    int32_t at = x + s / 2 - gap / 2 + turn / 2;
    for (int32_t row = 0; row < tall; ++row) {
        const int32_t third = row * 3 / tall;
        const int32_t in = (row * 3 - third * tall) * turn / tall;
        d.drawFastHLine((third & 1) ? at - turn + in : at - in, top + row, gap, c.ground);
    }
}

/* `lineH` and `over`: the language's own (Lang::lineHeight(), above()). */
inline void draw(Ui::Renderer& d, int32_t x, int32_t y, int32_t w, int32_t h, const char* words, int32_t lineH, int32_t over, const Colours& c) {
    d.fillRect(x, y, w, h, c.ground);
    if (w > 2 && h > 2) d.drawRect(x, y, w, h, c.edge);
    char lines[MOST_LINES][Ui::WRAP_LINE_MAX];
    d.setTextSize(1);
    const uint8_t need = Ui::wrapLines(d, words, static_cast<int16_t>(w > 2 * AIR ? w - 2 * AIR : 0), Ui::Type::Text, lines, MOST_LINES);
    int32_t widest = 0;
    for (uint8_t i = 0; i < need && need <= MOST_LINES; ++i) {
        const int32_t wide = d.textWidth(lines[i], Ui::Type::Text);
        if (wide > widest) widest = wide;
    }
    const Look l = look(w, h, widest, need <= MOST_LINES ? need : 0, lineH);
    if (l.sign) sign(d, x + (w - l.sign) / 2, y + l.signY, l.sign, c);
    if (!l.words) return;
    d.setTextDatum(TC_DATUM);
    d.setTextColor(c.words, c.ground, false);
    for (uint8_t i = 0; i < need; ++i) d.drawString(lines[i], x + w / 2, y + l.signY + l.sign + AIR + over + i * lineH, Ui::Type::Text);
    d.setTextDatum(TL_DATUM);
}

}  // namespace NoPicture
