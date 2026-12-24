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

/* What this platform gives a game beyond pressing what is on the screen:
 * what its own controls do comfortably, and what its panel can show. A game
 * says what it needs (engine/GameNeeds.h); a game that needs something the
 * platform does not give is not played there, because a game that can be
 * played but not well is a game a young player gives up on (the owner's
 * decision, 2026-12-17). It is still shown: its tile is dimmed, and pressing
 * it opens the Compatibility screen, which says what the game needs, what
 * this console gives and where it does play (the owner's decision,
 * 2026-12-21, engine/CompatibilityScreen.h).
 *
 * Practical, not possible: a platform claims only what its own controls do
 * well. Every game can be reached with a d-pad, so possible is every game.
 *
 * One answer per platform, like PanelSize: the ESP32 boards have a
 * touchscreen and give everything; Linux reads the console's profile
 * (host/consoles/, the `plays` key) for the controls and gives both of the
 * panel's. */
namespace PlayAbilities {

enum : uint8_t {
    DRAWING    = 1u << 0,   // a finger drawing letters (Trace, Cursive)
    DRAGGING   = 1u << 1,   // a finger dragging along a path (Maze)
    QUICK_TAPS = 1u << 2,   // pressing anywhere on the screen at once (Whack)
    TYPING     = 1u << 3,   // typing words (Crossword)
    /* The panel's, not the controls': every panel there is today gives both.
     * They are here for one that will not -- an e-paper screen has few
     * colours or none and takes most of a second to change. */
    COLOUR      = 1u << 4,  // telling colours apart (Color Mix, Flags)
    FAST_SCREEN = 1u << 5,  // a picture that changes many times a second (Whack)
    /* What a game is better with and plays without. No game is ever
     * dimmed for one of these. */
    NEARBY      = 1u << 6,  // other consoles in the room, over Bluetooth
    CONTROLS   = DRAWING | DRAGGING | QUICK_TAPS | TYPING,
    PANEL      = COLOUR | FAST_SCREEN,
    EXTRAS     = NEARBY,
    ALL        = CONTROLS | PANEL | EXTRAS,
    COUNT      = 7,         // how many bits there are
};

/** What this platform gives, as a set of the bits above. */
uint8_t provided();

}  // namespace PlayAbilities
