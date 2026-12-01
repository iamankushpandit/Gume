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

/* Practice history: what a player did at each level of a game, day by day.
 *
 * A game with levels climbs a ladder (engine/Course.h) and keeps only the
 * level a player is on. Practice is the other way to play -- the Kumon way: pick
 * any level and do it again, as many times as it takes -- and this is its
 * record. For each level, the last DAYS days the player practised it: how many
 * questions, how many right, and the time they took. The Scores app charts it
 * per level and overall.
 *
 * A day is the device's local date while its clock is set (Clock::synced()).
 * A device whose clock has never been set cannot know the date, so each
 * practice visit counts as a SESSION and is charted as one, numbered rather
 * than dated. Both kinds share the ring and keep their order.
 *
 * Pure data and arithmetic: no storage, no clock, no screen. The runtime
 * (AppRuntimePractice.cpp) keeps one Log per player per game in a DataFiles
 * file, "p<slot>-<game id>", and test/host/practice_log_test.cpp proves this
 * file. Fixed size, whatever the game: twelve levels of thirty days, 2,192
 * bytes, so the file never changes shape and is read in one piece. */
namespace Practice {

constexpr uint8_t DAYS = 30;
constexpr uint8_t MAX_LEVELS = 12;
constexpr uint32_t MAGIC = 0x31435250u;   // "PRC1"
constexpr uint8_t VERSION = 1;

/* A day's key: 0 is empty; days since 2024-01-01 plus one while dated
 * (1..32767, past the year 2100); SESSION_BIT | n for the n-th session of a
 * device with no date. */
constexpr uint16_t SESSION_BIT = 0x8000;

struct Day {
    uint16_t key;
    uint8_t right;
    uint8_t tried;
    uint16_t tenths;   // time spent on those questions, tenths of a second
};

struct LevelLog {
    uint8_t count;     // days kept, 0..DAYS
    uint8_t next;      // where the next new day goes: the oldest once full
    Day day[DAYS];
};

struct Log {
    uint32_t magic;
    uint8_t version;
    uint8_t levels;     // the game's level count, 1..MAX_LEVELS
    uint16_t sessions;  // sessions numbered so far, for a device with no date
    LevelLog level[MAX_LEVELS];
};

/* A log with nothing in it, for a game of `levels` levels. */
void reset(Log& log, uint8_t levels);
/* A log read back from storage is used only if it is this version and this
 * game's shape; anything else is started again rather than misread. */
bool valid(const Log& log, uint8_t levels);

inline bool isSession(uint16_t key) { return (key & SESSION_BIT) != 0; }
uint16_t dateKey(int year, int month, int day);
void dateOf(uint16_t key, int& year, int& month, int& day);

/* One answer at `level` (1-based) on day `key`: added to that level's newest
 * day if it is the same key, else a new day, the oldest dropped once there are
 * DAYS. A day stops at 255 answers rather than wrapping -- plenty to chart --
 * and one answer counts for at most MAX_ANSWER_TENTHS of time, so a day's
 * time cannot overflow either. */
constexpr uint16_t MAX_ANSWER_TENTHS = 255;
static_assert(255u * MAX_ANSWER_TENTHS <= 0xFFFFu, "a full day's time must fit a Day");
void add(Log& log, uint8_t level, uint16_t key, bool right, uint16_t tenths);

/* A level's days, oldest first: i = 0 .. count-1. */
const Day& at(const LevelLog& lvl, uint8_t i);

struct Summary {
    uint32_t right = 0;
    uint32_t tried = 0;
    uint32_t tenths = 0;
    uint8_t percent() const {
        return tried == 0 ? 0 : static_cast<uint8_t>((right * 100 + tried / 2) / tried);
    }
    /* Average time a question, tenths of a second. */
    uint16_t pace() const { return tried == 0 ? 0 : static_cast<uint16_t>(tenths / tried); }
};

/* Every day kept for one level, and the newest day alone. */
Summary total(const LevelLog& lvl);
Summary newest(const LevelLog& lvl);

/* The game overall: every level's days merged by key, oldest first, at most
 * DAYS of them -- the newest DAYS distinct days across all levels. Returns how
 * many it wrote. `keys` and `sums` are the caller's, DAYS long. */
uint8_t overall(const Log& log, uint16_t keys[DAYS], Summary sums[DAYS]);

}  // namespace Practice
