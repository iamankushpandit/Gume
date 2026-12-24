// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#include "CrosswordGame.h"
#include "ui/Lang.h"

using Lang::tr;

#include <stdio.h>

namespace {
namespace XW = Crossword;

/* The one arrangement, on the 320x240 canvas. The grid on the left; beside
 * it the level, the clue in a box that is also the "next word" button, and
 * Hint; under both, the row of letter tiles with Back at its end. The grid's
 * area is fixed and a puzzle's squares are sized to fill it, so nothing else
 * moves whatever the level. Every rectangle on the screen comes from here. */
constexpr int16_t MARGIN = 6;
constexpr int16_t TOP = TOP_BAR_HEIGHT + 4;
constexpr int16_t PANEL_X = 210;
constexpr int16_t PANEL_W = GAME_CANVAS_WIDTH - MARGIN - PANEL_X;
constexpr int16_t GAP = 4;

constexpr Rect LEVEL_RECT{PANEL_X, TOP, PANEL_W, 18};
constexpr Rect NAME_RECT{PANEL_X, TOP + 18, PANEL_W, 12};
constexpr Rect GOAL_RECT{PANEL_X + 2, TOP + 30, PANEL_W - 2, 8};   // the dots, under the level's name
constexpr Rect CLUE_RECT{PANEL_X, TOP + 40, PANEL_W, 74};
constexpr Rect HINT_RECT{PANEL_X, CLUE_RECT.y + CLUE_RECT.h + GAP, PANEL_W, 28};

constexpr int16_t STRIP_Y = HINT_RECT.y + HINT_RECT.h + GAP + 4;
constexpr int16_t STRIP_H = GAME_CANVAS_HEIGHT - MARGIN - STRIP_Y;
constexpr int16_t BACK_W = 52;
constexpr Rect BACK_RECT{GAME_CANVAS_WIDTH - MARGIN - BACK_W, STRIP_Y, BACK_W, STRIP_H};
constexpr int16_t TILES_X = MARGIN;
constexpr int16_t TILES_W = BACK_RECT.x - GAP - TILES_X;
constexpr int16_t TILE_PITCH_MAX = 34;
constexpr int16_t TILE_GAP = 3;

constexpr Rect AREA{MARGIN, TOP, PANEL_X - GAP - MARGIN, STRIP_Y - GAP - TOP};
constexpr int16_t MAX_CELL = 30;

/* The clue's lines: a heading in font 1, then up to three of font 2. */
constexpr int16_t CLUE_PAD = 4;
constexpr int16_t CLUE_LINE_H = 16;
constexpr uint8_t CLUE_LINES = 3;

/* Everything on the canvas and clear of everything else, no square under the
 * d-pad's 12px, and room for every tile a level can deal. */
static_assert(AREA.w / XW::MAX_COLS >= 12 && AREA.h / XW::MAX_ROWS >= 12,
              "a full grid's squares would be too small to press");
static_assert(AREA.x + AREA.w < PANEL_X, "the grid runs under the panel");
static_assert(AREA.y + AREA.h < STRIP_Y, "the grid runs into the tiles");
static_assert(STRIP_H >= 30, "the tiles are too short to press");
static_assert(TILES_W / XW::MAX_TILES - TILE_GAP >= 18, "a full row of tiles is too narrow");
static_assert(CLUE_PAD + 12 + CLUE_LINES * CLUE_LINE_H <= CLUE_RECT.h, "the clue overflows its box");
static_assert(BACK_RECT.y + BACK_RECT.h <= GAME_CANVAS_HEIGHT, "Back is off the canvas");
}

int16_t CrosswordGame::cellSize() const {
    int16_t s = MAX_CELL;
    if (puzzle_.rows > 0 && AREA.h / puzzle_.rows < s) s = static_cast<int16_t>(AREA.h / puzzle_.rows);
    if (puzzle_.cols > 0 && AREA.w / puzzle_.cols < s) s = static_cast<int16_t>(AREA.w / puzzle_.cols);
    return s;
}

/* The squares, centred in the grid's area both ways. */
Rect CrosswordGame::gridRect() const {
    const int16_t s = cellSize();
    const int16_t w = static_cast<int16_t>(s * puzzle_.cols);
    const int16_t h = static_cast<int16_t>(s * puzzle_.rows);
    return Rect{static_cast<int16_t>(AREA.x + (AREA.w - w) / 2),
                static_cast<int16_t>(AREA.y + (AREA.h - h) / 2), w, h};
}

/* One square's box, a pixel in from its neighbours on every side. */
Rect CrosswordGame::cellRect(uint8_t row, uint8_t col) const {
    const Rect g = gridRect();
    const int16_t s = cellSize();
    return Rect{static_cast<int16_t>(g.x + col * s + 1), static_cast<int16_t>(g.y + row * s + 1),
                static_cast<int16_t>(s - 2), static_cast<int16_t>(s - 2)};
}

bool CrosswordGame::squareAt(int16_t x, int16_t y, uint8_t& row, uint8_t& col) const {
    const Rect g = gridRect();
    if (!g.contains(x, y, 0)) return false;
    const int16_t s = cellSize();
    row = static_cast<uint8_t>((y - g.y) / s);
    col = static_cast<uint8_t>((x - g.x) / s);
    return row < puzzle_.rows && col < puzzle_.cols && puzzle_.grid[row][col] != '\0';
}

/* The tiles, as wide as there is room for, centred in their strip. */
Rect CrosswordGame::tileRect(uint8_t tile) const {
    int16_t pitch = tileCount_ > 0 ? static_cast<int16_t>(TILES_W / tileCount_) : TILE_PITCH_MAX;
    if (pitch > TILE_PITCH_MAX) pitch = TILE_PITCH_MAX;
    const int16_t x0 = static_cast<int16_t>(TILES_X + (TILES_W - pitch * tileCount_) / 2);
    return Rect{static_cast<int16_t>(x0 + tile * pitch), STRIP_Y,
                static_cast<int16_t>(pitch - TILE_GAP), STRIP_H};
}

Rect CrosswordGame::backRect() const { return BACK_RECT; }
Rect CrosswordGame::clueRect() const { return CLUE_RECT; }
Rect CrosswordGame::hintRect() const { return HINT_RECT; }

CrosswordGame::Look CrosswordGame::lookOf(uint8_t row, uint8_t col) const {
    if (puzzle_.grid[row][col] == '\0') return Off;
    const bool inSel = phase_ == Phase::Play && XW::letterAt(puzzle_.words[sel_], row, col) >= 0;
    if (wrongShowing() && inSel && !locked_[row][col]) return Wrong;
    for (uint8_t i = 0; i < puzzle_.count; ++i) {
        if (solved(i) && XW::letterAt(puzzle_.words[i], row, col) >= 0) return Solved;
    }
    if (inSel) {
        const int8_t k = nextSquare();
        if (k >= 0 && puzzle_.words[sel_].rowAt(static_cast<uint8_t>(k)) == row &&
            puzzle_.words[sel_].colAt(static_cast<uint8_t>(k)) == col) {
            return Next;
        }
        return InWord;
    }
    return Plain;
}

/* A fill and an outline of the one box -- which is also what makes every
 * square a stop for the d-pad -- then its letter. Paints the whole box; a
 * square no word runs through is the background, and is not drawn. */
void CrosswordGame::drawCell(Ui::Renderer& tft, uint8_t row, uint8_t col, Look look) const {
    if (look == Off) return;
    const Rect r = cellRect(row, col);
    const uint16_t fill = look == Solved ? Ui::success()
                        : look == Next   ? Ui::accent()
                        : look == InWord ? Ui::warning()
                        : look == Wrong  ? Ui::error()
                                         : Ui::surface();
    const uint16_t ink = look == Plain ? Ui::text() : Ui::onFill(fill);
    tft.fillRect(r.x, r.y, r.w, r.h, fill);
    tft.drawRect(r.x, r.y, r.w, r.h, look == Plain ? Ui::outline() : fill);
    if (shown_[row][col] == '\0') return;
    const char letter[2] = {shown_[row][col], '\0'};
    tft.setTextColor(ink, fill);
    tft.setTextDatum(MC_DATUM);
    tft.drawString(letter, static_cast<int16_t>(r.x + r.w / 2), static_cast<int16_t>(r.y + r.h / 2 + 1),
                   r.h >= 26 ? 4 : 2);
    tft.setTextDatum(TL_DATUM);
}

/* A tile still to play is a raised letter; one already in a square leaves
 * an empty slot behind, so the row does not close up under the finger. */
void CrosswordGame::drawTile(Ui::Renderer& tft, uint8_t tile) const {
    const Rect r = tileRect(tile);
    const bool used = (tileUsed_ & (1u << tile)) != 0;
    if (used) {
        tft.fillRoundRect(r.x, r.y, r.w, r.h, 4, Ui::bg());
        tft.drawRoundRect(r.x, r.y, r.w, r.h, 4, Ui::outline());
        return;
    }
    tft.fillRoundRect(r.x, r.y, r.w, r.h, 4, Ui::panel());
    tft.drawRoundRect(r.x, r.y, r.w, r.h, 4, Ui::outline());
    const char letter[2] = {tiles_[tile], '\0'};
    tft.setTextColor(Ui::text(), Ui::panel());
    tft.setTextDatum(MC_DATUM);
    tft.drawString(letter, static_cast<int16_t>(r.x + r.w / 2), static_cast<int16_t>(r.y + r.h / 2 + 1), 4);
    tft.setTextDatum(TL_DATUM);
}

void CrosswordGame::drawTiles(Ui::Renderer& tft) const {
    tft.fillRect(TILES_X, STRIP_Y, TILES_W, STRIP_H, Ui::bg());
    for (uint8_t t = 0; t < tileCount_; ++t) drawTile(tft, t);
}

/* Back and Hint stay up through a finished puzzle's pause, when they do
 * nothing: blanking them left their drop shadows behind, and the next
 * puzzle is under two seconds away. */
void CrosswordGame::drawBack(Ui::Renderer& tft) const {
    Ui::drawButton(tft, BACK_RECT, tr("Erase"), Ui::panel(), Ui::outline(), Ui::text());
}

/* Which way the chosen word runs, then its clue. Done,
 * it says so instead. The box is a fill and an outline, so the d-pad stops
 * on it: pressing it moves to the next word still to do. */
void CrosswordGame::drawClue(Ui::Renderer& tft) const {
    const Rect& r = CLUE_RECT;
    tft.fillRect(r.x, r.y, r.w, r.h, Ui::surface());
    tft.drawRect(r.x, r.y, r.w, r.h, Ui::outline());
    const int16_t x = static_cast<int16_t>(r.x + CLUE_PAD);
    if (phase_ == Phase::Done) {
        tft.setTextColor(Ui::readOn(Ui::success(), Ui::surface()), Ui::surface());
        tft.drawString(announce_ ? tr("Level up!") : tr("All done!"), x, static_cast<int16_t>(r.y + CLUE_PAD), Ui::Type::Text);
        return;
    }
    const XW::Placed& w = puzzle_.words[sel_];
    /* Which way only: how long it is, the lit squares already say. */
    tft.setTextColor(Ui::muted(), Ui::surface());
    tft.drawString(w.dir == XW::Across ? tr("Across word") : tr("Down word"), x,
                   static_cast<int16_t>(r.y + CLUE_PAD), Ui::Type::Caption);

    char lines[CLUE_LINES][Ui::WRAP_LINE_MAX];
    const int16_t maxW = static_cast<int16_t>(r.w - 2 * CLUE_PAD);
    uint8_t font = 2;
    uint8_t n = Ui::wrapLines(tft, w.clue(), maxW, font, lines, CLUE_LINES);
    if (n > CLUE_LINES) {
        font = 1;
        n = Ui::wrapLines(tft, w.clue(), maxW, font, lines, CLUE_LINES);
    }
    if (n > CLUE_LINES) n = CLUE_LINES;
    tft.setTextColor(Ui::text(), Ui::surface());
    for (uint8_t i = 0; i < n; ++i) {
        tft.drawString(lines[i], x, static_cast<int16_t>(r.y + CLUE_PAD + 14 + i * CLUE_LINE_H), font);
    }
}

/* The level, and under it its name. */
void CrosswordGame::drawLevel(Ui::Renderer& tft) const {
    char buf[48];
    tft.fillRect(LEVEL_RECT.x, LEVEL_RECT.y, LEVEL_RECT.w, LEVEL_RECT.h, Ui::bg());
    tft.setTextColor(Ui::text(), Ui::bg());
    snprintf(buf, sizeof(buf), tr("Level %u"), static_cast<unsigned>(puzzle_.level));
    tft.drawString(buf, static_cast<int16_t>(LEVEL_RECT.x + 2), LEVEL_RECT.y, 2);
    tft.fillRect(NAME_RECT.x, NAME_RECT.y, NAME_RECT.w, NAME_RECT.h, Ui::bg());
    tft.setTextColor(Ui::muted(), Ui::bg());
    /* Eleven letters in English; a translation is fitted to the room. */
    char name[48];
    Ui::fitInto(tft, tr(XW::levelOf(puzzle_.level).name), name, sizeof(name),
                static_cast<int16_t>(NAME_RECT.w - 4), Ui::Type::Caption);
    tft.drawString(name, static_cast<int16_t>(NAME_RECT.x + 2),
                   static_cast<int16_t>(NAME_RECT.y + 2), Ui::Type::Caption);
}

void CrosswordGame::drawHint(Ui::Renderer& tft) const {
    Ui::drawButton(tft, HINT_RECT, tr("Hint"), Ui::panel(), Ui::outline(), Ui::text());
}

void CrosswordGame::renderStatic(AppContext& host) {
    Ui::clear(host.display());
    host.drawTopBar(title());
    drawnAll_ = false;
}

void CrosswordGame::renderDynamic(AppContext& host) {
    Ui::Renderer& tft = host.display();
    const bool all = !drawnAll_;
    if (all) tft.fillRect(AREA.x, AREA.y, AREA.w, AREA.h, Ui::bg());

    for (uint8_t r = 0; r < puzzle_.rows; ++r) {
        for (uint8_t c = 0; c < puzzle_.cols; ++c) {
            const Look look = lookOf(r, c);
            if (!all && look == drawnLook_[r][c] && shown_[r][c] == drawnChar_[r][c]) continue;
            drawCell(tft, r, c, look);
            drawnLook_[r][c] = look;
            drawnChar_[r][c] = shown_[r][c];
        }
    }

    const uint8_t phase = static_cast<uint8_t>(phase_);
    if (all || drawnDeal_ != tilesDealt_) {
        drawTiles(tft);
    } else if (drawnUsed_ != tileUsed_) {
        for (uint8_t t = 0; t < tileCount_; ++t) {
            if (((drawnUsed_ ^ tileUsed_) & (1u << t)) != 0) drawTile(tft, t);
        }
    }
    drawnDeal_ = tilesDealt_;
    drawnUsed_ = tileUsed_;

    if (all || drawnSel_ != sel_ || drawnPhase_ != phase) drawClue(tft);
    if (all) {
        drawHint(tft);
        drawBack(tft);
    }
    if (all || drawnLevel_ != puzzle_.level) drawLevel(tft);
    /* A step is a whole puzzle, with no more slips than are allowed. */
    if (all) goal_.forget();
    goal_.draw(tft, ladder_, announce_, GOAL_RECT);
    drawnSel_ = sel_;
    drawnPhase_ = phase;
    drawnLevel_ = puzzle_.level;
    drawnAll_ = true;
}
