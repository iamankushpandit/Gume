// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#pragma once

#include <stdint.h>

/* The game a player left, and which one the games' arena holds. Pure C++ with no Arduino in it, so the rules below
 * are held by test/host/kept_games_test.cpp rather than by hope.
 *
 * A game is named by its launcher index, which only the
 * firmware's own playable games have. Everything else that can be open -- a
 * system app, the hidden `wasm` entry, a game from a card, whose index is 0xFF
 * -- is never kept here, and every call ignores an index of N or more. It
 * is checked here, once, rather than at each place an index is read: one of
 * those places once forgot, and opening a built-in game after a card game
 * wrote past the end of the table there was then.
 *
 * Only the game the arena holds can be carried on: opening another game builds
 * it in the same bytes, so the one it replaced is forgotten (built()), and what
 * is kept is therefore one game and not a row for each. A screen
 * that is not built in the arena -- a game from a card runs in an instance of
 * its own -- replaces nothing and is not passed to built(), so the game left
 * before it can still be carried on afterwards.
 *
 * How is the answer a game gives (Game::Keep), and How{} must mean "nothing
 * kept". */
namespace KeptGames {

template <typename How, uint8_t N>
class Table {
public:
    static_assert(N < 0xFF, "0xFF is the index of an app that has no entry");

    /* What is kept of the game at index: How{} for any but the one left. */
    How at(uint8_t index) const { return index < N && index == game_ ? how_ : How{}; }

    /* A game was left: what it asked for, whose it was and when. */
    void left(uint8_t index, How how, uint8_t profile, uint8_t epoch, uint32_t nowMs) {
        if (index >= N) return;
        game_ = index;
        how_ = how;
        profile_ = profile;
        epoch_ = epoch;
        leftAtMs_ = nowMs;
    }

    /* What a game left by this player, in this list of players, asked for.
     * One left by anybody else is forgotten: its instance is the same, and
     * the next begin() will end it. */
    How keptFor(uint8_t index, uint8_t profile, uint8_t epoch) {
        if (at(index) != How{} && (profile_ != profile || epoch_ != epoch)) how_ = How{};
        return at(index);
    }

    /* The game is being taken up again: how long it was away, and it is no
     * longer kept. */
    uint32_t take(uint8_t index, uint32_t nowMs) {
        if (index >= N || index != game_) return 0;
        how_ = How{};
        return nowMs - leftAtMs_;
    }

    /* The game at index is being built in the arena, in place of whatever
     * was there. An index outside the table changes nothing. */
    void built(uint8_t index) {
        if (index >= N) return;
        if (game_ != index) how_ = How{};
        arena_ = index;
    }

    /* The game the arena holds, or 0xFF for none. */
    uint8_t arena() const { return arena_; }

    /* Whether building the game at index would end a game that is kept:
     * the arena holds another one, kept for somebody. A screen in front of
     * a game (Carry on?, an invitation) asks that game which way up it is
     * played, and must not build it to ask if this is true. */
    bool keepsAnother(uint8_t index) const {
        return arena_ < N && arena_ != index && at(arena_) != How{};
    }

private:
    uint32_t leftAtMs_ = 0;
    uint8_t game_ = 0xFF;      // the game left last, which the rest is about
    uint8_t profile_ = 0;
    uint8_t epoch_ = 0;
    How how_{};
    uint8_t arena_ = 0xFF;
};

}  // namespace KeptGames
