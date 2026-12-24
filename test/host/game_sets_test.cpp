// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

// Host-side test of the sets a player's games are given in
// (src/engine/GameSets.h), which are the first-time setup's buttons: every
// game, a subject at a time, and Scores and the other apps.
//
// Above all, no button gives a game from a card. A tick on one is the
// administrator's approval of its file, so it is given by name or not at
// all. Every set is pressed both ways on every kind of list a player can
// have -- nothing set, everything shown, everything hidden, a card's games
// given or refused by name -- with no card in, one game on it and a dozen,
// wherever in the list they stand; and what the player had for each of the
// card's games is the same after the press as before it.
//
//   g++ -std=c++17 -O2 -Wall -Wextra -Isrc test/host/game_sets_test.cpp src/engine/GameSubjects.cpp -o /tmp/game_sets && /tmp/game_sets

#include <algorithm>
#include <cstdio>
#include <cstring>
#include <vector>

#include "engine/GameSets.h"

#define CHECK(cond, ...)                                             \
    do {                                                             \
        ++checks;                                                    \
        if (!(cond)) {                                               \
            std::printf("FAILED line %d: %s: ", __LINE__, #cond);    \
            std::printf(__VA_ARGS__);                                \
            std::printf("\n");                                       \
            ++failures;                                              \
        }                                                            \
    } while (0)

static int checks = 0;
static int failures = 0;

using GameSets::Entry;
using GameSets::Kind;
using GameSubjects::Subject;
using GameVisibility::Table;
using GameVisibility::keyOf;

/* A few of the console's own games, some in every subject; the system apps
 * the administrator can give; and a card's games, whose ids are anybody's. */
static const char* const GAMES[] = {"counting", "math",   "trace", "spanish", "flags",
                                    "space",    "memory", "maze",  "chess",   "ludo"};
static const char* const APPS[] = {"about", "expansions", "nearby", "profiles", "scores"};
static const char* const CARD[] = {"tapsquare", "ant_storm", "star_hop", "tide_pool",
                                   "kite_day",  "moon_mine", "owl_post", "hill_run",
                                   "snow_cat",  "pond_life", "drum_kit", "rail_yard"};

static std::vector<Entry> listOf(size_t cardGames) {
    std::vector<Entry> list;
    for (const char* id : GAMES) list.push_back({Kind::Game, id, true});
    for (const char* id : APPS) list.push_back({Kind::App, id, false});
    for (size_t i = 0; i < cardGames; ++i) list.push_back({Kind::CardGame, CARD[i], false});
    return list;
}

/* The console's own lists put the card's games last. A set must not depend
 * on it, so they are also tried first and in among the rest. */
static std::vector<std::vector<Entry>> lists() {
    std::vector<std::vector<Entry>> all;
    for (const size_t n : {size_t{0}, size_t{1}, size_t{3}, std::size(CARD)}) {
        std::vector<Entry> list = listOf(n);
        all.push_back(list);
        std::reverse(list.begin(), list.end());
        all.push_back(list);
        std::rotate(list.begin(), list.begin() + static_cast<long>(list.size() / 2), list.end());
        all.push_back(list);
    }
    return all;
}

static bool shown(const Table& t, const Entry& e) { return t.shown(keyOf(e.id), e.byDefault); }

/* What a player may have before the press. */
static std::vector<Table> tables(const std::vector<Entry>& list) {
    std::vector<Table> all(1);   // nothing set: every entry at its default
    Table everything, nothing, given, refused, odd;
    bool flip = false;
    for (const Entry& e : list) {
        (void)everything.set(keyOf(e.id), true);
        (void)nothing.set(keyOf(e.id), false);
        if (e.kind == Kind::CardGame) {
            (void)given.set(keyOf(e.id), true);
            (void)refused.set(keyOf(e.id), false);
        }
        if ((flip = !flip)) (void)odd.set(keyOf(e.id), !e.byDefault);
    }
    for (const Table& t : {everything, nothing, given, refused, odd}) all.push_back(t);
    return all;
}

static void pressEverySetEveryWay() {
    for (const std::vector<Entry>& list : lists()) {
        const uint8_t count = static_cast<uint8_t>(list.size());
        const auto at = [&list](uint8_t i) { return list[i]; };
        for (const Table& before : tables(list)) {
            /* Past the last set as well: a number that is no set does nothing. */
            for (unsigned s = 0; s <= 0xFF; ++s) {
                const uint8_t set = static_cast<uint8_t>(s);
                for (const bool on : {true, false}) {
                    Table after = before;
                    GameSets::give(after, set, on, count, at);
                    for (const Entry& e : list) {
                        if (e.kind == Kind::CardGame) {
                            CHECK(after.has(keyOf(e.id)) == before.has(keyOf(e.id)) &&
                                      shown(after, e) == shown(before, e),
                                  "set %u, pressed %s, reached the card's %s", s, on ? "on" : "off",
                                  e.id);
                        } else if (GameSets::holds(set, e)) {
                            CHECK(shown(after, e) == on, "set %u left %s as it was", s, e.id);
                        } else {
                            CHECK(shown(after, e) == shown(before, e), "set %u moved %s", s, e.id);
                        }
                    }
                }
            }
        }
    }
}

/* Every game is in All games and in its subject; every app in Scores and
 * other apps; nothing is anywhere else. */
static void whatEachSetHolds() {
    CHECK(GameSets::COUNT == 2 + GameSubjects::COUNT, "%u sets", GameSets::COUNT);
    bool subjects[GameSubjects::COUNT] = {};
    for (const Entry& e : listOf(std::size(CARD))) {
        unsigned in = 0;
        for (unsigned s = 0; s <= 0xFF; ++s) in += GameSets::holds(static_cast<uint8_t>(s), e) ? 1 : 0;
        switch (e.kind) {
            case Kind::Game: {
                const uint8_t subject = static_cast<uint8_t>(GameSubjects::of(e.id));
                subjects[subject] = true;
                CHECK(in == 2, "%s is in %u sets", e.id, in);
                CHECK(GameSets::holds(GameSets::ALL, e), "%s", e.id);
                CHECK(GameSets::holds(static_cast<uint8_t>(GameSets::SUBJECTS + subject), e), "%s",
                      e.id);
                break;
            }
            case Kind::App:
                CHECK(in == 1 && GameSets::holds(GameSets::APPS, e), "%s is in %u sets", e.id, in);
                break;
            case Kind::CardGame:
                CHECK(in == 0, "the card's %s is in %u sets", e.id, in);
                break;
        }
    }
    for (uint8_t s = 0; s < GameSubjects::COUNT; ++s) CHECK(subjects[s], "subject %u untried", s);
}

/* What a button says -- "3 of 5" -- counts what it gives and nothing else, so
 * a new card game never makes a full set look part given. */
static void whatAButtonSays() {
    for (const std::vector<Entry>& list : lists()) {
        const uint8_t count = static_cast<uint8_t>(list.size());
        const auto at = [&list](uint8_t i) { return list[i]; };
        Table t;
        GameSets::Tally apps = GameSets::tally(t, GameSets::APPS, count, at);
        CHECK(apps.total == std::size(APPS) && apps.shown == 0 && apps.state() == 0, "%u of %u",
              apps.shown, apps.total);
        (void)t.set(keyOf("scores"), true);
        apps = GameSets::tally(t, GameSets::APPS, count, at);
        CHECK(apps.shown == 1 && apps.state() == 1, "%u of %u", apps.shown, apps.total);
        GameSets::give(t, GameSets::APPS, true, count, at);
        apps = GameSets::tally(t, GameSets::APPS, count, at);
        CHECK(apps.shown == apps.total && apps.state() == 2, "%u of %u", apps.shown, apps.total);

        const GameSets::Tally games = GameSets::tally(t, GameSets::ALL, count, at);
        CHECK(games.total == std::size(GAMES) && games.state() == 2, "%u of %u", games.shown,
              games.total);
    }
}

int main() {
    pressEverySetEveryWay();
    whatEachSetHolds();
    whatAButtonSays();
    std::printf("game_sets_test: %d checks, %d failures\n", checks, failures);
    return failures == 0 ? 0 : 1;
}
