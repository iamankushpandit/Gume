// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#pragma once

/* Who may edit the players from the player picker, and when the PIN is asked
 * for it (issue 188). Pure: test/host/picker_edit_test.cpp.
 *
 * Changing a player -- a name, a new player, their games, their theme and
 * saver, removing them -- is the administrator's alone. Before this any player
 * could press any pencil, rename anyone and add players; and while the
 * administrator was still the player in use, whoever picked the console up
 * changed everybody's games with no PIN, because the menu asked who was
 * playing rather than who had typed it.
 *
 * The rule, in four parts:
 *  - the pencils and Add Player are drawn, pressed and stopped on by the d-pad
 *    only in the administrator's session (shown());
 *  - there the first of them asks for the PIN, every visit: being the
 *    administrator is no evidence of who holds the console now (needsPin());
 *  - one right PIN is good for that visit to the screen and no longer: it is
 *    forgotten when the screen is left or comes back from an idle, and when a
 *    player is chosen (Visit::forget());
 *  - every change asks allowed() again by itself, whatever phase or press got
 *    there, as a second lock behind the first. */
namespace PickerEdit {

/* What this visit to the picker has been told. */
struct Visit {
    bool unlocked = false;
    void granted() { unlocked = true; }
    void forget() { unlocked = false; }
};

/* Whether the pencils and Add Player are on the screen at all. */
inline bool shown(bool adminInUse) { return adminInUse; }

/* Whether a press on a pencil or on Add Player asks for the PIN first. */
inline bool needsPin(const Visit& v, bool adminInUse) { return adminInUse && !v.unlocked; }

/* Whether a change to a player may be made now. */
inline bool allowed(const Visit& v, bool adminInUse) { return adminInUse && v.unlocked; }

}  // namespace PickerEdit
