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

#include "PlayRecord.h"

/* What the record of ordinary play says, in words the administrator can use:
 * how a subject goes, and one thing to do about it.
 *
 * Every suggestion comes from the player's own record, by one of these rules,
 * asked in this order. The first that holds is said; there is one at a time.
 *
 *   Stuck    40 answers or more at one level, two in three right or fewer,
 *            not the game's top level, there for two weeks or more (where the
 *            console has a date), and played in the last two weeks. What to
 *            play instead is the table's (PlayTable.h): first the game that
 *            shows the same thing differently, else the one with smaller
 *            steps, else the game itself, together.
 *   Harder   the subject goes less well than in the player's own weeks
 *            before. The game that fell furthest, together.
 *   Away     the subject was played before and not for two weeks. The game
 *            played last in it is the way back.
 *   Sure     20 answers or more in the last four weeks, 17 in 20 right or
 *            better. The game the table puts next, unless it is played as
 *            much already.
 *   Fine     there is enough to go by, half of it right or more, and none of
 *            the above. Nothing to do.
 *   Little   not enough yet to say anything.
 *   Never    nothing played yet.
 *
 * BETTER, THE SAME, HARDER compare the last two weeks with the six before
 * them, the player with nobody but themself. Points for each answer (harder
 * levels count for more), each game with itself, so that a game begun this
 * week is no step back; 20 answers on both sides, or it is not said; and the
 * fewer the answers, the larger the difference has to be. A game that is won
 * or lost is judged the same way by its wins, from 8 games on both sides.
 *
 * PRACTICE AT ANOTHER LEVEL decides none of these. It is in the numbers of the
 * last four weeks, by itself (View::besideTried), and it counts as having
 * played.
 *
 * A game is named only if this console plays it. If the player has not been
 * given it, the suggestion says to give it, whatever the rule.
 *
 * Pure: test/host/play_insight_test.cpp proves every rule. */
namespace PlayInsight {

constexpr uint8_t RECENT = 2;         // weeks compared with those before
constexpr uint8_t SHOWN = 4;          // weeks the numbers on the screen add up
constexpr uint8_t AWAY_DAYS = 14;
constexpr uint8_t ENOUGH = 20;        // answers
constexpr uint8_t ENOUGH_GAMES = 8;
constexpr uint8_t STUCK_AFTER = 40;

enum class State : uint8_t { Never, Little, Away, Harder, Same, Better, Played };

/* One game of a subject, as this console lists it. */
struct Line {
    const char* id;
    const PlayRecord::Game* game;   // null: never played
};

/* The last four weeks added up, and how it goes. */
struct View {
    State state = State::Never;
    uint8_t weeksAway = 0;          // State::Away
    uint16_t tried = 0;             // answers at the player's own level
    uint16_t right = 0;
    uint16_t besideTried = 0;       // and in Practice at another
    uint16_t besideRight = 0;
    uint16_t games = 0;             // games finished
    uint16_t couldWin = 0;          // of those, against somebody
    uint16_t won = 0;
};

enum class Rule : uint8_t { Stuck, Harder, Away, Sure, Fine, Little, Never };
/* Why the game to play is the one to play. Itself: it is the hard one. */
enum class Why : uint8_t { Itself, Picture, Another, Steps };

struct Tip {
    Rule rule = Rule::Never;
    Why why = Why::Itself;          // Rule::Stuck
    bool give = false;              // the player has not been given `play`
    uint8_t level = 0;              // of `game`: Rule::Stuck
    uint8_t practise = 0;           // the level to pick in `play`'s Practice, or 0
    const char* game = nullptr;     // the game the rule is about
    const char* play = nullptr;     // the game to play
};

enum class Offer : uint8_t { NotHere, NotGiven, Given };
/** Whether a game is played on this console, and is the player's. */
typedef Offer (*Offered)(const char* id, void* ctx);

/** One game's answers or games these four weeks, and nothing else of it. */
View countOf(const PlayRecord::Game* g);

/** The numbers beside the game a suggestion calls hard: a stuck one's at that
 *  level alone, since it was reached; any other's these four weeks. */
View hardOf(const Tip& tip, const PlayRecord::Game* g);

/** A subject's games together. `today` is a day's key, or 0 on a console with
 *  no date; the record has been turned to it (PlayRecord::turnTo()). */
View look(const Line* lines, uint8_t count, uint16_t today);

/** The one suggestion for a subject. */
Tip suggest(const Line* lines, uint8_t count, uint16_t today, Offered offered, void* ctx);

/** The game that goes best these four weeks: three in four right of ten
 *  answers or more, else half won of three games or more. Never `hard`, the
 *  one the suggestion calls hard. Null: none. */
const Line* best(const Line* lines, uint8_t count, const char* hard = nullptr);

/** Of two suggestions, whether `a` is the one to say first. */
inline bool before(const Tip& a, const Tip& b) { return a.rule < b.rule; }

}  // namespace PlayInsight
