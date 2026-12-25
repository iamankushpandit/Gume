// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#pragma once

#include "engine/Game.h"
#include "ui/Ui.h"
#include "catalog/GameListings.h"

class TicTacToeGame : public AppGame {
public:
    const char* title() const override;
    void begin(AppContext& host) override;
    void update(AppContext& host, const TouchPoint& touch) override;
    /* Two-phase. Placing a mark changes one cell of nine; the board panel and
     * its grid bars are position-indexed constants. See docs/RENDER_AUDIT.md. */
    void renderStatic(AppContext& host) override;
    void renderDynamic(AppContext& host) override;
    Keep keepsGame() const override;
    bool playsInPortrait() const override { return true; }

private:
    void resetBoard();
    char winner() const;
    bool boardFull() const;
    void handleCell(AppContext& host, uint8_t cell);
    void drawMark(Ui::Renderer& tft, uint8_t cell, char mark);
    void loadScores(AppContext& host);

    char cells_[9] = {};
    char turn_ = 'X';
    bool gameOver_ = false;
    /* The English line, one of a fixed set of literals; tr() as it is drawn. */
    const char* message_ = "";
    uint32_t xWins_ = 0;
    uint32_t oWins_ = 0;
    uint32_t draws_ = 0;

    /* What is on the panel. A cell is repainted only when its mark changes,
     * which on this screen means exactly one cell per move. */
    char drawnCells_[9] = {};
    /* The line on the panel, as the English literal it was drawn from: a
     * pointer, so a change is one comparison and nothing is copied. A full
     * repaint (a change of language included) clears it. */
    const char* drawnMessage_ = nullptr;
    uint32_t drawnX_ = 0xFFFFFFFF;
    uint32_t drawnO_ = 0xFFFFFFFF;
    uint32_t drawnD_ = 0xFFFFFFFF;
    bool drawnOver_ = false;
};
