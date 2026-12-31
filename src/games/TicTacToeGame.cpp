// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#include "TicTacToeGame.h"
#include "engine/Heard.h"
#include "engine/AppRegistry.h"
#include "ui/Lang.h"
#include "ui/Stops.h"

using Lang::tr;
using Lang::trc;

namespace {
constexpr Rect RESET_BUTTON{8, 34, 74, 28};
constexpr uint16_t BLUE = 0x049F;

/* Two layouts, one per canvas (Game::playsInPortrait()): landscape is the one
 * this screen always had, number for number. Portrait keeps Reset and the
 * tally on the top row, gives whose turn it is a line of its own under them
 * at font 4, and the board the full width below that: 68px squares, where
 * landscape has 56. Every draw and every hit test asks layoutFor() with the
 * canvas it has now, so a device pivoted mid-game redraws the same marks. */
struct Layout {
    Rect board;
    Rect message;
    uint8_t messageFont;
    int16_t tallyW;            // the tally's clear box, leftward from w - 8
};

constexpr Layout layoutFor(int16_t w, int16_t h) {
    return h > w
        ? Layout{Rect{static_cast<int16_t>((w - 204) / 2), 104, 204, 204},
                 Rect{10, 68, static_cast<int16_t>(w - 20), 28}, 4,
                 138}
        : Layout{Rect{76, 68, 168, 168},
                 Rect{87, 36, 84, 24}, 2,
                 138};
}

constexpr Layout LAND = layoutFor(GAME_CANVAS_WIDTH, GAME_CANVAS_HEIGHT);
constexpr Layout PORT = layoutFor(GAME_CANVAS_HEIGHT, GAME_CANVAS_WIDTH);
/* The board's panel is drawn 4px outside it. */
static_assert(LAND.board.y + LAND.board.h + 4 <= GAME_CANVAS_HEIGHT &&
                  PORT.board.y + PORT.board.h + 4 <= GAME_CANVAS_WIDTH,
              "the board would leave the canvas");
static_assert(PORT.board.x >= 4 && PORT.board.x + PORT.board.w + 4 <= GAME_CANVAS_HEIGHT,
              "the portrait board is wider than the canvas");
static_assert(PORT.message.y >= RESET_BUTTON.y + RESET_BUTTON.h + Ui::BUTTON_SHADOW_DY &&
                  PORT.board.y - 4 >= PORT.message.y + PORT.message.h,
              "the portrait turn line would meet Reset or the board");
/* The longest message in any language is French's "Au tour de X", 137px at
 * font 4 and 81px at font 2; the tally at its widest, three numbers of three
 * digits in Hindi, 135px at font 1. The message stands between Reset and the
 * tally's box, or the box, cleared after it, takes its end away: the mark of
 * the player whose turn it is. */
static_assert(LAND.message.w >= 81 && PORT.message.w >= 137, "the turn line is narrower than its text");
static_assert(LAND.tallyW >= 135 && PORT.tallyW >= 135, "the tally's box is narrower than the tally");
static_assert(LAND.message.x >= RESET_BUTTON.x + RESET_BUTTON.w + 4 &&
                  LAND.message.x + LAND.message.w <= GAME_CANVAS_WIDTH - 8 - LAND.tallyW,
              "the turn line meets Reset or the tally");
static_assert(GAME_CANVAS_HEIGHT - 8 - PORT.tallyW >= RESET_BUTTON.x + RESET_BUTTON.w + 4,
              "the portrait tally would reach Reset");
static_assert(LAND.board.w % 3 == 0 && PORT.board.w % 3 == 0, "the board is not three equal squares");
constexpr uint16_t RED = 0xD8A7;
constexpr uint16_t YELLOW = 0xFEC0;

}

const char* TicTacToeGame::title() const {
    return ticTacToeAppMetadata().title;
}

void TicTacToeGame::begin(AppContext& host) {
    loadScores(host);
    resetBoard();
    markDirty();
}

/* A game with a mark on the board and no result yet. X always goes first, so
 * an X anywhere is a mark anywhere. A finished game is not kept: its tally is
 * already stored, and its board is only waiting to be cleared. */
Game::Keep TicTacToeGame::keepsGame() const {
    if (gameOver_) {
        return Keep::No;
    }
    for (const char cell : cells_) {
        if (cell == 'X') {
            return Keep::Ask;
        }
    }
    return Keep::No;
}

void TicTacToeGame::loadScores(AppContext& host) {
    xWins_ = host.getScore("tttX", 0);
    oWins_ = host.getScore("tttO", 0);
    draws_ = host.getScore("tttDraw", 0);
}

void TicTacToeGame::resetBoard() {
    for (char& cell : cells_) {
        cell = ' ';
    }
    turn_ = 'X';
    gameOver_ = false;
    message_ = Lang::key("X turn");
    /* A layout change, and it lives here rather than at the call sites so that
     * no future caller can clear the board and forget. Every mark comes off,
     * which is the one thing renderDynamic() cannot do -- it only ever ADDS a
     * mark to an empty cell -- and the red game-over outline has to go too. */
    markFullDirty();
}

char TicTacToeGame::winner() const {
    static constexpr uint8_t lines[8][3] = {
        {0, 1, 2}, {3, 4, 5}, {6, 7, 8},
        {0, 3, 6}, {1, 4, 7}, {2, 5, 8},
        {0, 4, 8}, {2, 4, 6},
    };
    for (const auto& line : lines) {
        const char a = cells_[line[0]];
        if (a != ' ' && a == cells_[line[1]] && a == cells_[line[2]]) {
            return a;
        }
    }
    return ' ';
}

bool TicTacToeGame::boardFull() const {
    for (const char cell : cells_) {
        if (cell == ' ') {
            return false;
        }
    }
    return true;
}

void TicTacToeGame::handleCell(AppContext& host, uint8_t cell) {
    if (cell >= 9 || cells_[cell] != ' ') {
        return;
    }
    if (gameOver_) {
        resetBoard();
        return;
    }

    cells_[cell] = turn_;
    char win = winner();
    if (win != ' ') {
        message_ = win == 'X' ? Lang::key("X wins") : Lang::key("O wins");
        if (win == 'X') {
            host.setScore("tttX", ++xWins_);
        } else {
            host.setScore("tttO", ++oWins_);
        }
        gameOver_ = true;
        Heard::finished();
        host.pulseRgb(0, 255, 40, 450);
        host.playSound(Sound::Victory);
        markDirty();
        return;
    }
    if (boardFull()) {
        message_ = Lang::key("Draw game");
        host.setScore("tttDraw", ++draws_);
        gameOver_ = true;
        Heard::finished();
        /* Both players are human here, so there is no losing side to console
         * -- but a full board with no winner is still the game ending without
         * anyone getting what they came for, and the falling cue is the only
         * one that says so. */
        host.playSound(Sound::GameOver);
        markDirty();
        return;
    }

    turn_ = turn_ == 'X' ? 'O' : 'X';
    message_ = turn_ == 'X' ? Lang::key("X turn") : Lang::key("O turn");
    /* A mark going down. Nine of these a game, alternating between two
     * players, so it is the click and nothing more. */
    host.playSound(Sound::Tap);
    markDirty();
}

void TicTacToeGame::update(AppContext& host, const TouchPoint& touch) {
    if (!touch.justPressed) {
        return;
    }
    if (RESET_BUTTON.contains(touch.x, touch.y, TOUCH_HIT_SLOP)) {
        resetBoard();
        host.playSound(Sound::Select);
        markDirty();
        return;
    }
    Ui::Renderer& tft = host.display();
    const Rect board = layoutFor(tft.width(), tft.height()).board;
    if (!board.contains(touch.x, touch.y, TOUCH_HIT_SLOP)) {
        return;
    }
    const int16_t cellSize = board.w / 3;
    const uint8_t col = constrain((touch.x - board.x) / cellSize, 0, 2);
    const uint8_t row = constrain((touch.y - board.y) / cellSize, 0, 2);
    handleCell(host, static_cast<uint8_t>(row * 3 + col));
}

void TicTacToeGame::drawMark(Ui::Renderer& tft, uint8_t cell, char mark) {
    if (mark == ' ') {
        return;
    }
    const Rect board = layoutFor(tft.width(), tft.height()).board;
    const int16_t cellSize = board.w / 3;
    const int16_t x = board.x + (cell % 3) * cellSize;
    const int16_t y = board.y + (cell / 3) * cellSize;
    const uint16_t color = mark == 'X' ? RED : BLUE;
    if (mark == 'X') {
        tft.drawLine(x + 14, y + 14, x + cellSize - 14, y + cellSize - 14, color);
        tft.drawLine(x + 15, y + 14, x + cellSize - 13, y + cellSize - 14, color);
        tft.drawLine(x + cellSize - 14, y + 14, x + 14, y + cellSize - 14, color);
        tft.drawLine(x + cellSize - 15, y + 14, x + 13, y + cellSize - 14, color);
    } else {
        tft.drawCircle(x + cellSize / 2, y + cellSize / 2, cellSize / 2 - 13, color);
        tft.drawCircle(x + cellSize / 2, y + cellSize / 2, cellSize / 2 - 12, color);
    }
}

void TicTacToeGame::renderStatic(AppContext& host) {
    Ui::Renderer& tft = host.display();
    Ui::clear(tft);
    host.drawTopBar(title());
    Ui::drawButton(tft, RESET_BUTTON, trc("a button", "Reset"), YELLOW, Ui::outline(), TFT_BLACK);

    /* The board and its grid bars. Their rects come from the layout and their
     * colours are constants -- neither depends on what has been played. */
    const Rect board = layoutFor(tft.width(), tft.height()).board;
    tft.fillRoundRect(board.x - 4, board.y - 4, board.w + 8,
                      board.h + 8, 8, Ui::panel());
    const int16_t cellSize = board.w / 3;
    /* Each cell a fill and an outline of one rectangle, both in the board's
     * own colour and clear of the bars, so nothing on the panel changes: that
     * pair is what the d-pad's selector stops at. */
    for (uint8_t i = 0; i < 9; ++i) {
        const int16_t cx = static_cast<int16_t>(board.x + (i % 3) * cellSize + 2);
        const int16_t cy = static_cast<int16_t>(board.y + (i / 3) * cellSize + 2);
        tft.fillRect(cx, cy, cellSize - 4, cellSize - 4, Ui::panel());
        tft.drawRect(cx, cy, cellSize - 4, cellSize - 4, Ui::panel());
    }
    /* The d-pad starts on the first square, not on Reset, which clears a
     * game coming back from Carry on? (issue 176). A square already played
     * takes no mark, so an OK too many there does nothing. */
    Ui::setNextStop(tft, Rect{static_cast<int16_t>(board.x + 2), static_cast<int16_t>(board.y + 2),
                              static_cast<int16_t>(cellSize - 4), static_cast<int16_t>(cellSize - 4)});
    for (uint8_t i = 1; i < 3; ++i) {
        tft.fillRect(board.x + i * cellSize - 2, board.y, 4, board.h, TFT_DARKGREY);
        tft.fillRect(board.x, board.y + i * cellSize - 2, board.w, 4, TFT_DARKGREY);
    }

    for (uint8_t i = 0; i < 9; ++i) {
        drawnCells_[i] = ' ';
    }
    drawnMessage_ = nullptr;
    drawnX_ = 0xFFFFFFFF;
    drawnO_ = 0xFFFFFFFF;
    drawnD_ = 0xFFFFFFFF;
    drawnOver_ = false;
}

void TicTacToeGame::renderDynamic(AppContext& host) {
    Ui::Renderer& tft = host.display();
    const int16_t w = tft.width();
    const Layout l = layoutFor(w, tft.height());
    const Rect board = l.board;

    /* One cell per move. A mark is only ever ADDED to an empty cell -- the
     * board is never cleared in play, only by Reset, which is a full repaint --
     * so a changed cell never needs erasing first. */
    for (uint8_t i = 0; i < 9; ++i) {
        if (cells_[i] == drawnCells_[i]) {
            continue;
        }
        drawMark(tft, i, cells_[i]);
        drawnCells_[i] = cells_[i];
    }

    /* "X turn" -> "Draw game" -> "O wins" are different lengths, and drawLabel
     * paints only what it draws, so the box is cleared first. */
    if (message_ != drawnMessage_) {
        tft.fillRect(l.message.x, l.message.y, l.message.w, l.message.h, Ui::bg());
        Ui::drawLabel(tft, l.message, tr(message_), Ui::text(), l.messageFont, Align::Center);
        drawnMessage_ = message_;
    }

    /* TR_DATUM, so it grows leftwards: "X 10  O 9  D 2" -> "X 0  O 0  D 0"
     * would leave its old left-hand end behind. The rect is measured leftward
     * from the right margin. */
    if (xWins_ != drawnX_ || oWins_ != drawnO_ || draws_ != drawnD_) {
        tft.fillRect(static_cast<int16_t>(w - 8 - l.tallyW), 38, l.tallyW, 12, Ui::bg());
        tft.setTextColor(Ui::text(), Ui::bg());
        tft.setTextDatum(TR_DATUM);
        char scoreBuf[96];
        snprintf(scoreBuf, sizeof(scoreBuf), tr("X %u  O %u  D %u"),
                 static_cast<unsigned>(xWins_), static_cast<unsigned>(oWins_),
                 static_cast<unsigned>(draws_));
        tft.drawString(scoreBuf, static_cast<int16_t>(w - 8), 40, 1);
        tft.setTextDatum(TL_DATUM);
        drawnX_ = xWins_;
        drawnO_ = oWins_;
        drawnD_ = draws_;
    }

    /* Drawn once. Reset is a full repaint, so it never needs taking off. */
    if (gameOver_ && !drawnOver_) {
        tft.drawRoundRect(board.x - 4, board.y - 4, board.w + 8,
                          board.h + 8, 8, RED);
        drawnOver_ = true;
    }
}
