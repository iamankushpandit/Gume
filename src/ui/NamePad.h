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

#include "ui/FocusMath.h"

/* Naming a console with a d-pad (issue 283): a page of ready-made names, and
 * a keyboard made for arrows. Where every control stands and what each key
 * types; pure, so test/host/name_pad_test.cpp walks it as the selector does.
 * NearbyNaming.cpp draws and presses it.
 *
 * THE KEYBOARD IS NOT ui/Keypad WITH FEWER ROWS. That one is laid out for a
 * finger, with a row of digits on top and Delete and OK at the foot, and a
 * name took a remote some forty presses. Here:
 *   - there are four rows, every one the full width, so a press past any edge
 *     comes in at the other side (Ui::setWrapStops(), FocusMath::wrapRound());
 *   - Delete and OK end the two rows of letters under the first, a press or
 *     two from any letter round the edge;
 *   - the digits take the top row's place on the key that says 123, and every
 *     other key stays where it is. */
namespace Ui {
namespace NamePad {

struct Box {
    int16_t x = 0, y = 0, w = 0, h = 0;
};

constexpr int16_t SIDE = 8;
constexpr int16_t FOOT = 6;
constexpr int16_t SLOP = 8;     // TOUCH_HIT_SLOP: how far off a press still counts

/* ------------------------------------------------------- the ready names */
constexpr uint8_t NAME_COLS = 3;
constexpr uint8_t NAME_ROWS = 4;
constexpr uint8_t NAME_CELLS = NAME_COLS * NAME_ROWS;

constexpr int16_t NAMES_TOP = 32;     // under the heading
constexpr int16_t NAME_GAP = 6;
constexpr int16_t NAME_H = 40;        // at most
constexpr int16_t FOOTER_H = 28;
constexpr int16_t CANCEL_W = 80;

inline int16_t footerY(int16_t h) { return static_cast<int16_t>(h - FOOTER_H - 8); }

inline Box nameCell(uint8_t i, int16_t w, int16_t h) {
    const int16_t cw = static_cast<int16_t>((w - 2 * SIDE - (NAME_COLS - 1) * NAME_GAP) / NAME_COLS);
    int16_t ch = static_cast<int16_t>(
        (footerY(h) - 8 - NAMES_TOP - (NAME_ROWS - 1) * NAME_GAP) / NAME_ROWS);
    if (ch > NAME_H) ch = NAME_H;
    return Box{static_cast<int16_t>(SIDE + (i % NAME_COLS) * (cw + NAME_GAP)),
               static_cast<int16_t>(NAMES_TOP + (i / NAME_COLS) * (ch + NAME_GAP)), cw, ch};
}
inline Box typeButton(int16_t w, int16_t h) {
    return Box{SIDE, footerY(h), static_cast<int16_t>(w - 2 * SIDE - NAME_GAP - CANCEL_W), FOOTER_H};
}
inline Box cancelButton(int16_t w, int16_t h) {
    return Box{static_cast<int16_t>(w - SIDE - CANCEL_W), footerY(h), CANCEL_W, FOOTER_H};
}

/* ---------------------------------------------------------- the keyboard */
constexpr uint8_t ROWS = 4;
constexpr uint8_t MAX_COLS = 10;
constexpr int16_t KEYS_TOP = 66;      // never above this: the name is over it
constexpr int16_t KEY_H = 44;         // at most

/* The keys that type nothing, as ui/Keypad spells the ones it has too. */
constexpr char BACKSPACE = '<';
constexpr char ACCEPT = '>';
constexpr char SHIFT = '^';
constexpr char DIGITS = '#';
constexpr char CANCEL = '!';

/* Which keys are up. The screen keeps it, as it keeps the name. */
struct Layer {
    bool lower = false;
    bool digits = false;
    bool same(const Layer& o) const { return lower == o.lower && digits == o.digits; }
};

inline uint8_t columns(uint8_t row) { return row < 2 ? 10 : row == 2 ? 9 : row == 3 ? 3 : 0; }

inline char keyAt(uint8_t row, uint8_t col, Layer layer) {
    if (col >= columns(row)) return 0;
    const char* const KEYS[ROWS] = {layer.digits ? "1234567890" : "QWERTYUIOP", "ASDFGHJKL<",
                                    "^ZXCVBNM>", "# !"};
    const char ch = KEYS[row][col];
    return layer.lower && ch >= 'A' && ch <= 'Z' ? static_cast<char>(ch - 'A' + 'a') : ch;
}

/* The widths are counted in halves of a letter key, twenty to a row. */
inline Box keyBox(uint8_t row, uint8_t col, int16_t w, int16_t h) {
    if (col >= columns(row)) return Box{};
    const int16_t gap = h > w ? 2 : 4;
    const int16_t down = static_cast<int16_t>(h > w ? gap + 2 : gap);
    const int16_t unit = static_cast<int16_t>((w - 2 * SIDE + gap) / 10);
    int16_t kh = static_cast<int16_t>((h - FOOT - KEYS_TOP - (ROWS - 1) * down) / ROWS);
    if (kh > KEY_H) kh = KEY_H;
    int16_t from = static_cast<int16_t>(2 * col), halves = 2;
    if (row == 2) {
        from = static_cast<int16_t>(col == 0 ? 0 : 2 * col + 1);
        halves = col == 0 || col == 8 ? 3 : 2;
    } else if (row == 3) {
        constexpr int16_t FROM[3] = {0, 4, 15}, HALVES[3] = {4, 11, 5};
        from = FROM[col];
        halves = HALVES[col];
    }
    const int16_t x0 = static_cast<int16_t>((w - (10 * unit - gap)) / 2);
    const int16_t x = static_cast<int16_t>(x0 + from * unit / 2);
    const int16_t right = static_cast<int16_t>(x0 + (from + halves) * unit / 2 - gap);
    const int16_t y = static_cast<int16_t>(h - FOOT - (ROWS - row) * kh - (ROWS - 1 - row) * down);
    return Box{x, y, static_cast<int16_t>(right - x), kh};
}

/* How far a press at (x, y) is from a box: 0 on it, -1 for out of reach. */
inline int16_t reach(const Box& b, int16_t x, int16_t y) {
    const int16_t dx = static_cast<int16_t>(x < b.x ? b.x - x : x >= b.x + b.w ? x - (b.x + b.w) + 1 : 0);
    const int16_t dy = static_cast<int16_t>(y < b.y ? b.y - y : y >= b.y + b.h ? y - (b.y + b.h) + 1 : 0);
    const int16_t far = dx > dy ? dx : dy;
    return far > SLOP ? static_cast<int16_t>(-1) : far;
}

/* The key under a press, or the nearest one within reach; 0 for none. The
 * nearest, not the first found: the keys are closer than the reach is wide. */
inline char hit(int16_t x, int16_t y, int16_t w, int16_t h, Layer layer) {
    char best = 0;
    int16_t least = SLOP + 1;
    for (uint8_t r = 0; r < ROWS; ++r) {
        for (uint8_t c = 0; c < columns(r); ++c) {
            const int16_t far = reach(keyBox(r, c, w, h), x, y);
            if (far >= 0 && far < least) {
                least = far;
                best = keyAt(r, c, layer);
            }
        }
    }
    return best;
}

inline FocusMath::Box stop(const Box& b) {
    FocusMath::Box s;
    s.x0 = b.x;
    s.y0 = b.y;
    s.x1 = static_cast<int16_t>(b.x + b.w - 1);
    s.y1 = static_cast<int16_t>(b.y + b.h - 1);
    return s;
}

}   // namespace NamePad
}   // namespace Ui
