// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#include "Keypad.h"
#include "ui/Lang.h"

#include <string.h>

namespace Ui {
namespace Keypad {
namespace {

/* QWERTY, with a digit row above it and an action row below. The table is
 * the capitals; the small letters are the same keys with `lower` set, which
 * the caller holds (Shift is a key, the layer is the caller's). It was
 * capitals only, so a player could be named "admin" by the firmware and
 * never by a person.
 *
 * The action row is four keys wide rather than ten, and keyRect() lays it out
 * separately for that reason. */
const char* const KEYS[ROWS] = {
    "1234567890",
    "QWERTYUIOP",
    "ASDFGHJKL",
    "ZXCVBNM",
    "^ <>",
};

constexpr uint8_t ACTION_ROW = 4;
constexpr int16_t MARGIN = 8;

/* Portrait squeezes ten columns into 240px, so it gets the tighter gap: at 4px
 * the keys come out 18px wide, at 2px they are 20px. Two pixels of key is
 * worth more than two pixels of gap when the key is already the narrowest
 * target in the firmware. */
int16_t gapFor(bool tall) { return tall ? 2 : 4; }

int16_t keyWidth(int16_t screenW, bool tall) {
    const int16_t gap = gapFor(tall);
    return static_cast<int16_t>(
        (screenW - 2 * MARGIN - (MAX_COLS - 1) * gap) / MAX_COLS);
}

}   // namespace

uint8_t columns(uint8_t row) {
    if (row >= ROWS) {
        return 0;
    }
    return static_cast<uint8_t>(strlen(KEYS[row]));
}

static char letterIn(char ch, bool lower) {
    return lower && ch >= 'A' && ch <= 'Z' ? static_cast<char>(ch - 'A' + 'a') : ch;
}

char fromTyped(char typed) {
    if ((typed >= 'a' && typed <= 'z') || (typed >= 'A' && typed <= 'Z') || (typed >= '0' && typed <= '9') || typed == ' ') {
        return typed;
    }
    if (typed == '\b') return BACKSPACE;
    if (typed == '\n') return ACCEPT;
    return 0;
}

char keyAt(uint8_t row, uint8_t col, bool lower) {
    if (row >= ROWS || col >= columns(row)) {
        return 0;
    }
    return letterIn(KEYS[row][col], lower);
}

int16_t height(int16_t screenW, int16_t screenH) {
    const bool tall = screenH > screenW;
    const int16_t keyH = tall ? 36 : 26;
    const int16_t pitch = tall ? 40 : 29;
    return static_cast<int16_t>((ROWS - 1) * pitch + keyH);
}

int16_t topY(int16_t screenW, int16_t screenH, int16_t bottomReserve) {
    return static_cast<int16_t>(screenH - bottomReserve - height(screenW, screenH));
}

Rect keyRect(uint8_t row, uint8_t col, int16_t screenW, int16_t screenH,
             int16_t bottomReserve) {
    if (row >= ROWS || col >= columns(row)) {
        return Rect{};
    }
    const bool tall = screenH > screenW;
    const int16_t gap = gapFor(tall);
    const int16_t keyW = keyWidth(screenW, tall);
    const int16_t keyH = tall ? 36 : 26;
    const int16_t pitch = tall ? 40 : 29;
    const int16_t y = static_cast<int16_t>(
        topY(screenW, screenH, bottomReserve) + row * pitch);

    if (row == ACTION_ROW) {
        /* Shift, space, DEL and OK share the full width: space takes four
         * columns because it is pressed most and is the easiest key to miss,
         * the other three take two each. Laid out from the same margin and
         * gap as the rows above so the block lines up with them. */
        const int16_t unit = static_cast<int16_t>(keyW + gap);
        const int16_t spaceW = static_cast<int16_t>(4 * unit - gap);
        const int16_t smallW = static_cast<int16_t>(2 * unit - gap);
        const int16_t x0 = static_cast<int16_t>((screenW - (10 * unit - gap)) / 2);
        switch (col) {
            case 0: return Rect{x0, y, smallW, keyH};
            case 1: return Rect{static_cast<int16_t>(x0 + 2 * unit), y, spaceW, keyH};
            case 2: return Rect{static_cast<int16_t>(x0 + 6 * unit), y, smallW, keyH};
            default: return Rect{static_cast<int16_t>(x0 + 8 * unit), y, smallW, keyH};
        }
    }

    /* Short rows are centred, which is what makes this read as QWERTY rather
     * than as a table with holes on the right. */
    const int16_t count = static_cast<int16_t>(columns(row));
    const int16_t rowW = static_cast<int16_t>(count * keyW + (count - 1) * gap);
    const int16_t x0 = static_cast<int16_t>((screenW - rowW) / 2);
    return Rect{static_cast<int16_t>(x0 + col * (keyW + gap)), y, keyW, keyH};
}

char hit(int16_t x, int16_t y, int16_t screenW, int16_t screenH,
         int16_t bottomReserve, bool lower) {
    for (uint8_t r = 0; r < ROWS; ++r) {
        for (uint8_t c = 0; c < columns(r); ++c) {
            if (keyRect(r, c, screenW, screenH, bottomReserve)
                    .contains(x, y, TOUCH_HIT_SLOP)) {
                return letterIn(KEYS[r][c], lower);
            }
        }
    }
    return 0;
}

void draw(Renderer& tft, int16_t screenW, int16_t screenH,
          int16_t bottomReserve, bool lower) {
    /* Font 2 on the letters, font 1 on the action words: "SPACE" at font 2
     * does not fit the space bar in portrait, and a label clipped mid-word is
     * worse than a smaller one. */
    for (uint8_t r = 0; r < ROWS; ++r) {
        for (uint8_t c = 0; c < columns(r); ++c) {
            const char ch = letterIn(KEYS[r][c], lower);
            char keyLabel[2] = {ch, 0};
            const char* label = keyLabel;
            uint16_t fill = Ui::panel();
            uint8_t font = 2;
            if (ch == BACKSPACE) { label = Lang::tr("DEL");   fill = Ui::stopFill(); font = 1; }
            if (ch == ACCEPT)    { label = Lang::tr("OK");    fill = Ui::goFill(); font = 1; }
            if (ch == SPACE)     { label = Lang::tr("SPACE"); font = 1; }
            if (ch == SHIFT)     { label = lower ? "ABC" : "abc"; font = 1; }
            Ui::drawButton(tft, keyRect(r, c, screenW, screenH, bottomReserve), label,
                           fill, Ui::outline(), Ui::inkFor(fill), false, font);
        }
    }
}

}   // namespace Keypad
}   // namespace Ui
