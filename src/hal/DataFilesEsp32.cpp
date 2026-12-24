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
#include "Watchdog.h"

#include <FS.h>
#include <LittleFS.h>

#include <stdio.h>
#include <string.h>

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

}  // namespace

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
    char tmp[40], path[40];
    pathOf(name, tmp, ".tmp");
    File f = LittleFS.open(tmp, FILE_WRITE);
    if (!f) return false;
    const bool whole = f.write(static_cast<const uint8_t*>(src), len) == len;
    f.close();
    if (!whole) {
        LittleFS.remove(tmp);
        return false;
    }
    pathOf(name, path);
    LittleFS.remove(path);   // rename does not replace on every VFS
    return LittleFS.rename(tmp, path);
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
