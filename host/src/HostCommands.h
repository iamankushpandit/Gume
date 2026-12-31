// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#pragma once

/* Host commands on standard input, for a tool driving the PC build.
 *
 * Off unless this is a test build (HostTestEnv.h) and BRAINO_HOST_COMMANDS=1.
 * With it on, a line read from standard
 * input that starts with '@' is taken by the host instead of being handed to
 * the firmware's serial console; every other line reaches the console exactly
 * as before. The two share one stream so a driver can interleave them in
 * order -- "unlock 0000", "set theme ocean", "@shot ocean" -- and know that
 * the shot was taken after the theme changed, rather than guessing a time the
 * way BRAINO_SHOTS and BRAINO_TAPS must.
 *
 *   @open <game-id>   open that app as its tile would (splash, then game)
 *                     -- a built-in game, or a game from a card; answers
 *                     ok, dimmed (this console does not play it) or unknown.
 *                     Any id that is not built in has the apps folder looked
 *                     at first, and is opened and answered a frame later,
 *                     once the runtime has said who may play what it found
 *   @shot <name>      save the panel frame as <data dir>/<name>.bmp
 *   @tap <x> <y> [ms] press the panel at frame (logical) pixels
 *   @key <name> [ms]  hold a key now, through BRAINO_TAPS's own key table:
 *                     up, down, left, right and a are the d-pad and A as a
 *                     pad's are; prev, next, menu, mute, lock, back, home
 *                     as in BRAINO_TAPS. Answers ok, or unknown
 *   @stops            print the controls on the panel, as the d-pad sees them
 *   @quit             leave, as F10 does
 *
 * Each command answers one line beginning "[host] @<command>", so the driver
 * knows it ran. It is a development aid for tools/game_maker/ and changes
 * nothing about a console that was not started with the variable. */

#include <cstddef>

namespace HostCommands {

/* Whether BRAINO_HOST_COMMANDS asked for the channel. Read once. */
bool enabled();

/* The serial reader hands every whole '@' line here (without the '@' or the
 * line end), from its own thread. */
void push(const char* line);

/* The main thread takes the next command, if there is one. A command that
 * must run between two frames -- open -- is held back for takeBetweenFrames();
 * the rest come out here, from HostPlatform::service(). */
bool takeDuringFrame(char* out, size_t cap);
bool takeBetweenFrames(char* out, size_t cap);

}   // namespace HostCommands
