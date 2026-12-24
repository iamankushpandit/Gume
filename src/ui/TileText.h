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

#include "ui/Type.h"

/* Where a launcher tile's title and subtitle stand, from the top of the tile:
 * the arithmetic of LauncherApp::drawTileContents() and the question
 * LauncherApp::chooseStyles() asks of it, apart from any panel so that
 * test/host/tile_text_test.cpp can hold every panel and every language to it.
 * Pure: no Arduino, no Lang.
 *
 * A line is its font's cell and the room the language's letters take above
 * and below it (Lang::above() / Lang::below()). That room is zero in every
 * language but a tall one, Hindi, whose vowel signs stand over and under the
 * letters -- and whose line is painted, ground and all, over its whole height
 * (LangFont). So a tall line is as tall as it is painted, and a block of them
 * that is taller than its tile paints over the tile's frame.
 *
 * Every language whose letters are their cells is laid out exactly as it was
 * before this header: the numbers below give the same rows for it. */
namespace TileText {

/* The sizes a tile is written in, chosen as a PAIR: the subtitle one step of
 * the type scale under the title (src/ui/Type.h) -- Display over Text, or
 * Text over Caption -- and never the two alike. They used to be chosen apart,
 * each the largest that fitted, so a panel with room for Text subtitles but
 * not Display titles set both in Text: on the Tab A lying down a game's name
 * and its subtitle were one size, and upright they were two to one
 * (issue 193). One pair on every panel, both ways up, in every language. */
struct Sizes {
    uint8_t title;
    uint8_t sub;
};
constexpr Sizes PAIRS[] = {{Ui::Type::Display, Ui::Type::Text}, {Ui::Type::Text, Ui::Type::Caption}};
constexpr uint8_t PAIR_COUNT = sizeof(PAIRS) / sizeof(PAIRS[0]);

/* The largest pair of which both the title and the subtitle fit, as fits()
 * answers; the smallest is taken whether it fits or not, as it always was. */
template <typename Fits>
uint8_t choosePair(Fits&& fits) {
    for (uint8_t i = 0; i + 1 < PAIR_COUNT; ++i) {
        if (fits(PAIRS[i])) return i;
    }
    return static_cast<uint8_t>(PAIR_COUNT - 1);
}

struct Line {
    int16_t cell = 0;    // the font's own height, times its size
    int16_t above = 0;   // the language's room over the cell
    int16_t below = 0;   // and under it
    constexpr int16_t height() const { return static_cast<int16_t>(cell + above + below); }
};

/* A tile's outline and its bevel, at the top and at the bottom
 * (Ui::drawButton()): nothing of a line is painted on them. */
constexpr int16_t FRAME = 2;

/* Between the title and the subtitle in landscape. A tall language's lines
 * carry room of their own under the title and over the subtitle, which
 * counts towards it: the letters stand as far apart as English ones. */
constexpr int16_t GAP = 4;

constexpr int16_t gap(const Line& title, const Line& sub) {
    return GAP - title.below - sub.above > 0 ? static_cast<int16_t>(GAP - title.below - sub.above) : 0;
}

/* From one subtitle line to the next: two pixels a size between them, or
 * none where the language's own room is at least that. */
constexpr int16_t pitch(const Line& sub, uint8_t size) {
    return sub.above + sub.below > 0 ? sub.height()
                                     : static_cast<int16_t>(sub.height() + 2 * size);
}

/* The landscape block -- the title and `lines` subtitle lines, 0 to 2 -- and
 * whether it stands inside the frame of a tile `tileH` high. */
constexpr int16_t wideBlock(const Line& title, const Line& sub, uint8_t size, uint8_t lines) {
    return lines == 0 ? title.height()
                      : static_cast<int16_t>(title.height() + gap(title, sub) + sub.height() +
                                             (lines - 1) * pitch(sub, size));
}

/* How many subtitle lines a landscape tile holds: two, as it always was,
 * for a language whose letters are their cells; for a tall one, two if the
 * block of two stands inside the frame, else one if one does, else none and
 * the title stands alone. One answer for every tile of the launcher, because
 * chooseStyles() asks it once: a grid whose tiles were laid out two ways
 * would read as a fault.
 *
 * Only a tall language is held to the frame, because only its lines are
 * painted to their full height. A Latin cell has empty rows at its top and
 * its foot, and English's block of two, as tall as the 2.8-inch board's tile,
 * keeps its letters inside the frame; the PC build's fit log says so
 * (BRAINO_FIT_LOG, host/CLAUDE.md). */
constexpr bool painted(const Line& title, const Line& sub) {
    return title.above + title.below + sub.above + sub.below > 0;
}

constexpr uint8_t wideLines(const Line& title, const Line& sub, uint8_t size, int16_t tileH) {
    return !painted(title, sub)                                                 ? 2
         : wideBlock(title, sub, size, 2) <= static_cast<int16_t>(tileH - 2 * FRAME) ? 2
         : wideBlock(title, sub, size, 1) <= static_cast<int16_t>(tileH - 2 * FRAME) ? 1
                                                                                     : 0;
}

/* The rows a landscape tile's text is drawn at, as centres, from the tile's
 * top: the title, and the subtitle's first and second line. With one line
 * the subtitle is at `sub1`; with none, the title stands in the middle.
 * The block of two is laid out on every tile whose subtitle is one line, so
 * the title sits at one height across the grid. */
struct WideRows {
    int16_t title;
    int16_t sub1;
    int16_t sub2;
};

constexpr WideRows wideRows(const Line& title, const Line& sub, uint8_t size, uint8_t lines,
                            int16_t tileH) {
    /* A one-line subtitle in a block laid out for two sits in the middle of
     * the two; a block laid out for one has it where its line is. */
    return lines == 0
        ? WideRows{static_cast<int16_t>(tileH / 2), 0, 0}
        : WideRows{
              static_cast<int16_t>(tileH / 2 - wideBlock(title, sub, size, lines) / 2 + title.height() / 2),
              static_cast<int16_t>(tileH / 2 - wideBlock(title, sub, size, lines) / 2 + title.height() +
                                   gap(title, sub) + sub.height() / 2),
              static_cast<int16_t>(tileH / 2 - wideBlock(title, sub, size, lines) / 2 + title.height() +
                                   gap(title, sub) + sub.height() / 2 + pitch(sub, size))};
}

/* The rows an upright tile's text and icon are drawn at, as centres, on
 * the panel: the icon, the title and the subtitle's two lines. `top` is the
 * tile's own top row, because these are fractions of the tile and are
 * worked out exactly as drawTileContents() always worked them out. A tall
 * language moves its last line up off the frame and its icon up off the
 * title. Upright keeps its two lines in every language: its tile is two
 * and a half times as tall. */
struct UprightRows {
    int16_t icon;
    int16_t title;
    int16_t sub1;
    int16_t sub2;
};

inline UprightRows uprightRows(const Line& title, const Line& sub, uint8_t size, int16_t top,
                               int16_t tileH, int16_t iconHalf) {
    const bool tall = painted(title, sub);
    const int16_t subPitch = pitch(sub, size);
    int16_t subY = static_cast<int16_t>(top + tileH * 0.906f);
    if (tall) {
        // Its lowest signs stay two rows clear of the frame.
        const int16_t lowest = static_cast<int16_t>(top + tileH - 3 - sub.height() / 2);
        if (lowest < subY) subY = lowest;
    }
    int16_t titleY = static_cast<int16_t>(top + tileH * 0.708f - subPitch);
    if (tall) {
        // Nor does the title's room under it run into the subtitle's over it.
        const int16_t above = static_cast<int16_t>(subY - subPitch - sub.height() / 2 -
                                                   (title.height() - title.height() / 2));
        if (above < titleY) titleY = above;
    }
    /* The icon gives way to the title. Hindi's two lines of subtitle are six
     * pixels more a tile than anybody else's, and on a 240px panel that put
     * the title over the bottom of every icon. */
    int16_t iconY = static_cast<int16_t>(top + tileH * 0.3125f);
    if (tall) {
        const int16_t clear = static_cast<int16_t>(titleY - (title.height() + 1) / 2 - iconHalf);
        if (clear < iconY) iconY = clear;
        /* But not up onto the frame. Where the tile is a row short of
         * everything -- the PC build's Hindi on a 240px-wide panel -- the
         * icon's foot takes the room over the title's letters, which is
         * there for the signs over them, rather than the bevel. */
        const int16_t lowest = static_cast<int16_t>(top + FRAME + iconHalf);
        if (iconY < lowest) iconY = lowest;
    }
    return UprightRows{iconY, titleY, static_cast<int16_t>(subY - subPitch), subY};
}

}  // namespace TileText
