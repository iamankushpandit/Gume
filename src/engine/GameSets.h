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

#include "../hal/GameVisibility.h"
#include "GameSubjects.h"

/* The sets a player's games list is given in, a press each: every game, one
 * set a subject, and the system apps that are the administrator's to give.
 * The first-time setup's buttons are these (SetupPlayers.cpp), and nothing
 * else on the console gives more than one thing at once.
 *
 * A game from a card is in no set. Ticking one is more than showing it: the
 * runtime takes the tick for the administrator's approval of the file on
 * that card, and keeps its SHA-256 from the next frame on (wasm/CardGrant.h).
 * So a card's games are given by name -- One by one in the setup, the games
 * list in Profiles, or `game <slot> <id> on` over the cable -- and never by
 * a button that names none of them. "Scores and other apps" once meant
 * "whatever is not one of our games", and approved every file on the card in
 * one press. No set takes a card's game away either, or counts it, so what
 * a button says it has given is what it gave.
 *
 * What an entry is comes from the caller, which asks the shelf itself; its
 * place in the list says nothing. Pure, and pressed in every way there is by
 * test/host/game_sets_test.cpp. */
namespace GameSets {

enum class Kind : uint8_t { Game, App, CardGame };

/** One entry of a player's games list. */
struct Entry {
    Kind kind;
    const char* id;
    bool byDefault;   // what a player with no setting for it sees
};

constexpr uint8_t ALL = 0;
constexpr uint8_t SUBJECTS = 1;   // the first subject; the others follow it
constexpr uint8_t APPS = SUBJECTS + GameSubjects::COUNT;
constexpr uint8_t COUNT = APPS + 1;

/** Whether a press on `set` gives, takes or counts this entry. */
inline bool holds(uint8_t set, const Entry& e) {
    switch (e.kind) {
        case Kind::CardGame: return false;
        case Kind::App:      return set == APPS;
        case Kind::Game:     break;
    }
    if (set == ALL) return true;
    return set >= SUBJECTS && set < APPS &&
           static_cast<uint8_t>(GameSubjects::of(e.id)) == set - SUBJECTS;
}

/** How many of a set a player sees, out of how many. */
struct Tally {
    uint8_t shown = 0;
    uint8_t total = 0;

    /** None, some or all of it: a toggle's three looks. */
    uint8_t state() const { return shown == 0 ? 0 : shown < total ? 1 : 2; }
};

/* `at(i)` is the list's i-th entry, for i below `count`. */
template <typename At>
Tally tally(const GameVisibility::Table& table, uint8_t set, uint8_t count, At at) {
    Tally t;
    for (uint8_t i = 0; i < count; ++i) {
        const Entry e = at(i);
        if (!holds(set, e)) continue;
        ++t.total;
        if (table.shown(GameVisibility::keyOf(e.id), e.byDefault)) ++t.shown;
    }
    return t;
}

/** The whole set shown, or the whole set hidden. */
template <typename At>
void give(GameVisibility::Table& table, uint8_t set, bool shown, uint8_t count, At at) {
    for (uint8_t i = 0; i < count; ++i) {
        const Entry e = at(i);
        if (holds(set, e)) (void)table.set(GameVisibility::keyOf(e.id), shown);
    }
}

}   // namespace GameSets
