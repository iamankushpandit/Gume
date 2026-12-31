// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#pragma once

#include "BoardConfig.h"
#include "ui/Lang.h"
#include "ui/Type.h"
#include "ui/Ui.h"

/* Mix Bag's rectangles, for both canvases (Game::playsInPortrait()). The
 * drawing and the hit tests read these and nothing else. */
namespace MixBagLayout {

struct Layout {
    int16_t w, h;
    Rect panel;                 // the question
    int16_t buttonX, buttonTop, buttonW, buttonH;
    uint8_t cols;
    int16_t colStep, rowStep;
};

constexpr int16_t HEADER_Y = 33;
constexpr int16_t HEADER_H = 19;

/* Landscape's answers are two columns as wide as the panel over them: GRE
 * Words' meanings need twenty-one small letters a line beside a mark. Portrait's are full-width rows, as Space's are, for its long answers. */
constexpr Layout layoutFor(int16_t w, int16_t h) {
    return h > w ? Layout{w, h, Rect{10, 54, static_cast<int16_t>(w - 20), 128},
                          12, 188, static_cast<int16_t>(w - 24), 28, 1, 0, 33}
                 : Layout{w, h, Rect{8, 54, static_cast<int16_t>(w - 16), 86},
                          8, 144, 149, 38, 2, 155, 46};
}
constexpr Rect answerRect(const Layout& l, uint8_t i) {
    return Rect{static_cast<int16_t>(l.buttonX + (i % l.cols) * l.colStep),
                static_cast<int16_t>(l.buttonTop + (i / l.cols) * l.rowStep), l.buttonW, l.buttonH};
}

/* What a tick or a cross takes at an answer's left, and where its middle is.
 * The label's own room (ButtonText::INSET) keeps the two apart. */
constexpr int16_t MARK_ROOM = 11;
constexpr int16_t MARK_X = 9;

/* Inside the panel: a picture, the words, and the note along the foot --
 * "Tap the answer", then what the answer was. Landscape puts a square picture
 * (or the quiz's icon) beside the words and a wide one in a strip under them;
 * portrait puts either above them, and leaves the icon out for room. */
enum class Look : uint8_t { Plain, Square, Wide };
constexpr int16_t NOTE_H = 22;      // two lines of Caption
constexpr int16_t ICON = 48;
constexpr int16_t STRIP_H = 40;
constexpr Rect pictureBox(const Layout& l, Look look) {
    return look == Look::Wide && l.cols != 1
               ? Rect{static_cast<int16_t>(l.panel.x + 6),
                      static_cast<int16_t>(l.panel.y + l.panel.h - NOTE_H - 3 - STRIP_H),
                      static_cast<int16_t>(l.panel.w - 12), STRIP_H}
           : l.cols == 1 ? Rect{static_cast<int16_t>(l.panel.x + 6), static_cast<int16_t>(l.panel.y + 4),
                              static_cast<int16_t>(l.panel.w - 12), 66}
                       : Rect{static_cast<int16_t>(l.panel.x + 5), static_cast<int16_t>(l.panel.y + 4), 90,
                              static_cast<int16_t>(l.panel.h - 8)};
}
constexpr Rect iconBox(const Layout& l) {
    return Rect{static_cast<int16_t>(l.panel.x + 8), static_cast<int16_t>(l.panel.y + 8), ICON, ICON};
}
constexpr Rect noteBox(const Layout& l, Look look) {
    const Rect picture = pictureBox(l, look);
    const int16_t left = static_cast<int16_t>(look == Look::Square && l.cols != 1 ? picture.x + picture.w + 3
                                                                       : l.panel.x + 6);
    return Rect{left, static_cast<int16_t>(l.panel.y + l.panel.h - NOTE_H - 3),
                static_cast<int16_t>(l.panel.x + l.panel.w - 6 - left), NOTE_H};
}
constexpr Rect textBox(const Layout& l, Look look) {
    const Rect note = noteBox(l, look);
    const Rect picture = pictureBox(l, look);
    if (look == Look::Wide && l.cols != 1) {
        return Rect{note.x, static_cast<int16_t>(l.panel.y + 3), note.w, static_cast<int16_t>(picture.y - l.panel.y - 4)};
    }
    const int16_t top = static_cast<int16_t>(look != Look::Plain && l.cols == 1 ? picture.y + picture.h + 1
                                                                               : l.panel.y + 4);
    const int16_t left = static_cast<int16_t>(look == Look::Plain && l.cols != 1 ? l.panel.x + 8 + ICON + 6 : note.x);
    return Rect{left, top, static_cast<int16_t>(note.x + note.w - left), static_cast<int16_t>(note.y - top)};
}

/* A note taller than its box, once an answer is given: an explanation of
 * three or four lines, or two of Hindi's. It takes the rows it needs from the
 * foot up and the question stands in what is over them; the quiz's icon gives
 * way first, because the header names the quiz too. */
inline int16_t notePitch() {
    const int16_t line = Lang::lineHeight(Ui::Type::Caption);
    return line > 10 ? line : 10;
}
constexpr int16_t noteTop(const Layout& l, Look look, uint8_t lines, int16_t pitch) {
    const Rect note = noteBox(l, look);
    return static_cast<int16_t>(note.y + note.h - lines * pitch);
}
constexpr bool noteGrows(const Layout& l, Look look, uint8_t lines, int16_t pitch) {
    return noteTop(l, look, lines, pitch) < noteBox(l, look).y;
}
constexpr bool iconStays(const Layout& l, Look look, int16_t top) {
    return look == Look::Plain && l.cols != 1 && top >= iconBox(l).y + iconBox(l).h;
}
constexpr Rect textOver(const Layout& l, Look look, int16_t top) {
    const Rect text = textBox(l, look);
    const Rect note = noteBox(l, look);
    const bool wide = look == Look::Plain && !iconStays(l, look, top);
    return Rect{wide ? note.x : text.x, text.y, wide ? note.w : text.w, static_cast<int16_t>(top - 1 - text.y)};
}

/* The choice of mode: two cards (Ui::ModeCard), side by side or one above
 * the other, each with a picture MODE_W by MODE_H. */
constexpr int16_t MODE_W = 74;
constexpr int16_t MODE_H = 66;
constexpr Rect modeRect(int16_t w, int16_t h, uint8_t i) {
    return h > w ? Rect{10, static_cast<int16_t>(68 + i * 114), static_cast<int16_t>(w - 20), 104}
                 : Rect{static_cast<int16_t>(14 + i * 150), 64, 142, 152};
}

/* The six dots to the next level: right of the quiz's name where the header
 * is wide, under it where the canvas is upright. */
constexpr int16_t DOTS_Y = HEADER_Y + 10;
constexpr int16_t DOTS_H = 9;

/* The foot of the graph and of the days: three buttons in a row. */
constexpr int16_t FOOT_H = 36;      // two lines of Text
constexpr Rect footRect(int16_t w, int16_t h, uint8_t i) {
    const int16_t bw = static_cast<int16_t>((w - 32) / 3);
    return Rect{static_cast<int16_t>(8 + i * (bw + 8)), static_cast<int16_t>(h - FOOT_H - 5), bw, FOOT_H};
}

/* The graph: a name, a cell for each question, and the two numbers. */
constexpr int16_t GRAPH_TOP = 66;
constexpr int16_t GRAPH_X = 106;
constexpr int16_t GRAPH_FIGURES = 62;
constexpr int16_t CELL_MAX = 28;
constexpr int16_t rowPitch(int16_t h, uint8_t rows) {
    const int16_t room = static_cast<int16_t>((h - FOOT_H - 9 - GRAPH_TOP) / (rows ? rows : 1));
    return room > 26 ? 26 : room;
}

/* The days: the subject between two arrows, the figures, the chart. */
constexpr Rect dayPrev() { return Rect{8, 34, 44, 28}; }
constexpr Rect dayNext(int16_t w) { return Rect{static_cast<int16_t>(w - 52), 34, 44, 28}; }
constexpr Rect dayChart(int16_t w, int16_t h) {
    return Rect{34, 88, static_cast<int16_t>(w - 44), static_cast<int16_t>(h - FOOT_H - 5 - 18 - 88)};
}

constexpr Layout LAND = layoutFor(GAME_CANVAS_WIDTH, GAME_CANVAS_HEIGHT);
constexpr Layout PORT = layoutFor(GAME_CANVAS_HEIGHT, GAME_CANVAS_WIDTH);
constexpr bool fits(const Layout& l) {
    return HEADER_Y + HEADER_H < l.panel.y - 1 && l.panel.y + l.panel.h + 1 < l.buttonTop &&
           answerRect(l, 3).y + l.buttonH + Ui::BUTTON_SHADOW_DY <= l.h &&
           textBox(l, Look::Square).h >= 32 && textBox(l, Look::Plain).h >= 48 && textBox(l, Look::Wide).h >= 16 &&
           textBox(l, Look::Square).w >= 180 && pictureBox(l, Look::Wide).h >= STRIP_H && pictureBox(l, Look::Wide).w >= 208 &&
           modeRect(l.w, l.h, 1).y + modeRect(l.w, l.h, 1).h < l.h - 16 &&
           rowPitch(l.h, 7) >= 16 && dayChart(l.w, l.h).h >= 70;
}
static_assert(fits(LAND) && fits(PORT), "Mix Bag's screens do not fit their canvas");

/* A cross `size` (odd) pixels square about (cx, cy), its strokes two wide. In
 * pixels, not lines: ScaledRenderer keeps a line one panel pixel thin, so two
 * side by side come apart on a panel larger than the canvas. */
inline void drawCross(Ui::Renderer& tft, int16_t cx, int16_t cy, int16_t size, uint16_t ink) {
    const int16_t half = static_cast<int16_t>(size / 2);
    for (int16_t dy = static_cast<int16_t>(-half); dy <= half; ++dy) {
        const int16_t out = static_cast<int16_t>(dy < 0 ? -dy : dy);
        const int16_t in = static_cast<int16_t>(out > 0 ? out - 1 : 1);
        for (const int16_t dx : {out, in}) {
            tft.drawPixel(cx - dx, cy + dy, ink);
            tft.drawPixel(cx + dx, cy + dy, ink);
        }
    }
}

}   // namespace MixBagLayout
