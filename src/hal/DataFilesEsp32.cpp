// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

/* The ESP32 boards' answer to DataFiles: LittleFS on the partition labelled
 * "spiffs" in partitions.csv (448 KB). LittleFS rather than SPIFFS because it
 * survives a power cut in the middle of a write -- a console is switched off
 * by a child, not shut down -- and keeps its directory in flash, not RAM.
 *
 * Mounted on first use, not at boot: a board that never practises never pays
 * for it. A partition that has never held a filesystem (every board flashed
 * before this) is formatted on that first mount; one that fails even then
 * leaves available() false and the practice log keeps nothing. */

#include "DataFiles.h"
#include "DataRoom.h"
#include "Watchdog.h"

#include <FS.h>
#include <LittleFS.h>

#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include <time.h>
#include <utime.h>

namespace {

enum class Mount : uint8_t { NotTried, Up, Failed };
Mount mount = Mount::NotTried;

bool up() {
    if (mount == Mount::NotTried) {
        /* formatOnFail, our own base path, two files open at most (a write
         * and its .tmp), the partition partitions.csv calls "spiffs". */
        const uint32_t before = ESP.getFreeHeap();
        mount = LittleFS.begin(true, "/braino", 2, "spiffs") ? Mount::Up : Mount::Failed;
        /* Mounted once and kept for the console's life: the heap that took
         * is not the screen's that happened to be up (Watchdog.h). */
        const uint32_t after = ESP.getFreeHeap();
        if (before > after) Watchdog::heldOutsideScreens(static_cast<int32_t>(before - after));
        Serial.printf("[files] data partition %s (%u of %u bytes used)\n",
                      mount == Mount::Up ? "mounted" : "would not mount",
                      mount == Mount::Up ? static_cast<unsigned>(LittleFS.usedBytes()) : 0u,
                      mount == Mount::Up ? static_cast<unsigned>(LittleFS.totalBytes()) : 0u);
    }
    return mount == Mount::Up;
}

/* "/" + name, into a caller's buffer: no String, no heap. */
const char* pathOf(const char* name, char (&buf)[40], const char* suffix = "") {
    snprintf(buf, sizeof(buf), "/%s%s", name, suffix);
    return buf;
}

/* A file's size and when it was written, asked of the VFS: LittleFS.open()
 * logs an error for each file that is not there. */
bool facts(const char* name, struct stat& st) {
    char whole[48];
    snprintf(whole, sizeof(whole), "/braino/%s", name);
    return ::stat(whole, &st) == 0;
}

/* The partition, as DataRoom::make() asks for it. */
struct Partition {
    uint32_t used() const {
        return static_cast<uint32_t>((LittleFS.usedBytes() + DataRoom::BLOCK - 1) / DataRoom::BLOCK);
    }
    uint32_t total() const { return static_cast<uint32_t>(LittleFS.totalBytes() / DataRoom::BLOCK); }
    DataRoom::Oldest oldest(const char* except) const {
        struct Look {
            DataRoom::Oldest oldest;
            const char* except;
        } look{{}, except};
        DataFiles::forEach("p", [](const char* name, void* ctx) {
            Look& l = *static_cast<Look*>(ctx);
            struct stat st;
            if (facts(name, st)) l.oldest.see(name, static_cast<uint32_t>(st.st_mtime), st.st_size, l.except);
        }, &look);
        return look.oldest;
    }
    bool giveUp(const char* name) const {
        /* Not whose it was: this line gets pasted into reports. */
        Serial.println("[files] full: the record written longest ago is given up");
        return DataFiles::remove(name);
    }
};

uint32_t newest = 0;         // the latest stamp on any record, once it is known
bool newestKnown = false;

/* The file system has just stamped this file with the clock. A clock nobody
 * has set starts from nothing at each start, so its stamp says nothing: the
 * file is stamped later than every other instead. The others are read once a
 * start, and never on a console that has a date. */
void stampNewest(const char* name) {
    const uint32_t now = static_cast<uint32_t>(time(nullptr));
    if (now >= DataRoom::DATED) {
        newest = now;
        return;
    }
    if (!newestKnown) {
        newestKnown = true;
        DataFiles::forEach("p", [](const char* file, void*) {
            struct stat st;
            if (facts(file, st) && static_cast<uint32_t>(st.st_mtime) > newest) {
                newest = static_cast<uint32_t>(st.st_mtime);
            }
        }, nullptr);
    }
    newest = DataRoom::stamp(now, newest);
    char whole[48];
    snprintf(whole, sizeof(whole), "/braino/%s", name);
    struct utimbuf when;
    when.actime = when.modtime = static_cast<time_t>(newest);
    ::utime(whole, &when);
}

}  // namespace

/* THE FILE SYSTEM MAY SAY THAT IT IS FULL (issue 442). The core's
 * esp_littlefs 1.14.1 mounts with a block count of 0, "find it yourself"
 * (esp_littlefs.c:945), and littlefs 2.9.0 divides by that number in the line
 * that reports there is no room (lfs.c:689-691, lfs_alloc()): the console
 * restarts where the write should have failed. littlefs 2.9.3 mended it, and
 * no Arduino core of this generation has that one.
 *
 * DataRoom.h keeps the records away from there. This is for every other
 * writer, a bench's card games among them: each mount comes through here
 * (-Wl,--wrap=lfs_mount, platformio.ini), and the count it found is put where
 * the division reads it. The core ships no header for these two structures,
 * so their fields are told by their place, and nothing is written unless the
 * fields beside it are what they must be. tools/esp32_qemu.py storage fills
 * the partition and fails if this stops working. */
extern "C" int __real_lfs_mount(uint32_t* fs, uint32_t* config);
extern "C" int __wrap_lfs_mount(uint32_t* fs, uint32_t* config) {
    constexpr uint8_t FS_CONFIG = 26, FS_BLOCKS = 27;           // lfs_t: cfg, block_count
    constexpr uint8_t CONFIG_BLOCK = 7, CONFIG_BLOCKS = 8;      // lfs_config: block_size, block_count
    const int result = __real_lfs_mount(fs, config);
    if (result == 0 && fs[FS_CONFIG] == reinterpret_cast<uintptr_t>(config) &&
        config[CONFIG_BLOCK] == DataRoom::BLOCK && config[CONFIG_BLOCKS] == 0) {
        config[CONFIG_BLOCKS] = fs[FS_BLOCKS];
    }
    return result;
}

bool DataFiles::available() { return up(); }

bool DataFiles::read(const char* name, void* dst, size_t len) {
    if (!up()) return false;
    char path[40];
    File f = LittleFS.open(pathOf(name, path), FILE_READ);
    if (!f) return false;
    const bool whole = f.size() == len && f.read(static_cast<uint8_t*>(dst), len) == len;
    f.close();
    return whole;
}

bool DataFiles::write(const char* name, const void* src, size_t len) {
    if (!up()) return false;
    struct stat kept;
    const bool again = facts(name, kept) &&
                       DataRoom::blocksFor(kept.st_size) >= DataRoom::blocksFor(len);
    Partition partition;
    if (!DataRoom::make(partition, name, len, again)) return false;
    char tmp[40], path[40];
    pathOf(name, tmp, ".tmp");
    File f = LittleFS.open(tmp, FILE_WRITE);
    if (!f) return false;
    const bool taken = f.write(static_cast<const uint8_t*>(src), len) == len;
    f.close();
    /* The record's end is written only as the file is closed, and close()
     * does not say that it failed: what is there now does. A piece of a
     * record must never take the place of a whole one. */
    char half[40];
    struct stat now;
    snprintf(half, sizeof(half), "%s.tmp", name);
    if (!taken || !facts(half, now) || static_cast<size_t>(now.st_size) != len) {
        LittleFS.remove(tmp);
        return false;
    }
    /* LittleFS replaces the old file in the same step. It used to be removed
     * first, and a power cut between the two lost it. */
    if (!LittleFS.rename(tmp, pathOf(name, path))) return false;
    stampNewest(name);
    return true;
}

bool DataFiles::remove(const char* name) {
    if (!up()) return false;
    char path[40];
    return LittleFS.remove(pathOf(name, path));
}

bool DataFiles::rename(const char* from, const char* to) {
    if (!up()) return false;
    char a[40], b[40];
    pathOf(to, b);
    LittleFS.remove(b);
    return LittleFS.rename(pathOf(from, a), b);
}

void DataFiles::forEach(const char* prefix, void (*visit)(const char*, void*), void* ctx) {
    if (!up()) return;
    File dir = LittleFS.open("/");
    if (!dir) return;
    const size_t n = strlen(prefix);
    for (File f = dir.openNextFile(); f; f = dir.openNextFile()) {
        const char* name = f.name();
        if (name[0] == '/') ++name;
        if (!f.isDirectory() && strncmp(name, prefix, n) == 0) visit(name, ctx);
        f.close();
    }
    dir.close();
}

void DataFiles::removeAll() {
    if (!up()) return;
    LittleFS.format();
}

uint32_t DataFiles::usedBytes() { return up() ? static_cast<uint32_t>(LittleFS.usedBytes()) : 0; }
uint32_t DataFiles::totalBytes() { return up() ? static_cast<uint32_t>(LittleFS.totalBytes()) : 0; }
