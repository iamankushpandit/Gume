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
 * everything else. Written beside the file and renamed over it, and fsync'd
 * before the rename, as HostNvs.cpp writes nvs.txt. */

#include "hal/DataFiles.h"

#include "HostPlatform.h"

#include <dirent.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <sys/statvfs.h>
#include <unistd.h>

#include <cerrno>
#include <cstdio>
#include <cstring>
#include <string>

namespace {

const std::string& folder() {
    static std::string dir;
    if (dir.empty()) {
        dir = HostPlatform::dataDir() + "/files";
        if (::mkdir(dir.c_str(), 0700) != 0 && errno != EEXIST) {
            std::fprintf(stderr, "[files] cannot create %s\n", dir.c_str());
        }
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
    FILE* f = std::fopen(tmp.c_str(), "wb");
    if (!f) return false;
    const bool whole = std::fwrite(src, 1, len, f) == len && std::fflush(f) == 0 &&
                       ::fsync(::fileno(f)) == 0;
    std::fclose(f);
    if (!whole) {
        ::unlink(tmp.c_str());
        return false;
    }
    if (std::rename(tmp.c_str(), path.c_str()) != 0) return false;
    const int dfd = ::open(folder().c_str(), O_RDONLY | O_DIRECTORY);
    if (dfd >= 0) {
        ::fsync(dfd);
        ::close(dfd);
    }
    return true;
}

bool DataFiles::remove(const char* name) { return ::unlink(pathOf(name).c_str()) == 0; }

bool DataFiles::rename(const char* from, const char* to) {
    return std::rename(pathOf(from).c_str(), pathOf(to).c_str()) == 0;
}

void DataFiles::forEach(const char* prefix, void (*visit)(const char*, void*), void* ctx) {
    DIR* d = ::opendir(folder().c_str());
    if (!d) return;
    const size_t n = std::strlen(prefix);
    while (dirent* e = ::readdir(d)) {
        if (e->d_name[0] == '.') continue;
        const size_t len = std::strlen(e->d_name);
        if (len > 4 && std::strcmp(e->d_name + len - 4, ".tmp") == 0) continue;
        if (std::strncmp(e->d_name, prefix, n) == 0) visit(e->d_name, ctx);
    }
    ::closedir(d);
}

void DataFiles::removeAll() {
    DIR* d = ::opendir(folder().c_str());
    if (!d) return;
    while (dirent* e = ::readdir(d)) {
        if (e->d_name[0] == '.') continue;
        ::unlink(pathOf(e->d_name).c_str());
    }
    ::closedir(d);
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
