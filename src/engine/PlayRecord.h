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

/* The record of ordinary play: how each game went, week by week, for the
 * administrator's Progress app.
 *
 * One file a player a subject ("p<slot>-prog<subject>", hal/DataFiles.h),
 * five a player, each a fixed size whatever is in it. It holds weekly totals
 * and no answer by itself: how many, how many right, how hard they were --
 * what the rules of engine/PlayInsight.h read and nothing more. Eight weeks;
 * the oldest falls out. When a file has no place
 * for another game, the game played longest ago gives its place up.
 *
 * What it costs, five players with every subject played: 25 files of one 4 KB
 * block each, 100 KB of a board's 448 KB, beside practice's 220 KB at most.
 * NVS, at 20 KB for everything, was never a choice.
 *
 * HARDER LEVELS COUNT FOR MORE. A course moves a player to where about two
 * answers in three are right, so the share that is right hardly moves however
 * much is learned; what moves is the level. A right answer is ten points at a
 * game's first level and twenty at its last, evenly between.
 *
 * PRACTICE AT ANOTHER LEVEL IS KEPT APART. It is played and shown, but sixty
 * easy answers say nothing of how a player does at their own level, so each
 * week has them in two counts of their own.
 *
 * A console that has never had a date cannot tell weeks. It counts PERIODS
 * instead: a new one after PERIOD_ANSWERS answers in the subject. One that has
 * had a date and starts without it -- a board away from its Wi-Fi -- counts
 * into the newest week it knows: no date moves no week.
 *
 * Pure data and arithmetic: no storage, no clock, no screen.
 * test/host/play_record_test.cpp proves it. */
namespace PlayRecord {

constexpr uint8_t WEEKS = 8;
constexpr uint8_t GAMES = 17;       // the fullest subject has 15
constexpr uint32_t MAGIC = 0x31475250u;   // "PRG1"
constexpr uint8_t VERSION = 1;
constexpr uint8_t MOST = 250;       // answers a week a game: counting stops there
constexpr uint16_t PERIOD_ANSWERS = 50;
constexpr uint16_t UNDATED = 0x8000;

/* One game in one week. For finished games `tried` is games, `right` games
 * won and `points` ten for each that could be won or lost. */
struct Week {
    uint8_t tried;
    uint8_t right;
    uint16_t points;    // a finished game's: see above
    uint8_t besideTried;   // answers in Practice at a level not the player's own
    uint8_t besideRight;
};

struct Game {
    uint16_t key;         // GameVisibility::keyOf(id); 0 is an empty place
    uint16_t last;        // the day it was last played (Practice::dateKey), or a period, or
                          // UNDATED | a day: some time after that day
    uint16_t since;       // when this level was reached, in the same way
    uint8_t level;        // the player's own, 0 for a game without levels
    uint8_t levels;
    uint16_t levelTried;  // answers at this level since then
    uint16_t levelRight;
    Week week[WEEKS];     // [0] is this week, [1] the one before
};

struct File {
    uint32_t magic;
    uint8_t version;
    uint8_t spare;
    uint16_t week;        // which week [0] is: weekOf(), or UNDATED | n
    Game game[GAMES];
};

static_assert(sizeof(File) == 8 + GAMES * (12 + WEEKS * 6), "the file has one shape on every platform");

void reset(File& f);
bool valid(const File& f);

/** The week of a day's key (Practice::dateKey): Monday to Sunday, from 1. */
inline uint16_t weekOf(uint16_t day) { return day == 0 ? 0 : static_cast<uint16_t>((day - 1) / 7 + 1); }

/** Which of two `last`s is the newer: some time after a day is later than that
 *  day, and every day is later than a period. */
inline uint32_t order(uint16_t last) { return (last & 0x7FFFu) * 2 + (last >> 15); }

/* When what was gathered is written. A write keeps the frame it is in, so it
 * waits for a pause: never on the frame of an answer, whose sound is starting,
 * but while the next question is read. Leaving the game and going idle write
 * at once, and do not ask here. */
class Pause {
public:
    static constexpr uint8_t ENOUGH = 20;           // answers
    static constexpr uint16_t QUIET_MS = 2000;
    void heard(uint8_t worth, uint32_t now) {
        waiting_ = waiting_ + worth > 255 ? 255 : static_cast<uint8_t>(waiting_ + worth);
        busy_ = now;
    }
    void touched(uint32_t now) { busy_ = now; }
    bool due(uint32_t now) const { return waiting_ >= ENOUGH && static_cast<int32_t>(now - busy_) >= QUIET_MS; }
    void written() { waiting_ = 0; }

private:
    uint32_t busy_ = 0;
    uint8_t waiting_ = 0;
};

/* What a visit gathered for one game at one level, before it is written. */
struct Tally {
    uint16_t key;
    uint8_t level;      // 0 for finished games
    uint8_t levels;
    bool course;        // the player's own level, not one picked to practise
    uint8_t tried;
    uint8_t right;
    uint8_t subject;    // whose file it goes to; add() does not read it
    uint16_t points;
};

/** Points for a right answer at `level` of `levels`: 10 to 20. */
uint8_t pointsAt(uint8_t level, uint8_t levels);

/** Bring the weeks up to `day` (0: no date, which moves nothing in a record
 *  that has had one). */
void turnTo(File& f, uint16_t day);

/** Add a tally. `day` as above. */
void add(File& f, const Tally& t, uint16_t day);

const Game* find(const File& f, uint16_t key);

}  // namespace PlayRecord
