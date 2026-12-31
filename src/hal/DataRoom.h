// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#pragma once

#include <stddef.h>
#include <stdint.h>
#include <string.h>

/* Is there room for another of the players' records, and which goes if not
 * (issue 442).
 *
 * The records are files on a board's 448 KB data partition (DataFiles.h). The
 * file system there must never be left to find out for itself that it is
 * full, so DataFilesEsp32.cpp asks here before it writes.
 *
 * Room is counted in blocks, because that is how it is given out: a file has
 * whole ones to itself, and a file being replaced stands beside its successor
 * until that is whole. The blocks left over are the file system's own, for
 * its lists of names, which it moves and splits as it goes:
 *
 *   a new record leaves RESERVE free, and
 *   one that is kept already is written again down to AGAIN, so new ones can
 *   never take the place the kept ones are written in.
 *
 * WHAT IS GIVEN UP. Where a record has no room, the record written longest
 * ago goes, whoever's it is, and then the next, until there is. Nothing goes
 * for a record that would have no room even so: that one is refused and
 * everything kept stays. Files that are no player's are never touched.
 *
 * Pure: no storage, no clock. test/host/data_room_test.cpp proves it. */
namespace DataRoom {

constexpr uint32_t BLOCK = 4096;
constexpr uint32_t RESERVE = 8;
constexpr uint32_t AGAIN = 4;

/* The most blocks a file of `len` bytes takes. Its blocks hold the way to one
 * another too: fewer than eight bytes each. */
constexpr uint32_t blocksFor(size_t len) { return static_cast<uint32_t>(len / (BLOCK - 8)) + 1; }

/* How many blocks too few are free; 0 is room enough. */
constexpr uint32_t shortBy(uint32_t used, uint32_t total, size_t len, bool again) {
    const uint32_t need = blocksFor(len) + (again ? AGAIN : RESERVE);
    const uint32_t free = used < total ? total - used : 0;
    return need > free ? need - free : 0;
}

/* A player's, by its name: "p<slot>-<anything>". */
inline bool isRecord(const char* name) {
    return name[0] == 'p' && name[1] >= '0' && name[1] <= '9' && name[2] == '-';
}

/* Half of a write that a power cut ended. */
inline bool isHalf(const char* name) {
    const size_t n = strlen(name);
    return n > 4 && strcmp(name + n - 4, ".tmp") == 0;
}

/* When a record is written it is stamped later than every other, so that
 * "longest ago" is right on a console that has never had a date as well: its
 * clock starts again from nothing each time it is switched on. */
constexpr uint32_t stamp(uint32_t now, uint32_t newest) { return now > newest ? now : newest + 1; }
constexpr uint32_t DATED = 1704067200u;   // 2024: a clock past this has been set

/* Shown every file, it knows the record to give up first. */
struct Oldest {
    char name[40] = {0};
    uint32_t at = 0;
    uint32_t blocks = 0;     // what all the records it was shown would free
    void see(const char* file, uint32_t stampedAt, size_t len, const char* except) {
        if (!isRecord(file) || strcmp(file, except) == 0 || strlen(file) >= sizeof(name)) return;
        const uint32_t when = isHalf(file) ? 0 : stampedAt;
        if (name[0] == 0 || when < at) {
            strcpy(name, file);
            at = when;
        }
        blocks += blocksFor(len);
    }
};

/* Room for `name`, making it if that takes giving something up. Store is
 * whatever holds the files: used() and total() in blocks, oldest(except), and
 * giveUp(name). */
template <class Store>
bool make(Store& store, const char* name, size_t len, bool again) {
    for (;;) {
        const uint32_t few = shortBy(store.used(), store.total(), len, again);
        if (few == 0) return true;
        const Oldest oldest = store.oldest(name);
        if (oldest.blocks < few || !store.giveUp(oldest.name)) return false;
    }
}

/* For System Info: has a new record no room but another's? */
constexpr bool full(uint32_t usedBytes, uint32_t totalBytes, size_t len) {
    return shortBy((usedBytes + BLOCK - 1) / BLOCK, totalBytes / BLOCK, len, false) != 0;
}

}  // namespace DataRoom
