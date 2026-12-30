// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#include "MicrokuGame.h"
#include "engine/Heard.h"
#include "engine/AppRegistry.h"
#include "ui/Lang.h"

#include <string.h>

using Lang::tr;

namespace {
constexpr uint16_t GIVEN_FILL = 0x294D;
constexpr uint16_t USER_FILL = 0x18E8;
constexpr uint16_t SELECT_FILL = 0xFFE6;
constexpr uint16_t LINE = 0x4A49;
constexpr uint16_t BLUE = 0x24BD;
constexpr uint16_t GREEN = 0x05D1;
constexpr uint16_t RED = 0xE8E4;

struct StageDef {
    uint8_t size;
    uint8_t boxRows;
    uint8_t boxCols;
    const uint8_t* puzzle;
    const uint8_t* solution;
};

constexpr uint8_t PUZZLE_2[] = {
    1, 0,
    0, 1,
};
constexpr uint8_t SOLUTION_2[] = {
    1, 2,
    2, 1,
};

constexpr uint8_t PUZZLE_4[] = {
    1, 0, 0, 4,
    0, 4, 1, 0,
    0, 1, 4, 0,
    4, 0, 0, 1,
};
constexpr uint8_t SOLUTION_4[] = {
    1, 2, 3, 4,
    3, 4, 1, 2,
    2, 1, 4, 3,
    4, 3, 2, 1,
};

constexpr uint8_t PUZZLE_6[] = {
    1, 0, 0, 0, 5, 0,
    0, 5, 0, 1, 0, 3,
    0, 0, 4, 0, 6, 0,
    5, 0, 0, 2, 0, 0,
    0, 4, 0, 6, 0, 2,
    0, 0, 2, 0, 4, 0,
};
constexpr uint8_t SOLUTION_6[] = {
    1, 2, 3, 4, 5, 6,
    4, 5, 6, 1, 2, 3,
    2, 3, 4, 5, 6, 1,
    5, 6, 1, 2, 3, 4,
    3, 4, 5, 6, 1, 2,
    6, 1, 2, 3, 4, 5,
};

constexpr StageDef STAGES[] = {
    {2, 1, 2, PUZZLE_2, SOLUTION_2},
    {4, 2, 2, PUZZLE_4, SOLUTION_4},
    {6, 2, 3, PUZZLE_6, SOLUTION_6},
};
constexpr uint8_t STAGE_COUNT = sizeof(STAGES) / sizeof(STAGES[0]);

/* Two layouts, one per canvas (Game::playsInPortrait()): landscape is the one
 * this screen always had, number for number. Portrait gives the board the
 * height the turned canvas has -- each size's cells are as big as the room
 * between the message line and the number pad allows -- and the pad a taller
 * row along the bottom. Every draw and every hit test asks layoutFor() with
 * the canvas it has now, so a device pivoted mid-puzzle redraws the same
 * board, the same cell selected. */
struct Layout {
    int16_t cell2, cell4, cell6;      // a cell's side, per board size
    int16_t gridTop;
    int16_t padY, padH;               // the number pad's row
    uint8_t padFont;                  // its digits
    int16_t messageX, messageW;       // the line under the counters
    int16_t panelX, panelY, panelW, panelH;   // "Microku solved"
    int16_t titleY, lineY;
};

constexpr int16_t PORT_GRID_TOP = 68;
constexpr int16_t PORT_PAD_H = 44;
/* Portrait: the board fills the band from PORT_GRID_TOP to 8px above the pad. */
constexpr int16_t portCell(int16_t h, int16_t size) {
    return static_cast<int16_t>((h - 10 - PORT_PAD_H - 8 - PORT_GRID_TOP) / size);
}

constexpr Layout layoutFor(int16_t w, int16_t h) {
    return h > w
        ? Layout{portCell(h, 2), portCell(h, 4), portCell(h, 6),
                 PORT_GRID_TOP,
                 static_cast<int16_t>(h - 10 - PORT_PAD_H), PORT_PAD_H, 4,
                 10, static_cast<int16_t>(w - 20),
                 static_cast<int16_t>((w - 196) / 2),
                 static_cast<int16_t>(PORT_GRID_TOP + 3 * portCell(h, 6) - 30), 196, 60,
                 static_cast<int16_t>(PORT_GRID_TOP + 3 * portCell(h, 6) - 10),
                 static_cast<int16_t>(PORT_GRID_TOP + 3 * portCell(h, 6) + 16)}
        : Layout{54, 32, 23,
                 58,
                 205, 30, 2,
                 24, 272,
                 62, 93, 196, 48,
                 111, 134};
}

constexpr Layout LAND = layoutFor(GAME_CANVAS_WIDTH, GAME_CANVAS_HEIGHT);
constexpr Layout PORT = layoutFor(GAME_CANVAS_HEIGHT, GAME_CANVAS_WIDTH);
static_assert(LAND.gridTop + 6 * LAND.cell6 < LAND.padY && LAND.gridTop + 4 * LAND.cell4 < LAND.padY &&
                  LAND.gridTop + 2 * LAND.cell2 < LAND.padY,
              "a landscape board would reach the number pad");
static_assert(PORT.gridTop + 6 * PORT.cell6 < PORT.padY && PORT.gridTop + 4 * PORT.cell4 < PORT.padY &&
                  PORT.gridTop + 2 * PORT.cell2 < PORT.padY,
              "a portrait board would reach the number pad");
static_assert(2 * PORT.cell2 <= GAME_CANVAS_HEIGHT - 20 && 4 * PORT.cell4 <= GAME_CANVAS_HEIGHT - 20 &&
                  6 * PORT.cell6 <= GAME_CANVAS_HEIGHT - 20,
              "a portrait board is wider than the canvas");
static_assert(LAND.padY + LAND.padH + Ui::BUTTON_SHADOW_DY <= GAME_CANVAS_HEIGHT &&
                  PORT.padY + PORT.padH + Ui::BUTTON_SHADOW_DY <= GAME_CANVAS_WIDTH,
              "the number pad would leave the canvas");
/* Landscape's board starts 4px inside the message line's strip (46..62), as
 * it always has: the board is drawn after the message, over rows a font 1
 * line leaves blank. Portrait has the room to keep the two apart. */
static_assert(PORT.gridTop >= 46 + 16, "the portrait board would reach the message line");
/* "Microku solved" is 168px at font 4; "All solved - tap restart" 144px at font 1. */
static_assert(LAND.panelW - 12 >= 168 && PORT.panelW - 12 >= 168, "the solved panel is narrower than its title");
static_assert(LAND.messageW >= 144 && PORT.messageW >= 144, "the message line is narrower than its longest message");
static_assert(PORT.panelX >= 0 && PORT.panelX + PORT.panelW <= GAME_CANVAS_HEIGHT,
              "the solved panel would leave the portrait canvas");
/* Cells this size take a font 4 digit; smaller ones font 2. Landscape's 6x6
 * cells (23) are the only ones under it, as they always were. */
constexpr int16_t FONT4_CELL = 30;
static_assert(LAND.cell6 < FONT4_CELL && LAND.cell4 >= FONT4_CELL && LAND.cell2 >= FONT4_CELL,
              "landscape's digit fonts would change");

}

const char* MicrokuGame::title() const {
    return microkuAppMetadata().title;
}

void MicrokuGame::begin(AppContext& host) {
    stageIndex_ = 0;    solvedThisRun_ = 0;
    bestSize_ = static_cast<uint8_t>(host.getScore(microkuAppMetadata().score->bestKey, 0));
    loadStage(stageIndex_);
    markDirty();
}

/* Worth coming back to once a cell is filled in, or once the 2x2 is behind
 * the player: begin() starts the chain from the 2x2 again, so even a solved
 * 4x4 waiting for its tap is a place that would be lost. The last board
 * solved is not -- its tap goes back to the 2x2, which is what begin() does.
 * The message deadline needs no moving: running out only asks for a repaint. */
Game::Keep MicrokuGame::keepsGame() const {
    if (solved_ && stageIndex_ + 1 >= STAGE_COUNT) {
        return Keep::No;
    }
    if (stageIndex_ > 0) {
        return Keep::Ask;
    }
    const uint8_t total = size_ * size_;
    for (uint8_t i = 0; i < total; ++i) {
        if (!fixed_[i] && board_[i] != 0) {
            return Keep::Ask;
        }
    }
    return Keep::No;
}

void MicrokuGame::loadStage(uint8_t stageIndex) {
    const StageDef& stage = STAGES[stageIndex];
    size_ = stage.size;
    boxRows_ = stage.boxRows;
    boxCols_ = stage.boxCols;
    selected_ = -1;
    solved_ = false;
    message_ = Lang::key("%ux%u puzzle");
    messageUntil_ = millis() + 1600UL;

    const uint8_t total = size_ * size_;
    for (uint8_t i = 0; i < total; ++i) {
        board_[i] = stage.puzzle[i];
        solution_[i] = stage.solution[i];
        fixed_[i] = board_[i] != 0;
    }
}

Rect MicrokuGame::cellRect(uint8_t row, uint8_t col, int16_t w, int16_t h) const {
    const Layout l = layoutFor(w, h);
    const int16_t cell = size_ == 6 ? l.cell6 : (size_ == 4 ? l.cell4 : l.cell2);
    const int16_t gridSize = cell * size_;
    const int16_t startX = (w - gridSize) / 2;
    const int16_t startY = l.gridTop;
    return Rect{static_cast<int16_t>(startX + col * cell), static_cast<int16_t>(startY + row * cell), cell, cell};
}

Rect MicrokuGame::numberRect(uint8_t value, int16_t w, int16_t h) const {
    const Layout l = layoutFor(w, h);
    const int16_t gap = 4;
    const int16_t bw = (w - 16 - gap * (size_ - 1)) / size_;
    return Rect{static_cast<int16_t>(8 + (value - 1) * (bw + gap)), l.padY, bw, l.padH};
}

int8_t MicrokuGame::touchedCell(int16_t x, int16_t y, int16_t w, int16_t h) const {
    for (uint8_t row = 0; row < size_; ++row) {
        for (uint8_t col = 0; col < size_; ++col) {
            if (cellRect(row, col, w, h).contains(x, y, TOUCH_HIT_SLOP)) {
                return static_cast<int8_t>(row * size_ + col);
            }
        }
    }
    return -1;
}

int8_t MicrokuGame::touchedNumber(int16_t x, int16_t y, int16_t w, int16_t h) const {
    for (uint8_t value = 1; value <= size_; ++value) {
        if (numberRect(value, w, h).contains(x, y, TOUCH_HIT_SLOP)) {
            return value;
        }
    }
    return -1;
}

bool MicrokuGame::complete() const {
    const uint8_t total = size_ * size_;
    for (uint8_t i = 0; i < total; ++i) {
        if (board_[i] != solution_[i]) {
            return false;
        }
    }
    return true;
}

void MicrokuGame::advanceAfterSolve(AppContext& host) {
    if (stageIndex_ + 1 < STAGE_COUNT) {
        ++stageIndex_;
        loadStage(stageIndex_);
    } else {
        stageIndex_ = 0;
        solvedThisRun_ = 0;
        loadStage(stageIndex_);
    }
    host.beepOk();
}

void MicrokuGame::update(AppContext& host, const TouchPoint& touch) {
    if (messageUntil_ > 0 && millis() > messageUntil_) {
        messageUntil_ = 0;
        markDirty();
    }

    if (!touch.justPressed) {
        return;
    }

    if (solved_) {
        advanceAfterSolve(host);
        markDirty();
        return;
    }

    Ui::Renderer& tft = host.display();
    const int16_t w = tft.width(), h = tft.height();
    const int8_t cell = touchedCell(touch.x, touch.y, w, h);
    if (cell >= 0) {
        if (!fixed_[cell]) {
            selected_ = cell;
            message_ = Lang::key("Pick a number");
            messageUntil_ = millis() + 1200UL;
            markDirty();
        }
        return;
    }

    const int8_t number = touchedNumber(touch.x, touch.y, w, h);
    if (number < 0 || selected_ < 0) {
        return;
    }

    if (number == solution_[selected_]) {
        board_[selected_] = number;
        selected_ = -1;
        if (complete()) {
            solved_ = true;
            Heard::finished();
            ++solvedThisRun_;
            if (host.saveBestScore(microkuAppMetadata().score->bestKey, size_, false)) {
                bestSize_ = size_;
            }
            message_ = stageIndex_ + 1 < STAGE_COUNT ? Lang::key("Solved - tap next") : Lang::key("All solved - tap restart");
            messageUntil_ = 0;
        } else {
            message_ = Lang::key("Correct");
            messageUntil_ = millis() + 800UL;
        }
        host.beepOk();
    } else {
        message_ = Lang::key("Try again");
        messageUntil_ = millis() + 900UL;
        host.beepError();
    }
    markDirty();
}

void MicrokuGame::renderStatic(AppContext& host) {
    Ui::Renderer& tft = host.display();
    Ui::clear(tft);
    host.drawTopBar(title());
}

void MicrokuGame::renderDynamic(AppContext& host) {
    Ui::Renderer& tft = host.display();
    /* Split mechanically, and only half done.
     *
     * What this saves is the top bar -- a battery read and five glyphs -- and
     * the strip of clear above the content, on every repaint that is not a
     * full one. What it does NOT yet do is leave the question panel alone when
     * only the answer buttons change, which is the win this screen actually
     * has: answering recolours four buttons and rewrites one line, and the
     * question above them does not move.
     *
     * Doing that needs the region cleared below to shrink to the parts that
     * change, and the next-question path to call markFullDirty(). See this
     * screen's entry in docs/RENDER_AUDIT.md before attempting it: the traps
     * are text that gets narrower, things that stop being drawn, and
     * right-aligned text whose stale characters are left at the LEFT end. */
    const int16_t w = tft.width(), h = tft.height();
    const Layout l = layoutFor(w, h);
    tft.fillRect(0, TOP_BAR_HEIGHT, w, h - TOP_BAR_HEIGHT, Ui::bg());

    tft.setTextColor(Ui::text(), Ui::bg());
    tft.setTextDatum(TL_DATUM);
    char line[96];
    snprintf(line, sizeof(line), tr("Board %ux%u"), static_cast<unsigned>(size_), static_cast<unsigned>(size_));
    tft.drawString(line, 8, 34, 2);
    tft.setTextDatum(TR_DATUM);
    if (bestSize_ > 0) {
        snprintf(line, sizeof(line), tr("Best %ux%u"), static_cast<unsigned>(bestSize_),
                 static_cast<unsigned>(bestSize_));
    } else {
        snprintf(line, sizeof(line), "%s", tr("Best --"));
    }
    tft.drawString(line, static_cast<int16_t>(w - 8), 34, 2);
    /* Every message but the puzzle's takes no number, and printf ignores the
     * size it is given then. */
    snprintf(line, sizeof(line), tr(message_), static_cast<unsigned>(size_), static_cast<unsigned>(size_));
    const bool wrong = strcmp(message_, "Try again") == 0;   // the English, as stored
    Ui::drawLabel(tft, Rect{l.messageX, 46, l.messageW, 16}, line, wrong ? RED : Ui::text(), 1,
                  Align::Center);

    for (uint8_t row = 0; row < size_; ++row) {
        for (uint8_t col = 0; col < size_; ++col) {
            const uint8_t index = row * size_ + col;
            const Rect r = cellRect(row, col, w, h);
            const bool selected = selected_ == index;
            const uint16_t fill = selected ? SELECT_FILL : (fixed_[index] ? GIVEN_FILL : USER_FILL);
            tft.fillRect(r.x, r.y, r.w, r.h, fill);
            tft.drawRect(r.x, r.y, r.w, r.h, TFT_DARKGREY);
            if (board_[index] > 0) {
                tft.setTextColor(Ui::readOn(fixed_[index] ? Ui::text() : Ui::warning(), fill), fill);
                tft.setTextDatum(MC_DATUM);
                tft.drawString(String(board_[index]), r.x + r.w / 2, r.y + r.h / 2, r.w >= FONT4_CELL ? 4 : 2);
            }
        }
    }

    const Rect first = cellRect(0, 0, w, h);
    const int16_t cell = first.w;
    const int16_t gridSize = cell * size_;
    for (uint8_t i = 0; i <= size_; ++i) {
        const bool thickCol = i % boxCols_ == 0;
        const bool thickRow = i % boxRows_ == 0;
        const int16_t x = first.x + i * cell;
        const int16_t y = first.y + i * cell;
        /* A box's line is two cells thick, and one line on every panel. */
        if (thickCol) {
            tft.fillCells(x, first.y, 2, gridSize, LINE);
        } else {
            tft.drawFastVLine(x, first.y, gridSize, TFT_DARKGREY);
        }
        if (thickRow) {
            tft.fillCells(first.x, y, gridSize, 2, LINE);
        } else {
            tft.drawFastHLine(first.x, y, gridSize, TFT_DARKGREY);
        }
    }

    for (uint8_t value = 1; value <= size_; ++value) {
        Ui::drawButton(tft, numberRect(value, w, h), String(value), solved_ ? GREEN : BLUE, TFT_DARKGREY, solved_ ? TFT_BLACK : TFT_WHITE, false, l.padFont);
    }

    if (solved_) {
        tft.fillRoundRect(l.panelX, l.panelY, l.panelW, l.panelH, 8, Ui::panel());
        tft.drawRoundRect(l.panelX, l.panelY, l.panelW, l.panelH, 8, Ui::success());
        tft.setTextColor(Ui::readOn(Ui::success(), Ui::panel()), Ui::panel());
        tft.setTextDatum(MC_DATUM);
        tft.drawString(tr("Microku solved"), static_cast<int16_t>(w / 2), l.titleY, 4);
        tft.drawString(stageIndex_ + 1 < STAGE_COUNT ? tr("Tap next") : tr("Tap restart"), static_cast<int16_t>(w / 2), l.lineY, 2);
    }
    tft.setTextDatum(TL_DATUM);
}
