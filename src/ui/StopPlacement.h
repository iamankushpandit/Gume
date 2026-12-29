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

/* When the d-pad's selector is put somewhere, and when it stays: the one rule
 * for every console (issue 302). The boards' selector
 * (engine/AppRuntimeSelector.cpp) and the Linux host's (host/src/HostInput.cpp)
 * each worked it out for themselves, and disagreed: after the screen saver or
 * the lock screen one stayed and the other was placed anew, and two screens
 * built in the same bytes were one screen to the boards.
 *
 *   another screen           placed: on what the screen names to go on with
 *                            (Ui::setNextStop()), else on its first control
 *   the same screen names    moved there
 *   another control
 *   saver, sleep or lock     let go while they are up, and put back where it
 *                            was when the same screen comes back -- unless that
 *                            was the header, whose padlock is how it was
 *                            locked: then placed as on a new screen
 *
 * Where it is placed is FocusMath::firstToGoOn() and the screen's own word.
 * Pure: no Arduino, no clock, no panel. test/host/stop_placement_test.cpp. */
namespace Ui {

class StopPlacement {
public:
    enum class Do : uint8_t {
        Nothing,
        Fresh,   // another screen: forget the selection, and place it
        Move,    // the screen names another control: go to it
        Away,    // the saver, sleep or the lock is over the screen: remember, let go
        Back,    // the same screen again: put it back where it was
    };

    /** Once a frame. `screen` is Ui::screenEpoch(), `stop` Ui::nextStopEpoch(),
     * `away` whether something of the runtime's is over the screen. */
    Do frame(uint32_t screen, uint32_t stop, bool away) {
        if (away) {
            const bool first = !away_;
            away_ = true;
            return first ? Do::Away : Do::Nothing;
        }
        const bool back = away_;
        away_ = false;
        const bool other = !begun_ || screen != screen_;
        const bool named = stop != stop_;
        begun_ = true;
        screen_ = screen;
        stop_ = stop;
        if (other) return Do::Fresh;
        if (back) return Do::Back;
        return named ? Do::Move : Do::Nothing;
    }

private:
    uint32_t screen_ = 0;
    uint32_t stop_ = 0;
    bool begun_ = false;
    bool away_ = false;
};

}   // namespace Ui
