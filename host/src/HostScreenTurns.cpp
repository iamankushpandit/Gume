// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

/* The host's answer to ScreenTurns (src/hal/ScreenTurns.h): what the
 * console's profile says. `display = hdmi` in host/consoles/<device>.conf
 * means the television is the only screen, and a television stands one way
 * up. A handheld, a PC window and Android (no profile: HostConsole's
 * Computer, a panel) can each be turned. BRAINO_CONSOLE_PROFILE names a
 * television's profile on a PC, which is how the PC build shows the setup a
 * Raspberry Pi gives. */

#include "hal/ScreenTurns.h"

#include "HostConsole.h"

bool ScreenTurns::possible() { return HostConsole::detect().display != HostConsole::Display::Hdmi; }
