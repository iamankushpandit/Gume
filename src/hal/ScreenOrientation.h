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

/* Which way up the screen is read, worked out from what decides it.
 *
 * Three things can: the owner's stored choice (the layout and the half-turn),
 * the way the device is held while Auto is on and a pose has settled
 * (DevicePose), and whether the screen can be turned at all
 * (ScreenTurns::possible()). The last one wins over both others: a
 * television stands one way up, so a console whose only screen is one is
 * read landscape and unflipped whatever was stored.
 *
 * What was stored is never rewritten for it. A Raspberry Pi that kept
 * Portrait from before its Settings lost the control just stops using it,
 * and a profile that one day says the screen can turn finds the choice
 * where it was left.
 *
 * Pure, so test/host/screen_orientation_test.cpp can call it: Board's
 * layoutMode() and screenFlipped() answer through seen(), and
 * BrainoApp::effectiveRotation() turns the panel through rotation(). */
namespace ScreenOrientation {

/* A way of reading the panel: portrait or landscape, and whether half a turn
 * is added to it. */
struct Reading {
    bool portrait;
    bool flipped;
};

/* How the screen is read now. `poseDeciding` is Board::autoRotating(). */
constexpr Reading seen(bool canTurn, bool poseDeciding, Reading pose, Reading stored) {
    return !canTurn ? Reading{false, false} : poseDeciding ? pose : stored;
}

/* The quarter-turn the panel is set to. `landscape` is what the screen that
 * is up asks for -- a game is always landscape, the launcher follows the
 * layout -- and the two rotations are the board profile's. A screen that
 * cannot turn is set to the profile's landscape rotation and nothing else. */
constexpr uint8_t rotation(bool canTurn, bool landscape, bool flipped,
                           uint8_t landscapeRotation, uint8_t portraitRotation) {
    return !canTurn ? landscapeRotation
                    : static_cast<uint8_t>(((landscape ? landscapeRotation : portraitRotation) +
                                            (flipped ? 2 : 0)) & 3);
}

}  // namespace ScreenOrientation
