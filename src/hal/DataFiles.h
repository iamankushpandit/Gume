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

/* Whole files of the device's own data, for what is too big for NVS.
 *
 * Everything else Braino keeps -- settings, profiles, scores, mastery -- is
 * NVS, which on a 4 MB board is 20 KB and 630 entries for all of it. Practice
 * history (engine/PracticeLog.h) is thirty days of results for every level of
 * eleven games for each of five players: tens of kilobytes, which NVS cannot
 * hold. The 4 MB layout carries a data partition labelled "spiffs" -- 896 KB
 * under huge_app.csv, which nothing used, and 448 KB under partitions.csv
 * since the app took 512 KB of it -- and this puts it to work.
 *
 * Release images and the web installer write only up to the end of the
 * firmware, so a reflash leaves these files alone, as it leaves NVS alone; an
 * explicit erase clears both. Board::factoryReset() clears them too.
 *
 * The files are local data, never transmitted -- storing is not collecting
 * (CLAUDE.md, "No data collection").
 *
 * One implementation per platform: hal/DataFilesEsp32.cpp is LittleFS on that
 * partition; host/src/HostDataFiles.cpp is plain files in the host's data
 * directory (the Anbernic's card, the Portal's private storage, a PC's
 * folder).
 *
 * A file that belongs to one player is named "p<slot>-<anything>", and only
 * such a file: Board clears and moves those with the player's other data when
 * a player is removed and the later ones shift down
 * (BoardStorageMaintenance.cpp), and Guest, which keeps nothing, has none.
 *
 * Names are flat -- no directories -- and short (at most 31 characters,
 * letters, digits, '-', '_' and '.'). Whole files only: a read fills exactly
 * `len` bytes or fails, and a write replaces the file atomically (written
 * beside it, then renamed over it), so a power cut mid-write leaves the old
 * file, never half of the new one.
 *
 * A board's partition has room for every record there can be: five players
 * with all of theirs are 80 files, 87 blocks of 112. Should something else
 * fill it, write() makes room by giving up the player's record written longest ago,
 * and refuses rather than let the file system run out (hal/DataRoom.h). */
namespace DataFiles {

/* Mounts on first use; cheap afterwards. False when there is nowhere to keep
 * files -- a board whose partition will not mount even after formatting --
 * and then every call below fails quietly and nothing is kept. */
bool available();

/* The whole file, exactly `len` bytes; false if it is missing or a different
 * size (a file from an older layout is treated as missing). */
bool read(const char* name, void* dst, size_t len);
bool write(const char* name, const void* src, size_t len);
bool remove(const char* name);
/* Replaces `to` if it exists. */
bool rename(const char* from, const char* to);

/* Calls `visit` with each file whose name starts with `prefix`. The visitor
 * must not create, remove or rename files: collect names, then act. */
void forEach(const char* prefix, void (*visit)(const char* name, void* ctx), void* ctx);

/* Every file: factory reset. */
void removeAll();

/* For System Info. Both walk the whole file system: once a screen, never a
 * frame. totalBytes() is 0 where the files share the device's own storage,
 * which System Info shows by itself. */
uint32_t usedBytes();
uint32_t totalBytes();

}  // namespace DataFiles
