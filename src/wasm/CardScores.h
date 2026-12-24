// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#pragma once

/* A card game's best scores, for the Scores app.
 *
 * A card game keeps its scores in its own folder on the card
 * (wasm/CardGame.h), so Scores shows them only while that card is in: this
 * reads them once as Scores opens, for the player who is active, and a game
 * whose card has gone is simply not read. Nothing of them is kept on the
 * console. */

#if GUME_CARD_GAMES

#include <stdint.h>

class Board;

namespace CardScores {

constexpr uint8_t MAX = 8;

struct Row {
    char title[24];
    uint32_t best;
};

struct List {
    uint8_t count = 0;
    Row rows[MAX];
};

/** The active player's best in each game of the card that has one, in the
 *  shelf's order. Guest has none. Reads the card: call it from begin(),
 *  never from a render. */
void read(Board& board, List& out);

}   // namespace CardScores

#endif  // GUME_CARD_GAMES
