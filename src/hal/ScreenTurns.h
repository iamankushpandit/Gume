// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#pragma once

/* Whether this console's screen can be turned at all.
 *
 * A board in the hand, a handheld and a tablet can each be held either way
 * up, so the first-time setup asks which way up the words read and stores
 * the answer. A television cannot: it stands one way up on a wall or a
 * table, and the console under it -- the Raspberry Pi, whose only screen is
 * the one on HDMI -- has nothing to ask. There the setup leaves the question
 * out and stores nothing for it (SetupFlow::Facts::turns).
 *
 * This is not DevicePose, which says which way a screen that turns is being
 * held. A screen that cannot turn has no pose to report.
 *
 * One implementation per platform: hal/ScreenTurnsEsp32.cpp answers yes;
 * host/src/HostScreenTurns.cpp answers from the console's profile
 * (`display = hdmi` is a television and cannot turn), and yes on a PC and
 * on Android, which have no such profile. */
namespace ScreenTurns {

/* Constant for the run. */
bool possible();

}  // namespace ScreenTurns
