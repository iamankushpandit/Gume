// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

/* The ESP32 boards' answer to SecretStore: NVS in plain flash, which the
 * chip's download mode reads back over USB. No board's image turns on flash
 * or NVS encryption; one that does changes this. */

#include "SecretStore.h"

SecretStore::Keeping SecretStore::wifiPassword() { return Keeping::Readable; }
