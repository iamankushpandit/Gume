// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

/* Linux's answer to HostDeviceIdentity: the model from the device tree (a
 * handheld) or the firmware's product name (a PC), and the distribution from
 * os-release. */

#include "HostDeviceIdentity.h"
#include "HostProcFs.h"

#include <cstdio>
#include <cstring>

namespace HostDeviceIdentity {

void model(char* out, size_t size) {
    out[0] = '\0';
    if (HostProcFs::readLine("/sys/firmware/devicetree/base/model", out, size) && out[0]) return;
    if (HostProcFs::readLine("/sys/class/dmi/id/product_name", out, size) && out[0]) return;
    out[0] = '\0';
}

void system(char* out, size_t size) {
    out[0] = '\0';
    FILE* f = std::fopen("/etc/os-release", "r");
    if (!f) return;
    char line[160];
    while (std::fgets(line, sizeof(line), f)) {
        if (std::strncmp(line, "PRETTY_NAME=", 12) != 0) continue;
        char* value = line + 12;
        value[std::strcspn(value, "\r\n")] = '\0';
        if (*value == '"') ++value;
        const size_t len = std::strlen(value);
        if (len > 0 && value[len - 1] == '"') value[len - 1] = '\0';
        std::snprintf(out, size, "%s", value);
        break;
    }
    std::fclose(f);
}

}  // namespace HostDeviceIdentity
