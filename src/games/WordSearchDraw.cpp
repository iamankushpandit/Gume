// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#include "WordSearchGame.h"

#include <stdio.h>

namespace {
namespace WS = WordSearch;

/* The canvas: the grid on the left, the word list on the right. The grid's
 * area is fixed and a puzzle's cells are sized to fill it, so the list never
 * moves whatever the level. */
constexpr int16_t GRID_X = 6;
constexpr int16_t GRID_Y = 36;
constexpr int16_t GRID_W = 232;
constexpr int16_t GRID_H = 198;
constexpr int16_t MAX_CELL = 28;
constexpr int16_t PANEL_X = GRID_X + GRID_W + 6;
constexpr int16_t PANEL_W = GAME_CANVAS_WIDTH - 6 - PANEL_X;
constexpr Rect LEVEL_RECT = {PANEL_X, 34, PANEL_W, 18};
constexpr Rect NAME_RECT = {PANEL_X, 52, PANEL_W, 12};
constexpr int16_t WORDS_Y = 66;
constexpr int16_t WORD_STEP = 17;
constexpr Rect HINT_RECT = {PANEL_X, 206, PANEL_W, 28};

static_assert(PANEL_W >= 64, "a six-letter word at font 2 must fit the list");
static_assert(WORDS_Y + WS::MAX_WORDS * WORD_STEP <= HINT_RECT.y,
              "the longest word list runs into Hint");
static_assert(GRID_Y + GRID_H <= GAME_CANVAS_HEIGHT, "the grid runs off the canvas");
static_assert(GRID_W / WS::MAX_COLS >= 12 && GRID_H / WS::MAX_ROWS >= 12,
              "a cell under 12px is too small to press or to stop on");
}

int16_t WordSearchGame::cellSize() const {
    int16_t s = MAX_CELL;
    if (puzzle_.rows > 0 && GRID_H / puzzle_.rows < s) s = static_cast<int16_t>(GRID_H / puzzle_.rows);
    if (puzzle_.cols > 0 && GRID_W / puzzle_.cols < s) s = static_cast<int16_t>(GRID_W / puzzle_.cols);
    return s;
}

/* The cells, centred in the grid's area both ways, so a small early grid
 * does not leave a gap between itself and the word list. */
Rect WordSearchGame::gridRect() const {
    const int16_t s = cellSize();
    const int16_t w = static_cast<int16_t>(s * puzzle_.cols);
    const int16_t h = static_cast<int16_t>(s * puzzle_.rows);
    return Rect{static_cast<int16_t>(GRID_X + (GRID_W - w) / 2),
                static_cast<int16_t>(GRID_Y + (GRID_H - h) / 2), w, h};
}

/* One cell's box, a pixel in from its neighbours on every side. */
Rect WordSearchGame::cellRect(uint8_t row, uint8_t col) const {
    const Rect g = gridRect();
    const int16_t s = cellSize();
    return Rect{static_cast<int16_t>(g.x + col * s + 1), static_cast<int16_t>(g.y + row * s + 1),
                static_cast<int16_t>(s - 2), static_cast<int16_t>(s - 2)};
}

uint8_t WordSearchGame::cellAt(int16_t x, int16_t y) const {
    const Rect g = gridRect();
    if (!g.contains(x, y, 0)) return NONE;
    const int16_t s = cellSize();
    const uint8_t r = static_cast<uint8_t>((y - g.y) / s);
    const uint8_t c = static_cast<uint8_t>((x - g.x) / s);
    if (r >= puzzle_.rows || c >= puzzle_.cols) return NONE;
    return static_cast<uint8_t>(r * WS::MAX_COLS + c);
}

Rect WordSearchGame::wordRowRect(uint8_t index) {
    return Rect{PANEL_X, static_cast<int16_t>(WORDS_Y + index * WORD_STEP), PANEL_W, WORD_STEP};
}

Rect WordSearchGame::hintRect() {
    return HINT_RECT;
}

/* Is (row, col) on the straight line from one cell to another? */
bool WordSearchGame::onLine(uint8_t from, uint8_t to, uint8_t row, uint8_t col) const {
    if (from == NONE) return false;
    const int r1 = from / WS::MAX_COLS, c1 = from % WS::MAX_COLS;
    if (to == NONE) return r1 == row && c1 == col;
    const int r2 = to / WS::MAX_COLS, c2 = to % WS::MAX_COLS;
    if (!WS::inLine(static_cast<uint8_t>(r1), static_cast<uint8_t>(c1),
                    static_cast<uint8_t>(r2), static_cast<uint8_t>(c2))) {
        return r1 == row && c1 == col;        // not a line yet: only the end held
    }
    const int dr = (r2 > r1) - (r2 < r1), dc = (c2 > c1) - (c2 < c1);
    int r = r1, c = c1;
    while (true) {
        if (r == row && c == col) return true;
        if (r == r2 && c == c2) return false;
        r += dr;
        c += dc;
    }
}

WordSearchGame::Look WordSearchGame::lookOf(uint8_t row, uint8_t col) const {
    if (wrongFrom_ != NONE && onLine(wrongFrom_, wrongTo_, row, col)) return Wrong;
    if (onLine(anchor_, dragTo_, row, col)) return Picked;
    if (hintCell_ != NONE && hintCell_ == row * WS::MAX_COLS + col) return Hinted;
    for (uint8_t i = 0; i < puzzle_.count; ++i) {
        if ((found_ & (1u << i)) != 0 && WS::covers(puzzle_.words[i], row, col)) return Found;
    }
    return Plain;
}

/* A fill and an outline of the one box -- which is also what makes every
 * cell a stop for the d-pad -- then the letter. Paints the whole box. */
void WordSearchGame::drawCell(Ui::Renderer& tft, uint8_t row, uint8_t col, Look look) const {
    const Rect r = cellRect(row, col);
    const uint16_t fill = look == Found  ? Ui::success()
                        : look == Hinted ? Ui::warning()
                        : look == Picked ? Ui::accent()
                        : look == Wrong  ? Ui::error()
                                         : Ui::surface();
    const uint16_t ink = look == Plain ? Ui::text() : Ui::onFill(fill);
    tft.fillRect(r.x, r.y, r.w, r.h, fill);
    tft.drawRect(r.x, r.y, r.w, r.h, look == Plain ? Ui::outline() : fill);
    const char letter[2] = {puzzle_.grid[row][col], '\0'};
    tft.setTextColor(ink, fill);
    tft.setTextDatum(MC_DATUM);
    tft.drawString(letter, static_cast<int16_t>(r.x + r.w / 2), static_cast<int16_t>(r.y + r.h / 2 + 1), 2);
    tft.setTextDatum(TL_DATUM);
}

/* One word of the list; a found one is muted and struck through. */
void WordSearchGame::drawWordRow(Ui::Renderer& tft, uint8_t index) const {
    const Rect r = wordRowRect(index);
    tft.fillRect(r.x, r.y, r.w, r.h, Ui::bg());
    if (index >= puzzle_.count) return;
    const bool found = (found_ & (1u << index)) != 0;
    const char* word = WS::WORDS[puzzle_.words[index].word];
    tft.setTextColor(found ? Ui::muted() : Ui::text(), Ui::bg());
    tft.setTextDatum(ML_DATUM);
    tft.drawString(word, static_cast<int16_t>(r.x + 2), static_cast<int16_t>(r.y + r.h / 2), 2);
    tft.setTextDatum(TL_DATUM);
    if (found) {
        const int16_t w = static_cast<int16_t>(tft.textWidth(word, 2));
        tft.fillRect(static_cast<int16_t>(r.x + 1), static_cast<int16_t>(r.y + r.h / 2),
                     static_cast<int16_t>(w + 2), 2, Ui::success());
    }
}

/* The level, and under it its name -- or, for a finished puzzle, that it is. */
void WordSearchGame::drawLevel(Ui::Renderer& tft) const {
    char buf[16];
    tft.fillRect(LEVEL_RECT.x, LEVEL_RECT.y, LEVEL_RECT.w, LEVEL_RECT.h, Ui::bg());
    tft.setTextColor(Ui::text(), Ui::bg());
    snprintf(buf, sizeof(buf), "Level %u", static_cast<unsigned>(puzzle_.level));
    tft.drawString(buf, static_cast<int16_t>(LEVEL_RECT.x + 2), LEVEL_RECT.y, 2);

    tft.fillRect(NAME_RECT.x, NAME_RECT.y, NAME_RECT.w, NAME_RECT.h, Ui::bg());
    if (phase_ == Phase::Done) {
        tft.setTextColor(Ui::success(), Ui::bg());
        tft.drawString(announce_ ? "Level up!" : "All found!", static_cast<int16_t>(NAME_RECT.x + 2),
                       static_cast<int16_t>(NAME_RECT.y + 2), 1);
    } else {
        tft.setTextColor(Ui::muted(), Ui::bg());
        tft.drawString(WS::levelOf(puzzle_.level).name, static_cast<int16_t>(NAME_RECT.x + 2),
                       static_cast<int16_t>(NAME_RECT.y + 2), 1);
    }
}

void WordSearchGame::drawHint(Ui::Renderer& tft) const {
    Ui::drawButton(tft, HINT_RECT, "Hint", Ui::panel(), Ui::outline(), Ui::text());
}

void WordSearchGame::renderStatic(AppContext& host) {
    Ui::clear(host.display());
    host.drawTopBar(title());
    drawnGrid_ = false;
    drawnPanel_ = false;
}

void WordSearchGame::renderDynamic(AppContext& host) {
    Ui::Renderer& tft = host.display();

    if (!drawnGrid_) {
        tft.fillRect(GRID_X, GRID_Y, GRID_W, GRID_H, Ui::bg());
        for (uint8_t r = 0; r < puzzle_.rows; ++r) {
            for (uint8_t c = 0; c < puzzle_.cols; ++c) {
                const Look look = lookOf(r, c);
                drawCell(tft, r, c, look);
                drawnLook_[r][c] = look;
            }
        }
        drawnGrid_ = true;
    } else {
        for (uint8_t r = 0; r < puzzle_.rows; ++r) {
            for (uint8_t c = 0; c < puzzle_.cols; ++c) {
                const Look look = lookOf(r, c);
                if (look == drawnLook_[r][c]) continue;
                drawCell(tft, r, c, look);
                drawnLook_[r][c] = look;
            }
        }
    }

    if (!drawnPanel_) {
        for (uint8_t i = 0; i < WS::MAX_WORDS; ++i) drawWordRow(tft, i);
        drawHint(tft);
        drawLevel(tft);
        drawnFound_ = found_;
        drawnLevel_ = puzzle_.level;
        drawnPhase_ = static_cast<uint8_t>(phase_);
        drawnPanel_ = true;
        return;
    }
    if (drawnFound_ != found_) {
        for (uint8_t i = 0; i < puzzle_.count; ++i) {
            if (((drawnFound_ ^ found_) & (1u << i)) != 0) drawWordRow(tft, i);
        }
        drawnFound_ = found_;
    }
    if (drawnLevel_ != puzzle_.level || drawnPhase_ != static_cast<uint8_t>(phase_)) {
        drawLevel(tft);
        drawnLevel_ = puzzle_.level;
        drawnPhase_ = static_cast<uint8_t>(phase_);
    }
}
