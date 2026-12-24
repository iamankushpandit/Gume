// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#pragma once

#include <stdint.h>

/* What a game needs beyond pressing what is on the screen, as
 * hal/PlayAbilities.h's bits. Most games need nothing: every answer, square
 * and key is a control the touchscreen, a d-pad's selector or a phone's
 * remote presses alike. tools/check_catalog.py holds every id here to a real
 * game. */
namespace GameNeeds {

/** What the game with this id needs; 0 for most. */
uint8_t of(const char* gameId);

/** Whether this platform gives everything the game needs. */
bool playableHere(const char* gameId);

/* The same question of any console: `gives` is what it provides. */
bool playableWith(const char* gameId, uint8_t gives);

/* What the game is better with and plays without (PlayAbilities' bits):
 * a game is never dimmed for one of these, and `missingHere()` is the part
 * of them this console lacks, for whoever wants to say so. */
uint8_t niceOf(const char* gameId);
uint8_t missingHere(const char* gameId);

/* The games that say anything at all, for a test to walk. */
uint8_t listedCount();
const char* listedId(uint8_t index);

}   // namespace GameNeeds
