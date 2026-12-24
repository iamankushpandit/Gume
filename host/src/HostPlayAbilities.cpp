// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

/* Linux's answer to PlayAbilities: what the console's profile says it plays
 * well (`plays`, host/consoles/). A PC, a tablet and the muOS package have
 * no profile and play everything; so does the PC build. */

#include "hal/PlayAbilities.h"

#include "HostConsole.h"

uint8_t PlayAbilities::provided() {
    /* The profile's `plays` is about controls. Every panel this program
     * draws on is a colour one that changes at once, and every console it
     * runs on has Bluetooth for Nearby. */
    return static_cast<uint8_t>((HostConsole::detect().plays & PlayAbilities::CONTROLS) |
                                PlayAbilities::PANEL | PlayAbilities::EXTRAS);
}
