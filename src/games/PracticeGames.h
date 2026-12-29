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

#include "games/PracticeFront.h"

/* The games that can be practised, level by level: the number games. Each
 * row is the game's id (its AppMetadata id), its level count and how to name
 * a level, all read from the game's own course so they cannot drift from what
 * the game plays. Mix Bag is here too, with a subject in place of each level. The Scores app lists the player's practice from this table,
 * and a game opens its PracticeFront with its own row.
 *
 * Adding a game here is not enough to make it practisable: the game must also
 * open a PracticeFront and report its answers (see PracticeFront.h). */
struct PracticeGame {
    const char* id;
    uint8_t levels;
    PracticeFront::NameFn name;
    /* Its rows are subjects, not levels (Mix Bag): the Scores app heads the
     * chart with the name instead of a level's number. */
    bool subjects = false;
};

extern const PracticeGame PRACTICE_GAMES[];
extern const uint8_t PRACTICE_GAME_COUNT;

/* The row for `id`, or nullptr. */
const PracticeGame* practiceGame(const char* id);
