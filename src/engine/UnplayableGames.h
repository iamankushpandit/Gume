// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#pragma once

#include <cstdint>

/* The games this console cannot play, and whether the launcher shows them
 * (issue 465). They are shown dimmed unless the administrator hides them in
 * Settings; hidden, they are off the launcher, and so out of its letters, its
 * page count and its search. A player's list of games goes on naming them,
 * with their ticks as they were. Pure: test/host/unplayable_games_test.cpp. */
namespace UnplayableGames {

/* Whether the launcher lists a game that is `playedHere` or not. */
constexpr bool listed(bool playedHere, bool unplayableShown) { return playedHere || unplayableShown; }

/* Which of `N` entries are not played here, worked out once. The answer never
 * moves while the program runs, and the launcher asks it of every entry for
 * every tile, too often to go through the tables of needs each time. */
template <uint8_t N>
class Known {
public:
    template <typename PlayedHere>
    void learn(PlayedHere playedHere) {
        if (learnt_) return;
        learnt_ = true;
        for (uint8_t i = 0; i < N; ++i) {
            if (playedHere(i)) continue;
            bits_[i / 8] = static_cast<uint8_t>(bits_[i / 8] | (1u << (i % 8)));
            any_ = true;
        }
    }
    bool holds(uint8_t i) const { return i < N && (bits_[i / 8] >> (i % 8) & 1u) != 0; }
    bool any() const { return any_; }

private:
    uint8_t bits_[(N + 7) / 8] = {};
    bool learnt_ = false;
    bool any_ = false;
};

}   // namespace UnplayableGames
