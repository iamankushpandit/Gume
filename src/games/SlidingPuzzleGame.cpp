// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#include "SlidingPuzzleGame.h"
#include "engine/AppRegistry.h"

namespace {
constexpr uint16_t TILE = 0x24BD;
constexpr uint16_t EMPTY = 0x1085;
constexpr uint16_t WIN = 0x37F0;

/* Two layouts, one per canvas (Game::playsInPortrait()): landscape is the one
 * this screen always had, number for number. Portrait spends the turned
 * canvas's height on the board -- a 192px square for both sizes, two thirds
 * as big again as landscape's 3x3 -- with the solved panel under it rather
 * than over its last row. Every draw and every hit test asks layoutFor() with
 * the canvas it has now, so a device pivoted mid-puzzle redraws the same
 * tiles in the same places. */
struct Layout {
    int16_t cell2, top2;          // the 2x2: a tile's side, the board's top
    int16_t cell3, top3;          // the 3x3
    int16_t labelX, labelW;       // "Slide tiles into order"
    int16_t leftW, rightW;        // the counters' two clear boxes
    int16_t panelX, panelY, panelW, panelH;   // "Solved - tap ..."
};

constexpr Layout layoutFor(int16_t w, int16_t h) {
    return h > w
        ? Layout{96, 74, 64, 74,
                 10, static_cast<int16_t>(w - 20),
                 120, 90,
                 12, static_cast<int16_t>(74 + 192 + 6), static_cast<int16_t>(w - 24), 40}
        : Layout{58, 80, 48, 68,
                 8, 304,
                 160, 140,
                 52, 184, 216, 42};
}

constexpr Layout LAND = layoutFor(GAME_CANVAS_WIDTH, GAME_CANVAS_HEIGHT);
constexpr Layout PORT = layoutFor(GAME_CANVAS_HEIGHT, GAME_CANVAS_WIDTH);
/* The label's line is 54..70; each board starts below it. */
static_assert(LAND.top2 >= 70 && LAND.top3 >= 68 && PORT.top2 >= 70 && PORT.top3 >= 70,
              "a board would reach the label line");
static_assert(2 * PORT.cell2 <= GAME_CANVAS_HEIGHT - 20 && 3 * PORT.cell3 <= GAME_CANVAS_HEIGHT - 20,
              "a portrait board is wider than the canvas");
static_assert(PORT.top2 + 2 * PORT.cell2 <= PORT.panelY && PORT.top3 + 3 * PORT.cell3 <= PORT.panelY,
              "the portrait solved panel would cover the board");
static_assert(LAND.panelY + LAND.panelH <= GAME_CANVAS_HEIGHT && PORT.panelY + PORT.panelH <= GAME_CANVAS_WIDTH,
              "the solved panel would leave the canvas");
/* "Solved - tap for 3x3" is 133px at font 2, inside the panel less 2px a side;
 * "3x3  Moves 999" 103px and "Best 999" 56px, in the counters' boxes, which
 * must not meet: 8 + leftW on the left, w - 8 - rightW on the right. */
static_assert(LAND.panelW - 4 >= 133 && PORT.panelW - 4 >= 133, "the solved panel is narrower than its line");
static_assert(LAND.leftW >= 110 && PORT.leftW >= 110 && LAND.rightW >= 60 && PORT.rightW >= 60,
              "a counter box is narrower than its line");
static_assert(8 + LAND.leftW <= GAME_CANVAS_WIDTH - 8 - LAND.rightW &&
                  8 + PORT.leftW <= GAME_CANVAS_HEIGHT - 8 - PORT.rightW,
              "the counters' clear boxes would erase each other");
static_assert(LAND.labelW >= 132 && PORT.labelW >= 132, "the label line is narrower than its text");

constexpr AppMetadata SLIDING_PUZZLE_METADATA = {
    "slide",
    "Slide",
    "Slide Puzzle",
    "Number puzzle.",
    "Slide",
    "Slide tiles into order.",
    nullptr,
    LauncherIcon::SlidingPuzzle,
    19,
    true,
};
}

const AppMetadata& slidingPuzzleAppMetadata() {
    return SLIDING_PUZZLE_METADATA;
}

const char* SlidingPuzzleGame::title() const {
    return slidingPuzzleAppMetadata().screenTitle != nullptr
        ? slidingPuzzleAppMetadata().screenTitle
        : slidingPuzzleAppMetadata().title;
}

void SlidingPuzzleGame::begin(AppContext& host) {
    size_ = 2;
    loadBest(host);
    setupSolved(size_);
    shuffle();
    markDirty();
}

/* Worth coming back to once a tile has moved, and on any 3x3 at all: begin()
 * always deals the 2x2, so the bigger board is a place the player earned.
 * That holds for a solved board too, whose tap deals the next 3x3 -- the only
 * board begin() would hand back is an untouched 2x2, and that is the one not
 * kept. */
Game::Keep SlidingPuzzleGame::keepsGame() const {
    return moves_ > 0 || size_ > 2 ? Keep::Ask : Keep::No;
}

void SlidingPuzzleGame::loadBest(AppContext& host) {
    bestMoves_ = static_cast<uint16_t>(host.getScore(size_ == 2 ? "slideB2" : "slideB3", 0));
}

bool SlidingPuzzleGame::saveBest(AppContext& host) {
    if (host.saveBestScore(size_ == 2 ? "slideB2" : "slideB3", moves_, true)) {
        bestMoves_ = moves_;
        return true;
    }
    return false;
}

void SlidingPuzzleGame::setupSolved(uint8_t size) {
    /* A layout change, and on this screen it can be a geometry change too:
     * solving the 2x2 promotes the board to 3x3, so the tile rects themselves
     * move. Nothing tile-by-tile can express that, and it lives here so no
     * caller can lay out a new board and forget. */
    markFullDirty();
    size_ = size;
    const uint8_t total = size_ * size_;
    for (uint8_t i = 0; i < total - 1; ++i) {
        tiles_[i] = i + 1;
    }
    tiles_[total - 1] = 0;
    gap_ = total - 1;
    moves_ = 0;
    won_ = false;
}

bool SlidingPuzzleGame::adjacentToGap(uint8_t index) const {
    const int8_t row = index / size_;
    const int8_t col = index % size_;
    const int8_t gapRow = gap_ / size_;
    const int8_t gapCol = gap_ % size_;
    return abs(row - gapRow) + abs(col - gapCol) == 1;
}

void SlidingPuzzleGame::slide(uint8_t index) {
    tiles_[gap_] = tiles_[index];
    tiles_[index] = 0;
    gap_ = index;
}

void SlidingPuzzleGame::shuffle() {
    uint8_t lastGap = 255;
    const uint16_t steps = size_ == 2 ? 18 : 80;
    for (uint16_t step = 0; step < steps; ++step) {
        uint8_t candidates[4];
        uint8_t count = 0;
        for (uint8_t i = 0; i < size_ * size_; ++i) {
            if (i != lastGap && adjacentToGap(i)) {
                candidates[count++] = i;
            }
        }
        if (count == 0) {
            lastGap = 255;
            continue;
        }
        const uint8_t chosen = candidates[random(count)];
        lastGap = gap_;
        slide(chosen);
    }
    if (solved()) {
        shuffle();
        return;
    }
    moves_ = 0;
}

Rect SlidingPuzzleGame::tileRect(uint8_t index, int16_t w, int16_t h) const {
    const Layout l = layoutFor(w, h);
    const int16_t cell = size_ == 2 ? l.cell2 : l.cell3;
    const int16_t grid = cell * size_;
    const int16_t startX = (w - grid) / 2;
    const int16_t startY = size_ == 2 ? l.top2 : l.top3;
    return Rect{static_cast<int16_t>(startX + (index % size_) * cell), static_cast<int16_t>(startY + (index / size_) * cell), cell, cell};
}

int8_t SlidingPuzzleGame::touchedTile(int16_t x, int16_t y, int16_t w, int16_t h) const {
    for (uint8_t i = 0; i < size_ * size_; ++i) {
        if (tiles_[i] != 0 && tileRect(i, w, h).contains(x, y, TOUCH_HIT_SLOP)) {
            return i;
        }
    }
    return -1;
}

bool SlidingPuzzleGame::solved() const {
    const uint8_t total = size_ * size_;
    for (uint8_t i = 0; i < total - 1; ++i) {
        if (tiles_[i] != i + 1) {
            return false;
        }
    }
    return tiles_[total - 1] == 0;
}

void SlidingPuzzleGame::update(AppContext& host, const TouchPoint& touch) {
    if (!touch.justPressed) {
        return;
    }

    if (won_) {
        if (size_ == 2) {
            size_ = 3;
        }
        loadBest(host);
        setupSolved(size_);
        shuffle();
        markDirty();
        return;
    }

    Ui::Renderer& tft = host.display();
    const int8_t tile = touchedTile(touch.x, touch.y, tft.width(), tft.height());
    if (tile < 0 || !adjacentToGap(tile)) {
        return;
    }
    slide(tile);
    ++moves_;
    if (solved()) {
        won_ = true;
        /* Two different things can have just happened -- the puzzle was
         * solved, or it was solved in fewer moves than ever before -- and
         * until now they made the same noise. The green pulse belongs to
         * beepOk(), which this replaces, so it is kept by hand. */
        const bool best = saveBest(host);
        host.pulseRgb(0, 255, 40, 450);
        host.playSound(best ? Sound::HighScore : Sound::Victory);
    } else {
        /* A tile sliding. This game used to make exactly one sound, once, at
         * the very end of a puzzle; the moves that make up the actual playing
         * of it were silent. */
        host.playSound(Sound::Whoosh);
    }
    markDirty();
}

/* One tile, gap or numbered. The whole tile rect is cleared first because the
 * two forms are not the same size -- the gap is inset 3 and a numbered tile is
 * inset 2 -- so drawing a gap over a tile without clearing would leave a
 * one-pixel ring of the old button around it. */
void SlidingPuzzleGame::drawTile(Ui::Renderer& tft, uint8_t index) {
    const Rect r = tileRect(index, tft.width(), tft.height());
    tft.fillRect(r.x, r.y, r.w, r.h, Ui::bg());
    if (tiles_[index] == 0) {
        tft.fillRoundRect(r.x + 3, r.y + 3, r.w - 6, r.h - 6, 6, EMPTY);
        return;
    }
    char tileLabel[4];
    snprintf(tileLabel, sizeof(tileLabel), "%u", tiles_[index]);
    Ui::drawButton(tft, Rect{static_cast<int16_t>(r.x + 2), static_cast<int16_t>(r.y + 2),
                             static_cast<int16_t>(r.w - 4), static_cast<int16_t>(r.h - 4)},
                   tileLabel, TILE, Ui::outline(), TFT_WHITE, false, 4);
}

void SlidingPuzzleGame::renderStatic(AppContext& host) {
    Ui::Renderer& tft = host.display();
    Ui::clear(tft);
    host.drawTopBar(title());
    const Layout l = layoutFor(tft.width(), tft.height());
    Ui::drawLabel(tft, Rect{l.labelX, 54, l.labelW, 16}, "Slide tiles into order", Ui::muted(), 1, Align::Center);

    for (uint8_t i = 0; i < 9; ++i) {
        drawnTiles_[i] = 0xFF;   // nothing painted there yet
    }
    drawnSize_ = size_;
    drawnMoves_ = 0xFFFF;
    drawnBest_ = 0xFFFF;
    drawnWon_ = false;
}

void SlidingPuzzleGame::renderDynamic(AppContext& host) {
    Ui::Renderer& tft = host.display();
    const int16_t w = tft.width();
    const Layout l = layoutFor(w, tft.height());

    const uint8_t total = size_ * size_;
    for (uint8_t i = 0; i < total; ++i) {
        if (tiles_[i] == drawnTiles_[i]) {
            continue;
        }
        drawTile(tft, i);
        drawnTiles_[i] = tiles_[i];
    }

    /* Moves resets to zero on a new board and Best only ever falls, so both can
     * get narrower; Best is TR_DATUM as well, so its stale characters would be
     * left at the LEFT end. Both rects are cleared before either is written. */
    if (moves_ != drawnMoves_ || bestMoves_ != drawnBest_) {
        tft.fillRect(8, 34, l.leftW, 20, Ui::bg());
        tft.fillRect(static_cast<int16_t>(w - 8 - l.rightW), 34, l.rightW, 20, Ui::bg());
        tft.setTextColor(Ui::text(), Ui::bg());
        char buf[24];
        tft.setTextDatum(TL_DATUM);
        snprintf(buf, sizeof(buf), "%ux%u  Moves %u", size_, size_, moves_);
        tft.drawString(buf, 8, 36, 2);
        tft.setTextDatum(TR_DATUM);
        if (bestMoves_ > 0) {
            snprintf(buf, sizeof(buf), "Best %u", bestMoves_);
        } else {
            snprintf(buf, sizeof(buf), "Best --");
        }
        tft.drawString(buf, static_cast<int16_t>(w - 8), 36, 2);
        tft.setTextDatum(TL_DATUM);
        drawnMoves_ = moves_;
        drawnBest_ = bestMoves_;
    }

    /* Painted once. Leaving a solved board goes through setupSolved(), which
     * asks for a full repaint -- and has to, because it may also change the
     * board's size. */
    if (won_ && !drawnWon_) {
        tft.fillRoundRect(l.panelX, l.panelY, l.panelW, l.panelH, 8, Ui::panel());
        tft.drawRoundRect(l.panelX, l.panelY, l.panelW, l.panelH, 8, WIN);
        Ui::drawLabel(tft, Rect{static_cast<int16_t>(l.panelX + 2), static_cast<int16_t>(l.panelY + 6),
                                static_cast<int16_t>(l.panelW - 4), static_cast<int16_t>(l.panelH - 14)},
                      size_ == 2 ? "Solved - tap for 3x3" : "Solved - tap again",
                      WIN, 2, Align::Center);
        drawnWon_ = true;
    }
}
