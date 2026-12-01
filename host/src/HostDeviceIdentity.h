// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#pragma once

/* What this device calls itself and its operating system, for System Info
 * (HostSystemFacts.cpp). Linux reads the kernel's own description
 * (HostDeviceIdentity.cpp); Android asks its system properties
 * (host/android/src/HostDeviceIdentityAndroid.cpp). Each writes an empty
 * string where it has no answer, and the row is then left out.
 *
 * Model and operating system only: never a serial number, a MAC or anything
 * else that names one device rather than one kind of device. */

#include <stddef.h>

namespace HostDeviceIdentity {

/* The model: "Anbernic RG40XX V", "Portal+". */
void model(char* out, size_t size);

/* The operating system and its version: "Android 9", "Buildroot 2025.02". */
void system(char* out, size_t size);

}  // namespace HostDeviceIdentity
