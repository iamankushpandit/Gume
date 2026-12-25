// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

/* Android's answer to HostDeviceIdentity (host/src/HostDeviceIdentity.h):
 * the model and the Android version, from the system properties every app
 * may read. Not the serial number, which is a property too and names one
 * device. */

#include "HostDeviceIdentity.h"

#include <sys/system_properties.h>

#include <cstdio>
#include <cstring>
#include <strings.h>

namespace HostDeviceIdentity {

void model(char* out, size_t size) {
    char maker[PROP_VALUE_MAX] = "";
    char name[PROP_VALUE_MAX] = "";
    __system_property_get("ro.product.manufacturer", maker);
    __system_property_get("ro.product.model", name);
    /* Many models already begin with their maker's name. */
    if (maker[0] && strncasecmp(name, maker, std::strlen(maker)) != 0) {
        std::snprintf(out, size, "%s %s", maker, name);
    } else {
        std::snprintf(out, size, "%s", name);
    }
}

void system(char* out, size_t size) {
    char release[PROP_VALUE_MAX] = "";
    __system_property_get("ro.build.version.release", release);
    if (release[0]) {
        std::snprintf(out, size, "Android %s", release);
    } else {
        std::snprintf(out, size, "Android");
    }
}

}  // namespace HostDeviceIdentity
