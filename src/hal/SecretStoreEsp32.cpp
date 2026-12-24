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

#include <nvs.h>
#include <nvs_flash.h>

SecretStore::Keeping SecretStore::wifiPassword() { return Keeping::Readable; }

/* The Wi-Fi stack has a namespace of its own in NVS. Every join since 5.11.0
 * is made with WiFi.persistent(false), so nothing is put there any more; a
 * release before that let it keep the last network's name and password there
 * as plain text, and an update leaves them where they are. It starts from its
 * defaults when it finds nothing, as on a new board. */
void SecretStore::forgetWifi() {
    nvs_handle_t stack;
    if (nvs_open("nvs.net80211", NVS_READWRITE, &stack) != ESP_OK) return;
    nvs_erase_all(stack);
    nvs_commit(stack);
    nvs_close(stack);
}

/* The whole partition, every namespace in it. Clearing a setting only marks
 * its bytes as free: they can still be read out of the flash until something
 * is written over them, and a console is reset to be given away. Started
 * again for the crash record, which goes back in (Watchdog.h). */
void SecretStore::eraseAll() {
    nvs_flash_erase();
    nvs_flash_init();
}
