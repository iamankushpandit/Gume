// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#pragma once

/* How this console keeps the Wi-Fi password, for About's page on it, and what
 * else on it holds one, for Forget and Reset device.
 *
 * It is not the same everywhere, and About said one platform's answer on all
 * of them. An ESP32 board keeps it in its own flash as plain text. Linux and
 * Android seal it with a key made on the device before it reaches nvs.txt
 * (host/src/HostSecret.h), and where no key can be made they do not write it
 * at all (host/src/HostNvs.cpp).
 *
 * One implementation per platform: hal/SecretStoreEsp32.cpp and
 * host/src/HostSecretStore.cpp. It answers for what the storage does, so a
 * change to how either keeps the password changes the answer with it. */

#include <stdint.h>

namespace SecretStore {

enum class Keeping : uint8_t {
    Readable,     // stored as plain text
    Sealed,       // stored encrypted, with a key made on this device
    MemoryOnly,   // not stored: asked for again after a restart
};

/* Constant for the run. */
Keeping wifiPassword();

/* Forget: a copy of the network the platform made for itself, in a place the
 * firmware's own settings do not reach. An ESP32's Wi-Fi stack did, up to
 * 5.10.0. It may write to flash, so nothing else calls it. */
void forgetWifi();

/* Reset device, once the settings are cleared and closed and the restart is
 * next: whatever they were kept in is left as it is on a new console, with no
 * byte of them in it. */
void eraseAll();

}  // namespace SecretStore
