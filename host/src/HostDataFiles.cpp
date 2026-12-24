// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

/* The host's answer to DataFiles (src/hal/DataFiles.h): plain files in a
 * "files" folder inside the host's data directory -- beside nvs.txt, so the
 * Anbernic keeps them on its card, the Portal in its private storage and a PC
 * in its own folder, and deleting the data directory clears them with
 * everything else. Written beside the file and fsync'd before it takes the
 * file's place, as HostNvs.cpp writes nvs.txt; and what is replaced or deleted
 * is overwritten (HostErase.h). */

#include "hal/DataFiles.h"

#include "HostErase.h"
#include "HostPlatform.h"

#include <dirent.h>
#include <sys/stat.h>
#include <sys/statvfs.h>
#include <unistd.h>

#include <cerrno>
#include <cstdio>
#include <cstring>
#include <string>

namespace {

/* A file being written, or the one it replaced until that is overwritten. */
bool halfWay(const char* name) {
    const size_t len = std::strlen(name);
    return len > 4 && std::strcmp(name + len - 4, ".tmp") == 0;
}

void removeWhere(const std::string& dir, bool (*which)(const char*)) {
    DIR* d = ::opendir(dir.c_str());
    if (!d) return;
    while (dirent* e = ::readdir(d)) {
        if (e->d_name[0] != '.' && which(e->d_name)) HostErase::remove(dir + "/" + e->d_name);
    }
    ::closedir(d);
}

const std::string& folder() {
    static std::string dir;
    if (dir.empty()) {
        dir = HostPlatform::dataDir() + "/files";
        if (::mkdir(dir.c_str(), 0700) != 0 && errno != EEXIST) {
            std::fprintf(stderr, "[files] cannot create %s\n", dir.c_str());
        }
        removeWhere(dir, halfWay);   // the power went in the middle of a write
    }
    return dir;
}

std::string pathOf(const char* name) { return folder() + "/" + name; }

}  // namespace

bool DataFiles::available() {
    struct stat st;
    return ::stat(folder().c_str(), &st) == 0 && S_ISDIR(st.st_mode);
}

bool DataFiles::read(const char* name, void* dst, size_t len) {
    FILE* f = std::fopen(pathOf(name).c_str(), "rb");
    if (!f) return false;
    std::fseek(f, 0, SEEK_END);
    const long size = std::ftell(f);
    std::fseek(f, 0, SEEK_SET);
    const bool whole = size == static_cast<long>(len) && std::fread(dst, 1, len, f) == len;
    std::fclose(f);
    return whole;
}

bool DataFiles::write(const char* name, const void* src, size_t len) {
    const std::string path = pathOf(name);
    const std::string tmp = path + ".tmp";
    HostErase::remove(tmp);   // one the card could not take the last time
    FILE* f = std::fopen(tmp.c_str(), "wbx");   // x: never one that is still there, cut short
    if (!f) return false;
    const bool whole = std::fwrite(src, 1, len, f) == len && std::fflush(f) == 0 &&
                       ::fsync(::fileno(f)) == 0;
    std::fclose(f);
    if (whole && HostErase::replace(tmp, path)) return true;
    HostErase::remove(tmp);
    return false;
}

bool DataFiles::remove(const char* name) { return HostErase::remove(pathOf(name)); }

bool DataFiles::rename(const char* from, const char* to) {
    HostErase::remove(pathOf(to));
    return std::rename(pathOf(from).c_str(), pathOf(to).c_str()) == 0;
}

void DataFiles::forEach(const char* prefix, void (*visit)(const char*, void*), void* ctx) {
    DIR* d = ::opendir(folder().c_str());
    if (!d) return;
    const size_t n = std::strlen(prefix);
    while (dirent* e = ::readdir(d)) {
        if (e->d_name[0] == '.' || halfWay(e->d_name)) continue;
        if (std::strncmp(e->d_name, prefix, n) == 0) visit(e->d_name, ctx);
    }
    ::closedir(d);
}

void DataFiles::removeAll() {
    removeWhere(folder(), [](const char*) { return true; });
}

uint32_t DataFiles::usedBytes() {
    uint32_t total = 0;
    DIR* d = ::opendir(folder().c_str());
    if (!d) return 0;
    while (dirent* e = ::readdir(d)) {
        struct stat st;
        if (e->d_name[0] != '.' && ::stat(pathOf(e->d_name).c_str(), &st) == 0) {
            total += static_cast<uint32_t>(st.st_size);
        }
    }
    ::closedir(d);
    return total;
}

/* What the host's own disk would let this folder grow to, capped where a
 * board's partition is, so System Info reads the same kind of number. */
uint32_t DataFiles::totalBytes() {
    struct statvfs fs;
    if (::statvfs(folder().c_str(), &fs) != 0) return 0;
    const unsigned long long free = static_cast<unsigned long long>(fs.f_bavail) * fs.f_frsize;
    const unsigned long long cap = 896ull * 1024;
    return static_cast<uint32_t>(free < cap ? free : cap);
}
