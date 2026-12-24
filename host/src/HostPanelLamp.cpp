// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

/* The host's answer to PanelLamp (src/hal/PanelLamp.h): what the console's
 * profile says, as for ScreenTurns. `display = hdmi` means the television is
 * the only screen, and its light is its own. A handheld, a PC window and
 * Android are panels. */

#include "hal/PanelLamp.h"

#include "HostConsole.h"

bool PanelLamp::ours() { return HostConsole::detect().display != HostConsole::Display::Hdmi; }
