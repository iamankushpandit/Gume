// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#include "PlayRecord.h"

#include <string.h>

namespace PlayRecord {
namespace {

/* `n` new weeks, empty, in front of the ones there are. */
void shift(File& f, uint16_t n) {
    if (n == 0) return;
    if (n > WEEKS) n = WEEKS;
    for (Game& g : f.game) {
        memmove(&g.week[n], &g.week[0], (WEEKS - n) * sizeof(Week));
        memset(&g.week[0], 0, n * sizeof(Week));
    }
}

uint32_t triedThisPeriod(const File& f) {
    uint32_t sum = 0;
    for (const Game& g : f.game) sum += g.week[0].tried + g.week[0].besideTried;
    return sum;
}

/* When something without a date happened: in this period, or after the last day
 * the record knows. */
uint16_t undated(const File& f) {
    if ((f.week & UNDATED) != 0) return f.week;
    uint16_t newest = 0;
    for (const Game& g : f.game) {
        if ((g.last & ~UNDATED) > newest) newest = static_cast<uint16_t>(g.last & ~UNDATED);
    }
    return static_cast<uint16_t>(UNDATED | newest);
}

/* The game's place, or an empty one, or the one played longest ago. */
Game& placeFor(File& f, uint16_t key) {
    Game* oldest = nullptr;
    uint32_t oldestAt = 0;
    for (Game& g : f.game) {
        if (g.key == key) return g;
    }
    for (Game& g : f.game) {
        if (g.key == 0) {
            oldest = &g;
            break;
        }
        const uint32_t at = order(g.last);
        if (oldest == nullptr || at < oldestAt) {
            oldest = &g;
            oldestAt = at;
        }
    }
    memset(oldest, 0, sizeof(*oldest));
    oldest->key = key;
    return *oldest;
}

}  // namespace

void reset(File& f) {
    memset(&f, 0, sizeof(f));
    f.magic = MAGIC;
    f.version = VERSION;
}

bool valid(const File& f) { return f.magic == MAGIC && f.version == VERSION; }

uint8_t pointsAt(uint8_t level, uint8_t levels) {
    if (levels < 2 || level < 1) return 10;
    if (level > levels) level = levels;
    return static_cast<uint8_t>(10 + (10 * (level - 1) + (levels - 1) / 2) / (levels - 1));
}

void turnTo(File& f, uint16_t day) {
    if (day == 0) {
        if (f.week == 0) {
            f.week = UNDATED | 1;
        } else if ((f.week & UNDATED) != 0 && triedThisPeriod(f) >= PERIOD_ANSWERS && f.week != 0xFFFF) {
            shift(f, 1);
            ++f.week;
        }
        return;
    }
    const uint16_t week = weekOf(day);
    if (f.week == 0) {
        f.week = week;
    } else if ((f.week & UNDATED) != 0) {
        shift(f, 1);
        f.week = week;
    } else if (week > f.week) {
        shift(f, static_cast<uint16_t>(week - f.week));
        f.week = week;
    } else if (f.week - week > WEEKS) {
        /* The date was far ahead and has been put right. A little behind is a
         * clock corrected, and counts in the newest week. */
        shift(f, 1);
        f.week = week;
    }
}

void add(File& f, const Tally& t, uint16_t day) {
    if (t.key == 0 || t.tried == 0) return;
    turnTo(f, day);
    const uint16_t now = day != 0 ? day : undated(f);
    Game& g = placeFor(f, t.key);
    g.last = now;
    if (t.level != 0) {
        if (g.level == 0) g.levels = t.levels;
        if (t.course && (t.level != g.level || t.levels != g.levels)) {
            g.level = t.level;
            g.levels = t.levels;
            g.since = now;
            g.levelTried = 0;
            g.levelRight = 0;
        }
        if (t.level == g.level && t.levels == g.levels) {
            const uint32_t tried = static_cast<uint32_t>(g.levelTried) + t.tried;
            if (tried <= 0xFFFF) {
                g.levelTried = static_cast<uint16_t>(tried);
                g.levelRight = static_cast<uint16_t>(g.levelRight + t.right);
            }
        }
    }
    Week& w = g.week[0];
    if (t.level != 0 && (t.level != g.level || t.levels != g.levels)) {
        if (w.besideTried + t.tried > MOST) return;
        w.besideTried = static_cast<uint8_t>(w.besideTried + t.tried);
        w.besideRight = static_cast<uint8_t>(w.besideRight + t.right);
        return;
    }
    if (w.tried + t.tried > MOST) return;   // plenty to go by; never wraps
    w.tried = static_cast<uint8_t>(w.tried + t.tried);
    w.right = static_cast<uint8_t>(w.right + t.right);
    w.points = static_cast<uint16_t>(w.points + t.points);
}

const Game* find(const File& f, uint16_t key) {
    for (const Game& g : f.game) {
        if (g.key == key && key != 0) return &g;
    }
    return nullptr;
}

}  // namespace PlayRecord
