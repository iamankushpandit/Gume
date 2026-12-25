// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#pragma once

#if GUME_CARD_GAMES

#include "engine/Game.h"
#include "ui/Lang.h"
#include "ui/Ui.h"

/*
 * Expansions: what the card that is in has brought.
 *
 * A list, and nothing more: the games found on the card (or sent to this
 * console's own storage), with whether this console plays it -- and, for
 * the administrator, which of them wait to be given. It launches
 * none of them -- a game is played from its launcher tile, by whoever the
 * administrator gave it to. Pressing a row opens the Compatibility screen
 * for that game, the same one a dimmed launcher tile opens, which says what
 * the game needs and what this console gives; its OK comes back here.
 *
 * The administrator's by default, like About and Scores: another player has
 * it only once it is ticked in their games list, and then lists only the
 * card's games that player was given (WasmShelf::givenTo()). The
 * administrator sees every one.
 *
 * It lays out against the panel it is on. It keeps nothing but the page it
 * is on, and reads the shelf (wasm/WasmShelf.h) each time it draws.
 */
class ExpansionsApp : public Game {
public:
    const char* title() const override { return Lang::key("Expansions"); }
    void begin(GameHost& host) override;
    void update(GameHost& host, const TouchPoint& touch) override;
    void renderStatic(GameHost& host) override;
    Keep keepsGame() const override { return Keep::No; }

private:
    uint8_t page_ = 0;
    uint32_t seen_ = 0;     // the shelf's generation when this was drawn
};

ExpansionsApp& expansionsApp();

#endif  // GUME_CARD_GAMES
