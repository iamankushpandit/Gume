// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

/* The host's answer to SystemFacts (src/hal/SystemFacts.h), on a PC, a Linux
 * handheld and Android alike: the device and its operating system, the
 * storage the data directory is on, and the device's memory -- read from
 * the kernel, which is the same on all three. What the device calls itself
 * is the one part that differs, and HostDeviceIdentity answers it.
 *
 * Every row is something measured or reported. Where a file is missing the
 * row is left out. */

#include "hal/SystemFacts.h"

#include "HostDeviceIdentity.h"
#include "HostPlatform.h"
#include "HostProcFs.h"
#include "ui/Lang.h"

#include <sys/statvfs.h>
#include <sys/utsname.h>
#include <unistd.h>

#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace {

/* A "Key:   12345 kB" line of a /proc file, in bytes; false if absent. */
bool procKilobytes(const char* path, const char* key, uint64_t& bytes) {
    FILE* f = std::fopen(path, "r");
    if (!f) return false;
    const size_t keyLen = std::strlen(key);
    char line[128];
    bool found = false;
    while (std::fgets(line, sizeof(line), f)) {
        if (std::strncmp(line, key, keyLen) != 0 || line[keyLen] != ':') continue;
        bytes = std::strtoull(line + keyLen + 1, nullptr, 10) * 1024ULL;
        found = true;
        break;
    }
    std::fclose(f);
    return found;
}

}  // namespace

namespace SystemFacts {

void device(Section& out) {
    char text[VALUE_MAX];
    out.title = Lang::key("Device");

    HostDeviceIdentity::model(text, sizeof(text));
    if (text[0]) out.add(Lang::key("Device"), "%s", text);
    HostDeviceIdentity::system(text, sizeof(text));
    if (text[0]) out.add(Lang::key("System"), "%s", text);

    struct utsname uts;
    if (::uname(&uts) == 0) {
        /* The release up to its first '-': "6.6.52", not the builder's tag. */
        char release[24];
        std::snprintf(release, sizeof(release), "%.23s", uts.release);
        release[std::strcspn(release, "-+")] = '\0';
        out.add(Lang::key("Kernel"), "%s %s", uts.sysname, release);
        out.add(Lang::key("Processor"), "%s", uts.machine);
    }

    const long cores = ::sysconf(_SC_NPROCESSORS_ONLN);
    char khz[24];
    if (cores > 0 &&
        HostProcFs::readLine("/sys/devices/system/cpu/cpu0/cpufreq/cpuinfo_max_freq", khz, sizeof(khz)) &&
        std::atol(khz) > 0) {
        out.add(Lang::key("CPU"), "%ldx %ld MHz", cores, std::atol(khz) / 1000L);
    } else if (cores > 0) {
        out.add(Lang::key("CPU"), Lang::tr("%ld cores"), cores);
    }
}

void storage(Section& out) {
    out.title = Lang::key("Storage");
    struct statvfs fs;
    if (::statvfs(HostPlatform::dataDir().c_str(), &fs) != 0) return;
    char size[16];
    formatSize(static_cast<uint64_t>(fs.f_blocks) * fs.f_frsize, size, sizeof(size));
    out.add(Lang::key("Size"), "%s", size);
    formatSize(static_cast<uint64_t>(fs.f_bavail) * fs.f_frsize, size, sizeof(size));
    out.add(Lang::key("Free"), "%s", size);
}

void memory(Section& out) {
    out.title = Lang::key("Memory");
    uint64_t total = 0;
    uint64_t available = 0;
    uint64_t mine = 0;
    char size[16];
    if (procKilobytes("/proc/meminfo", "MemTotal", total)) {
        formatSize(total, size, sizeof(size));
        out.add(Lang::key("Device"), "%s", size);
    }
    if (procKilobytes("/proc/meminfo", "MemAvailable", available)) {
        formatSize(available, size, sizeof(size));
        out.add(Lang::key("Available"), "%s", size);
    }
    if (procKilobytes("/proc/self/status", "VmRSS", mine)) {
        formatSize(mine, size, sizeof(size));
        out.add(Lang::key("Braino uses"), "%s", size);
    }
}

bool heapMeasured() { return false; }
bool batteryIsAdc() { return false; }
const char* noBatteryText() { return Lang::key("None - mains power"); }
const char* savedDataTitle() { return Lang::key("Saved data"); }
const char* trafficSource() { return Lang::key("Kernel"); }

}  // namespace SystemFacts
