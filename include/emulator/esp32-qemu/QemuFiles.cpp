// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

/* The console's own data storage, filled up for a test (issue 442).
 *
 * The players' records lie in 448 KB of a board's flash, and what happens
 * when that is full takes years to see. On the second serial port:
 *
 *   record NAME   write a record of a practice file's size by that name,
 *                 through the door the firmware's own records go through,
 *                 and say how long it took
 *   cut NAME      the same, but the flash refuses the record's last bytes,
 *                 which are written only as the file is closed
 *   has NAME      is there such a file, and whole: `ok has NAME 1`, or 0
 *   fill N        something that is no player's takes up to 16 blocks more,
 *                 until N are free: `ok fill FREE`. `fill 0` goes on until
 *                 the file system itself has said that it has no room, and
 *                 is answered `ok fill full` then
 *   empty         take that away again
 *
 * They run on the firmware's loop, where Braino writes its records too. A
 * `fill` is answered in pieces, or one frame would be long enough for the
 * watchdog to complain. Linked into env:qemu alone, like all of this folder. */

#include <Arduino.h>
#include <LittleFS.h>
#include <stdio.h>
#include <string.h>

#include "QemuFiles.h"

/* src/hal/DataFiles.h's, which a library outside src/ cannot include. */
namespace DataFiles {
bool available();
bool write(const char* name, const void* src, size_t len);
}  // namespace DataFiles

namespace {

constexpr size_t BLOCK = 4096;
constexpr size_t RECORD = 2192;       // sizeof(Practice::Log)
constexpr unsigned AT_ONCE = 16;
constexpr const char* FILLER = "/filler";

unsigned freeBlocks() {
    const size_t used = LittleFS.usedBytes(), total = LittleFS.totalBytes();
    return used < total ? static_cast<unsigned>((total - used) / BLOCK) : 0;
}

/* For `cut`: how many more bytes the flash takes. */
constexpr size_t ANY = SIZE_MAX;
size_t takes = ANY;
bool refused = false;

/* 512 bytes a time: the loop's stack is small. False when one did not fit. */
bool grow(unsigned blocks) {
    uint8_t piece[512];
    memset(piece, 0xA5, sizeof(piece));
    File f = LittleFS.open(FILLER, FILE_APPEND);
    if (!f) return false;
    bool fits = true;
    for (unsigned i = 0; fits && i < blocks * (BLOCK / sizeof(piece)); ++i) {
        fits = f.write(piece, sizeof(piece)) == sizeof(piece);
    }
    f.close();
    return fits;
}

}  // namespace

/* What the core's file system writes goes through here (platformio.ini). */
extern "C" int32_t __real_lfs_file_write(void* fs, void* file, const void* from, uint32_t size);
extern "C" int32_t __wrap_lfs_file_write(void* fs, void* file, const void* from, uint32_t size) {
    if (takes != ANY) {
        if (size > takes) {
            refused = true;
            return -5;                    // LFS_ERR_IO
        }
        takes -= size;
    }
    return __real_lfs_file_write(fs, file, from, size);
}

bool GumeQemu::fileCommand(const char* line, void (*say)(const char*)) {
    char answer[80], path[40];
    unsigned wanted = 0;
    const bool cut = strncmp(line, "cut ", 4) == 0;
    if (cut || strncmp(line, "record ", 7) == 0) {
        const char* name = line + (cut ? 4 : 7);
        static uint8_t record[RECORD];
        memset(record, 0x5A, sizeof(record));
        refused = false;
        takes = cut ? RECORD - 1 : ANY;
        const uint32_t from = millis();
        const bool kept = DataFiles::write(name, record, sizeof(record));
        const unsigned long took = millis() - from;
        takes = ANY;
        if (cut && !refused) {
            say("err cut: the flash was never asked for the last bytes");
            return true;
        }
        snprintf(answer, sizeof(answer), "ok %s %s %s free=%u ms=%lu", cut ? "cut" : "record", name,
                 kept ? "kept" : "refused", freeBlocks(), took);
    } else if (strncmp(line, "has ", 4) == 0) {
        snprintf(path, sizeof(path), "/%s", line + 4);
        bool whole = false;
        if (DataFiles::available() && LittleFS.exists(path)) {
            File f = LittleFS.open(path, FILE_READ);
            whole = f && f.size() == RECORD;
            f.close();
        }
        snprintf(answer, sizeof(answer), "ok has %s %d", line + 4, whole ? 1 : 0);
    } else if (sscanf(line, "fill %u", &wanted) == 1) {
        if (!DataFiles::available()) {
            say("err no storage");
            return true;
        }
        const unsigned before = freeBlocks();
        const unsigned more = before > wanted ? before - wanted : 0;
        /* With nothing to be left, one block at a time at the end, until one
         * has no room: what an append could not finish is taken back whole. */
        const bool fits = grow(more > AT_ONCE ? AT_ONCE : wanted == 0 ? 1 : more);
        if (fits) {
            snprintf(answer, sizeof(answer), "ok fill %u", freeBlocks());
        } else {
            snprintf(answer, sizeof(answer), "ok fill full");
        }
    } else if (strcmp(line, "empty") == 0) {
        LittleFS.remove(FILLER);
        snprintf(answer, sizeof(answer), "ok empty %u", freeBlocks());
    } else {
        return false;
    }
    say(answer);
    return true;
}
