// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#pragma once

/* The launcher's A-Z rail, as arithmetic: which letters it shows, where each
 * one is drawn, which letter a finger is over, and which page that letter's
 * first app is on. Pure C++ with no Arduino and no drawing, so
 * test/host/letter_rail_test.cpp compiles it as it is.
 *
 * The rail shows only letters something starts with -- a phone's index shows
 * all twenty-six, but most of them would lead nowhere here, and every letter
 * left out is room for the rest to be big enough to hit. Letters run down one
 * column, or down as many as keep each at MIN_PITCH: the d-pad's selector
 * ignores a control under 12px, and a rail the keys cannot reach is a rail
 * half the consoles cannot use. Geometry::box() is what is drawn, and it is
 * never under SMALLEST_STOP either way; the pitch alone once promised that
 * while the box was drawn two less, and with 21 stops no key reached one. */

#include <stdint.h>

namespace LetterRail {

constexpr uint8_t MAX_LETTERS = 36;   // the longest alphabet (Russian, 33), '#' and SYSTEM
/* The last stop on the rail: the system apps -- About, Settings, Wi-Fi and
 * the rest -- filed together after the games, behind a gear rather than
 * among them, so the first tile anybody sees is a game. */
constexpr char SYSTEM = '*';
/* The stop above the letters: not a letter and not a page, the launcher's
 * search (engine/SearchScreen.h). It is first[] 0 like the letter after it,
 * so onPage() never lights it. */
constexpr char SEARCH = '?';
constexpr int16_t SMALLEST_STOP = 12;   // the selector's SMALLEST_CONTROL
constexpr int16_t MIN_PITCH = SMALLEST_STOP + 1;   // and a pixel of daylight
constexpr int16_t MAX_PITCH = 40;     // past this a rail of few letters is a ladder of gaps
constexpr uint8_t MAX_COLS = 4;       // MAX_LETTERS in the 144 rows of a 320x240 panel

/* One column's width, from the panel's short side so that it is the same
 * both ways up. */
constexpr int16_t columnWidth(int16_t shortSide) {
    return static_cast<int16_t>(shortSide / 18 < 15 ? 15 : shortSide / 18 > 28 ? 28 : shortSide / 18);
}

/* The letter a title is filed under: its first character, as a capital, or
 * '#' for anything that is not a letter. English's rule; a translation's
 * letter comes with its place in that language's order (Lang::sortRank()),
 * which is why the index below holds characters rather than bytes. */
inline char keyOf(const char* title) {
    if (title == nullptr || title[0] == '\0') return '#';
    char c = title[0];
    if (c >= 'a' && c <= 'z') c = static_cast<char>(c - 'a' + 'A');
    return (c >= 'A' && c <= 'Z') ? c : '#';
}

/* Titles in the order a reader expects: letters regardless of case, '#'
 * after Z. Negative, zero or positive, like strcmp. */
inline int compareTitles(const char* a, const char* b) {
    const char ka = keyOf(a);
    const char kb = keyOf(b);
    if (ka != kb) {
        if (ka == '#') return 1;
        if (kb == '#') return -1;
        return ka < kb ? -1 : 1;
    }
    for (;; ++a, ++b) {
        char ca = *a;
        char cb = *b;
        if (ca >= 'a' && ca <= 'z') ca = static_cast<char>(ca - 'a' + 'A');
        if (cb >= 'a' && cb <= 'z') cb = static_cast<char>(cb - 'a' + 'A');
        if (ca != cb) return ca < cb ? -1 : 1;
        if (ca == '\0') return 0;
    }
}

/* The letters there are, each with the position of the first app filed
 * under it. Built from keys already in order -- keyAt(i) is keyOf() the
 * title for a game and SYSTEM for a system app. */
struct Index {
    uint8_t count = 0;
    uint16_t letter[MAX_LETTERS] = {};
    uint8_t first[MAX_LETTERS] = {};

    template <typename KeyAt>
    void build(uint8_t total, KeyAt keyAt) {
        count = 0;
        for (uint8_t i = 0; i < total; ++i) {
            const uint16_t k = keyAt(i);
            if (count > 0 && letter[count - 1] == k) continue;
            if (count == MAX_LETTERS) break;
            letter[count] = k;
            first[count] = i;
            ++count;
        }
    }

    /* The page `slot`'s letter starts on. */
    uint8_t pageOf(uint8_t slot, uint8_t pageSize) const {
        return pageSize == 0 || slot >= count ? 0 : static_cast<uint8_t>(first[slot] / pageSize);
    }

    /* Whether any app on page `page` is filed under letter `slot`: those
     * letters are drawn lit, so the rail says where the grid is. */
    bool onPage(uint8_t slot, uint8_t page, uint8_t pageSize, uint8_t total) const {
        if (slot >= count || pageSize == 0) return false;
        const uint16_t from = first[slot];
        const uint16_t to = slot + 1 < count ? first[slot + 1] : total;   // one past the last
        const uint16_t pageFrom = static_cast<uint16_t>(page) * pageSize;
        const uint16_t pageTo = static_cast<uint16_t>(pageFrom + pageSize);
        return from < pageTo && to > pageFrom;
    }
};

/* Where the rail's letters go inside the box it is given. */
struct Geometry {
    int16_t x = 0, y = 0;       // the top-left of the first letter
    int16_t cellW = 0, cellH = 0;
    uint8_t cols = 0, rows = 0;
    uint8_t count = 0;

    /* `areaH` is the height to fill; `cellW` the width of one column. */
    static Geometry fit(int16_t areaX, int16_t areaY, int16_t areaH, int16_t cellW, uint8_t count) {
        Geometry g;
        g.x = areaX;
        g.cellW = cellW;
        g.count = count;
        if (count == 0 || areaH <= 0) return g;
        g.cols = 1;
        while (g.cols < MAX_COLS && areaH / ((count + g.cols - 1) / g.cols) < MIN_PITCH) ++g.cols;
        g.rows = static_cast<uint8_t>((count + g.cols - 1) / g.cols);
        int16_t pitch = static_cast<int16_t>(areaH / g.rows);
        if (pitch > MAX_PITCH) pitch = MAX_PITCH;
        g.cellH = pitch;
        /* Centred in the height it was given, so few letters sit in the middle
         * rather than bunched at the top. */
        g.y = static_cast<int16_t>(areaY + (areaH - pitch * g.rows) / 2);
        return g;
    }

    /* Columns needed for `count` letters in `areaH`: what the grid has to
     * leave room for before the rail is laid out. */
    static uint8_t colsFor(int16_t areaH, uint8_t count) {
        if (count == 0) return 0;
        uint8_t cols = 1;
        while (cols < MAX_COLS && areaH / ((count + cols - 1) / cols) < MIN_PITCH) ++cols;
        return cols;
    }

    int16_t width() const { return static_cast<int16_t>(cellW * cols); }
    int16_t height() const { return static_cast<int16_t>(cellH * rows); }

    /* A stop as it is drawn, and the font its letter is in. */
    struct Box {
        int16_t x, y, w, h;
        uint8_t font;
    };

    /* What is drawn in `slot`'s cell: two pixels less than the cell, or one
     * where two would take it under SMALLEST_STOP.
     *
     * A capital is 7 rows of font 1 and 10 of font 2, so it sits exactly in
     * the middle of a box only of the same parity: a row off it is half a
     * pixel high or low, which at three real pixels a logical one (a
     * television) reads as a letter sitting low. So a `letter`'s box gives up
     * its bottom row, or takes one of the gap's where giving one up would make
     * it too small. At the smallest pitch it can do neither and stays as it
     * is: the letter is half a pixel high, and the stop can be reached. The
     * bitmap fonts' capitals also leave a column or two blank at the right of
     * their advance, so for `bitmapText` the box is made odd across as well. */
    Box box(uint8_t slot, bool letter, bool bitmapText) const {
        int16_t cx, cy, cw, ch;
        cell(slot, cx, cy, cw, ch);
        Box b{static_cast<int16_t>(cx + 1), static_cast<int16_t>(cy + 1), inside(cw), inside(ch), 1};
        if (b.h >= 18 && b.w >= 14) b.font = 2;
        if (letter) {
            if ((b.h & 1) != (b.font == 1 ? 1 : 0)) b.h = evened(b.h, ch);
            if (bitmapText && b.font == 1 && (b.w & 1) == 0) b.w = evened(b.w, cw);
        }
        return b;
    }

    static int16_t inside(int16_t cell) {
        return static_cast<int16_t>(cell - 2 >= SMALLEST_STOP ? cell - 2 : cell - 1);
    }
    static int16_t evened(int16_t side, int16_t cell) {
        if (side - 1 >= SMALLEST_STOP) return static_cast<int16_t>(side - 1);
        return static_cast<int16_t>(side + 1 < cell ? side + 1 : side);
    }

    /* Letter `slot`'s cell, down the first column and then the next. */
    void cell(uint8_t slot, int16_t& cx, int16_t& cy, int16_t& w, int16_t& h) const {
        const uint8_t col = rows == 0 ? 0 : static_cast<uint8_t>(slot / rows);
        const uint8_t row = rows == 0 ? 0 : static_cast<uint8_t>(slot % rows);
        cx = static_cast<int16_t>(x + col * cellW);
        cy = static_cast<int16_t>(y + row * cellH);
        w = cellW;
        h = cellH;
    }

    /* The letter under (px, py), or -1. A finger above or below the rail
     * gets the first or the last letter of its column, so a scrub that runs
     * off the end keeps the end. Off to the side is not on the rail. */
    int letterAt(int16_t px, int16_t py, int16_t slop) const {
        if (count == 0 || rows == 0) return -1;
        if (px < x - slop || px >= x + width() + slop) return -1;
        if (py < y - slop - cellH || py >= y + height() + slop + cellH) return -1;
        int col = (px - x) / (cellW > 0 ? cellW : 1);
        if (col < 0) col = 0;
        if (col >= cols) col = cols - 1;
        int row = (py - y) / (cellH > 0 ? cellH : 1);
        if (py < y) row = 0;
        if (row >= rows) row = rows - 1;
        int slot = col * rows + row;
        if (slot >= count) slot = count - 1;
        return slot;
    }
};

}  // namespace LetterRail
