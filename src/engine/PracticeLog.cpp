// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

/* See PracticeLog.h. */

#include "PracticeLog.h"

#include <string.h>

namespace Practice {
namespace {

/* Days from 1970-01-01 to a civil date: Howard Hinnant's algorithm, exact for
 * every Gregorian date, no tables, no time zone. */
int32_t daysFromCivil(int y, int m, int d) {
    y -= m <= 2;
    const int32_t era = (y >= 0 ? y : y - 399) / 400;
    const uint32_t yoe = static_cast<uint32_t>(y - era * 400);
    const uint32_t doy = (153u * static_cast<uint32_t>(m + (m > 2 ? -3 : 9)) + 2u) / 5u +
                         static_cast<uint32_t>(d) - 1u;
    const uint32_t doe = yoe * 365u + yoe / 4u - yoe / 100u + doy;
    return era * 146097 + static_cast<int32_t>(doe) - 719468;
}

void civilFromDays(int32_t z, int& y, int& m, int& d) {
    z += 719468;
    const int32_t era = (z >= 0 ? z : z - 146096) / 146097;
    const uint32_t doe = static_cast<uint32_t>(z - era * 146097);
    const uint32_t yoe = (doe - doe / 1460u + doe / 36524u - doe / 146096u) / 365u;
    const uint32_t doy = doe - (365u * yoe + yoe / 4u - yoe / 100u);
    const uint32_t mp = (5u * doy + 2u) / 153u;
    d = static_cast<int>(doy - (153u * mp + 2u) / 5u + 1u);
    m = static_cast<int>(mp < 10u ? mp + 3u : mp - 9u);
    y = static_cast<int>(yoe) + era * 400 + (m <= 2);
}

const int32_t EPOCH = daysFromCivil(2024, 1, 1);

}  // namespace

void reset(Log& log, uint8_t levels) {
    memset(&log, 0, sizeof(log));
    log.magic = MAGIC;
    log.version = VERSION;
    log.levels = levels == 0 ? 1 : (levels > MAX_LEVELS ? MAX_LEVELS : levels);
}

bool valid(const Log& log, uint8_t levels) {
    if (log.magic != MAGIC || log.version != VERSION || log.levels != levels) return false;
    for (uint8_t i = 0; i < MAX_LEVELS; ++i) {
        if (log.level[i].count > DAYS || log.level[i].next >= DAYS) return false;
    }
    return true;
}

uint16_t dateKey(int year, int month, int day) {
    const int32_t n = daysFromCivil(year, month, day) - EPOCH + 1;
    if (n < 1) return 1;
    return n >= SESSION_BIT ? static_cast<uint16_t>(SESSION_BIT - 1) : static_cast<uint16_t>(n);
}

void dateOf(uint16_t key, int& year, int& month, int& day) {
    civilFromDays(EPOCH + static_cast<int32_t>(key & ~SESSION_BIT) - 1, year, month, day);
}

const Day& at(const LevelLog& lvl, uint8_t i) {
    /* Oldest first: once full the oldest is the slot about to be written. */
    const uint8_t start = lvl.count < DAYS ? 0 : lvl.next;
    return lvl.day[(start + i) % DAYS];
}

void add(Log& log, uint8_t level, uint16_t key, bool right, uint16_t tenths) {
    if (level == 0 || level > log.levels || key == 0) return;
    LevelLog& lvl = log.level[level - 1];
    Day* d = nullptr;
    if (lvl.count > 0) {
        Day& newestDay = lvl.day[(lvl.next + DAYS - 1) % DAYS];
        if (newestDay.key == key) d = &newestDay;
    }
    if (d == nullptr) {
        d = &lvl.day[lvl.next];
        *d = Day{key, 0, 0, 0};
        lvl.next = static_cast<uint8_t>((lvl.next + 1) % DAYS);
        if (lvl.count < DAYS) ++lvl.count;
    }
    /* A full day takes no more: counting the time of an answer whose count
     * could not be kept would make the day's pace slower than it was. */
    if (d->tried == 0xFF) return;
    d->tried = static_cast<uint8_t>(d->tried + 1u);
    if (right) d->right = static_cast<uint8_t>(d->right + 1u);
    /* One answer counts for at most MAX_ANSWER_TENTHS: longer than that the
     * player was somewhere else, not thinking. It also means a day's time
     * cannot overflow -- 255 answers of 25.5s is 65,025 tenths. */
    d->tenths = static_cast<uint16_t>(d->tenths + (tenths > MAX_ANSWER_TENTHS ? MAX_ANSWER_TENTHS : tenths));
}

Summary total(const LevelLog& lvl) {
    Summary s;
    for (uint8_t i = 0; i < lvl.count; ++i) {
        const Day& d = at(lvl, i);
        s.right += d.right;
        s.tried += d.tried;
        s.tenths += d.tenths;
    }
    return s;
}

Summary newest(const LevelLog& lvl) {
    Summary s;
    if (lvl.count == 0) return s;
    const Day& d = at(lvl, static_cast<uint8_t>(lvl.count - 1));
    s.right = d.right;
    s.tried = d.tried;
    s.tenths = d.tenths;
    return s;
}

/* Keys sort as stored: dated days by date; sessions after every date by
 * number. Sessions only arise on a device that has never had a date, and a
 * device that later gets one keeps both kinds -- sessions first in its life,
 * dates after -- so sessions are the older for ordering. */
static bool before(uint16_t a, uint16_t b) {
    const bool sa = isSession(a), sb = isSession(b);
    if (sa != sb) return sa;   // sessions come first
    return a < b;
}

uint8_t overall(const Log& log, uint16_t keys[DAYS], Summary sums[DAYS]) {
    /* Two passes, so a day is never counted in part. First the newest DAYS
     * distinct days across every level: a day pushed out is older than all
     * that remain, so it can never come back in. Then every level's results
     * for exactly those days. */
    uint8_t n = 0;
    for (uint8_t L = 0; L < log.levels; ++L) {
        const LevelLog& lvl = log.level[L];
        for (uint8_t i = 0; i < lvl.count; ++i) {
            const uint16_t key = at(lvl, i).key;
            uint8_t j = 0;
            while (j < n && keys[j] != key) ++j;
            if (j < n) continue;
            if (n < DAYS) {
                keys[n++] = key;
                continue;
            }
            uint8_t oldest = 0;
            for (uint8_t k = 1; k < n; ++k) {
                if (before(keys[k], keys[oldest])) oldest = k;
            }
            if (before(keys[oldest], key)) keys[oldest] = key;
        }
    }
    for (uint8_t j = 0; j < n; ++j) sums[j] = Summary{};
    for (uint8_t L = 0; L < log.levels; ++L) {
        const LevelLog& lvl = log.level[L];
        for (uint8_t i = 0; i < lvl.count; ++i) {
            const Day& d = at(lvl, i);
            for (uint8_t j = 0; j < n; ++j) {
                if (keys[j] != d.key) continue;
                sums[j].right += d.right;
                sums[j].tried += d.tried;
                sums[j].tenths += d.tenths;
                break;
            }
        }
    }
    /* Oldest first: an insertion sort over at most thirty. */
    for (uint8_t i = 1; i < n; ++i) {
        const uint16_t k = keys[i];
        const Summary s = sums[i];
        int8_t j = static_cast<int8_t>(i - 1);
        while (j >= 0 && before(k, keys[j])) {
            keys[j + 1] = keys[j];
            sums[j + 1] = sums[j];
            --j;
        }
        keys[j + 1] = k;
        sums[j + 1] = s;
    }
    return n;
}

}  // namespace Practice
