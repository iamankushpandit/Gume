// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

/* The host's answer to SecretStore (src/hal/SecretStore.h), Android's too:
 * what HostNvs does with the password, which is to seal it where HostSecret
 * has a key and to keep it in memory alone where it has none.
 *
 * It answers for Braino's own copy. Where the system owns the Wi-Fi -- a PC
 * under NetworkManager, an Android tablet -- the system keeps one of its own,
 * which is why About's words say "Braino's copy".
 *
 * In a test build BRAINO_ANSWER_AS gives another console's answer, so
 * tools/about_fit_test.py lays out the words this machine would not show. */

#include "hal/SecretStore.h"

#include "HostAnswerAs.h"
#include "HostSecret.h"

SecretStore::Keeping SecretStore::wifiPassword() {
    if (HostAnswerAs::board()) return Keeping::Readable;
    if (HostAnswerAs::keyless()) return Keeping::MemoryOnly;
    return HostSecret::available() ? Keeping::Sealed : Keeping::MemoryOnly;
}

/* wpa_supplicant is given a network in memory alone, and HostWifiOs::forget()
 * takes it back. A copy the system keeps is the system's. */
void SecretStore::forgetWifi() {}

/* The settings are one file. Clearing them has written it anew, with nothing
 * in it, and overwritten the old one, as every change does (HostErase.h). */
void SecretStore::eraseAll() {}
