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

/* The sound and the brightness a new console starts with: the middle of each
 * slider (the owner's decision of 24 December 2026).
 *
 * A console with no level stored is as loud and as bright as it goes
 * (Board::volume(), Board::brightness()), and one in use has to stay so: it
 * must not go quieter or darker because its firmware was updated. A new one is
 * another matter. Its first-time setup is about to ask for both, so it starts
 * in the middle, and what is heard and seen at that question is what its
 * slider shows.
 *
 * Board::begin() stores the two, as if somebody had chosen them, and that is
 * all there is to it: a question passed by, a setup that was left and a power
 * cut half way each leave the console at the level it has been showing all
 * along. Setting up again shows what the console has by then, and Reset
 * device, which forgets everything, makes it a new console again.
 *
 * Pure, and held by test/host/start_levels_test.cpp. */
namespace StartLevels {

/* Whether this is a new console: no step of the first-time setup is recorded,
 * and it has no player. It is where SetupFlow::atBoot() begins the setup at its
 * first question, and nowhere else; the test holds the two to each other. */
constexpr bool newConsole(uint8_t setupStage, uint8_t players) {
    return setupStage == 0 && players == 0;
}

/* The middle of a slider that runs from `least` to `most`. */
constexpr uint8_t middle(uint8_t least, uint8_t most) {
    return static_cast<uint8_t>(least + (most - least) / 2);
}

/* Whether a new console starts with its Letter search off (issue 293): one
 * that can carry a keyboard types its search, and the letters down the home
 * screen take room its small screen needs. Any other console starts with it
 * on, and one with a choice of its own keeps that. */
constexpr bool lettersStartOff(bool isNew, bool chosen, bool keyboard) {
    return isNew && !chosen && keyboard;
}

}  // namespace StartLevels
