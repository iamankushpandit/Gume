// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#include "WordSearchGame.h"
#include "ui/Lang.h"

using Lang::tr;

#include <stdio.h>

namespace {
namespace WS = WordSearch;

/* Two arrangements, one per canvas (Game::playsInPortrait()). Landscape: the
 * grid on the left, the level and the word list in a column on the right,
 * Hint at its foot. Portrait: the grid on top, the level under it, and the
 * words in two columns beside Hint. In both the grid's area is fixed and a
 * puzzle's cells are sized to fill it, so nothing else moves whatever the
 * level. Every rectangle on the screen comes from here, with the canvas the
 * frame has -- a device pivoted mid-puzzle redraws the same puzzle. */
struct Layout {
    Rect area;              // where the grid may go
    Rect level;             // "Level 5"
    Rect name;              // the level's name, or "All found!"
    int16_t wordsX, wordsY; // the first word's row
    int16_t wordW;          // one column of words
    uint8_t perColumn;      // words before the list turns a column
    Rect hint;
};
constexpr int16_t WORD_STEP = 17;
constexpr int16_t MAX_CELL = 28;

constexpr Layout layoutFor(int16_t w, int16_t h) {
    return h > w
        ? Layout{Rect{6, 36, static_cast<int16_t>(w - 12), 180},
                 Rect{6, 218, 56, 18}, Rect{64, 222, static_cast<int16_t>(w - 70), 12},
                 6, 238, 80, 4,
                 Rect{static_cast<int16_t>(w - 6 - 68), 276, 68, 28}}
        : Layout{Rect{6, 36, 232, 198},
                 Rect{244, 34, static_cast<int16_t>(w - 250), 18},
                 Rect{244, 52, static_cast<int16_t>(w - 250), 12},
                 244, 66, static_cast<int16_t>(w - 250), WS::MAX_WORDS,
                 Rect{244, 206, static_cast<int16_t>(w - 250), 28}};
}

/* Both arrangements against their canvases: a six-letter word at font 2
 * (about 50px) in its column, the list clear of Hint and of the canvas, the
 * grid on the canvas, and no cell under 12px -- too small to press, and
 * under the d-pad's smallest stop. */
constexpr bool fits(const Layout& l, int16_t w, int16_t h) {
    const uint8_t columns = static_cast<uint8_t>((WS::MAX_WORDS + l.perColumn - 1) / l.perColumn);
    const int16_t listBottom = static_cast<int16_t>(l.wordsY + l.perColumn * WORD_STEP);
    const int16_t listRight = static_cast<int16_t>(l.wordsX + columns * l.wordW);
    const bool clearOfHint = columns == 1 ? listBottom <= l.hint.y : listRight <= l.hint.x;
    return l.wordW >= 64 && clearOfHint && listBottom <= h && l.hint.y + l.hint.h <= h &&
           l.area.x + l.area.w <= w &&
           (h > w ? l.area.y + l.area.h <= l.level.y : l.area.x + l.area.w <= l.level.x) &&
           l.area.y + l.area.h <= h &&
           l.area.w / WS::MAX_COLS >= 12 && l.area.h / WS::MAX_ROWS >= 12;
}
static_assert(fits(layoutFor(GAME_CANVAS_WIDTH, GAME_CANVAS_HEIGHT), GAME_CANVAS_WIDTH, GAME_CANVAS_HEIGHT),
              "the landscape layout does not fit");
static_assert(fits(layoutFor(GAME_CANVAS_HEIGHT, GAME_CANVAS_WIDTH), GAME_CANVAS_HEIGHT, GAME_CANVAS_WIDTH),
              "the portrait layout does not fit");
}

int16_t WordSearchGame::cellSize() const {
    const Rect a = layoutFor(canvasW_, canvasH_).area;
    int16_t s = MAX_CELL;
    if (puzzle_.rows > 0 && a.h / puzzle_.rows < s) s = static_cast<int16_t>(a.h / puzzle_.rows);
    if (puzzle_.cols > 0 && a.w / puzzle_.cols < s) s = static_cast<int16_t>(a.w / puzzle_.cols);
    return s;
}

/* The cells, centred in the grid's area both ways, so a small early grid
 * does not leave a gap between itself and the word list. */
Rect WordSearchGame::gridRect() const {
    const Rect a = layoutFor(canvasW_, canvasH_).area;
    const int16_t s = cellSize();
    const int16_t w = static_cast<int16_t>(s * puzzle_.cols);
    const int16_t h = static_cast<int16_t>(s * puzzle_.rows);
    return Rect{static_cast<int16_t>(a.x + (a.w - w) / 2),
                static_cast<int16_t>(a.y + (a.h - h) / 2), w, h};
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

Rect WordSearchGame::wordRowRect(uint8_t index) const {
    const Layout l = layoutFor(canvasW_, canvasH_);
    const uint8_t col = static_cast<uint8_t>(index / l.perColumn);
    const uint8_t row = static_cast<uint8_t>(index % l.perColumn);
    return Rect{static_cast<int16_t>(l.wordsX + col * l.wordW),
                static_cast<int16_t>(l.wordsY + row * WORD_STEP), l.wordW, WORD_STEP};
}

Rect WordSearchGame::hintRect() const {
    return layoutFor(canvasW_, canvasH_).hint;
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
    if (sceneWord_ != NONE && WS::covers(puzzle_.words[sceneWord_], row, col)) return Playing;
    for (uint8_t i = 0; i < puzzle_.count; ++i) {
        if ((found_ & (1u << i)) != 0 && WS::covers(puzzle_.words[i], row, col)) return Found;
    }
    return Plain;
}

/* A fill and an outline of the one box -- which is also what makes every
 * cell a stop for the d-pad -- then the letter. Paints the whole box. */
void WordSearchGame::drawCell(Ui::Renderer& tft, uint8_t row, uint8_t col, Look look) const {
    const Rect r = cellRect(row, col);
    if (look == Playing) {
        /* This cell's frame of the scene, in this cell's box alone. */
        const WS::Placed& w = puzzle_.words[sceneWord_];
        uint8_t k = 0;
        while (k + 1 < w.len && (w.row + WS::DR[w.dir] * k != row || w.col + WS::DC[w.dir] * k != col)) ++k;
        const Rect first = cellRect(w.row, w.col);
        const int16_t s = cellSize();
        const WordSearchArt::Path path{static_cast<int16_t>(first.x + first.w / 2),
                                       static_cast<int16_t>(first.y + first.h / 2),
                                       static_cast<int16_t>(WS::DC[w.dir] * s),
                                       static_cast<int16_t>(WS::DR[w.dir] * s), w.len};
        WordSearchArt::drawCell(tft, r, sceneArt_, path, k, sceneStep_);
        return;
    }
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
    char buf[48];
    const Layout l = layoutFor(canvasW_, canvasH_);
    const Rect& LEVEL_RECT = l.level;
    const Rect& NAME_RECT = l.name;
    tft.fillRect(LEVEL_RECT.x, LEVEL_RECT.y, LEVEL_RECT.w, LEVEL_RECT.h, Ui::bg());
    tft.setTextColor(Ui::text(), Ui::bg());
    snprintf(buf, sizeof(buf), tr("Level %u"), static_cast<unsigned>(puzzle_.level));
    tft.drawString(buf, static_cast<int16_t>(LEVEL_RECT.x + 2), LEVEL_RECT.y, 2);

    tft.fillRect(NAME_RECT.x, NAME_RECT.y, NAME_RECT.w, NAME_RECT.h, Ui::bg());
    if (phase_ == Phase::Done) {
        tft.setTextColor(Ui::readOn(Ui::success(), Ui::bg()), Ui::bg());
        tft.drawString(announce_ ? tr("Level up!") : tr("All found!"), static_cast<int16_t>(NAME_RECT.x + 2),
                       static_cast<int16_t>(NAME_RECT.y + 2), Ui::Type::Caption);
    } else {
        tft.setTextColor(Ui::muted(), Ui::bg());
        /* Eleven letters in English; a translation is fitted to the room. */
        char name[48];
        Ui::fitInto(tft, tr(WS::levelOf(puzzle_.level).name), name, sizeof(name),
                    static_cast<int16_t>(NAME_RECT.w - 4), Ui::Type::Caption);
        tft.drawString(name, static_cast<int16_t>(NAME_RECT.x + 2),
                       static_cast<int16_t>(NAME_RECT.y + 2), Ui::Type::Caption);
    }
}

void WordSearchGame::drawHint(Ui::Renderer& tft) const {
    Ui::drawButton(tft, hintRect(), tr("Hint"), Ui::panel(), Ui::outline(), Ui::text());
}

void WordSearchGame::renderStatic(AppContext& host) {
    canvasW_ = static_cast<int16_t>(host.display().width());
    canvasH_ = static_cast<int16_t>(host.display().height());
    Ui::clear(host.display());
    host.drawTopBar(title());
    drawnGrid_ = false;
    drawnPanel_ = false;
}

void WordSearchGame::renderDynamic(AppContext& host) {
    Ui::Renderer& tft = host.display();
    canvasW_ = static_cast<int16_t>(tft.width());
    canvasH_ = static_cast<int16_t>(tft.height());

    if (!drawnGrid_) {
        const Rect a = layoutFor(canvasW_, canvasH_).area;
        tft.fillRect(a.x, a.y, a.w, a.h, Ui::bg());
        for (uint8_t r = 0; r < puzzle_.rows; ++r) {
            for (uint8_t c = 0; c < puzzle_.cols; ++c) {
                const Look look = lookOf(r, c);
                drawCell(tft, r, c, look);
                drawnLook_[r][c] = look;
            }
        }
        drawnGrid_ = true;
    } else {
        /* A cell repaints when its look changed, or when it is playing a
         * scene that has moved on a frame. */
        const bool nextFrame = sceneDrawn_ != sceneStep_;
        for (uint8_t r = 0; r < puzzle_.rows; ++r) {
            for (uint8_t c = 0; c < puzzle_.cols; ++c) {
                const Look look = lookOf(r, c);
                if (look == drawnLook_[r][c] && !(look == Playing && nextFrame)) continue;
                drawCell(tft, r, c, look);
                drawnLook_[r][c] = look;
            }
        }
    }

    sceneDrawn_ = sceneStep_;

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
