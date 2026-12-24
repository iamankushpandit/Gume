// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#pragma once

/* How this console keeps the Wi-Fi password, for About's page on it.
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

}  // namespace SecretStore
