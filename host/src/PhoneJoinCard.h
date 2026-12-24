// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#pragma once

/*
 * The phones' join card: when it is up, for how long, and what it holds up.
 *
 * The card (HostPhonesOverlay.cpp) covers the middle of the television. It
 * comes up two ways. Somebody asks for it -- the phone button, a phone's
 * "show", group games opened -- and it stays SHOW_MS. Or the console raises
 * it itself: at start on a console whose phone is its remote, and when the
 * network phones use has changed under them. That one used to have no time
 * limit at all, so it stayed over the screen until somebody pressed
 * something, and a buzzer round could open on the quiz hidden under it.
 *
 * Now both are one card with one limit. A card the console raises waits
 * until it can be drawn -- the network found, an address to put in the code
 * -- and its 20 seconds start then, not while nobody can see it. And no
 * buzzer round opens while any card is up (roundMayOpen()).
 *
 * Pure; test/host/phone_join_card_test.cpp.
 */

#include <cstdint>

namespace PhoneJoinCard {

constexpr uint32_t SHOW_MS = 20000;

class Card {
public:
    /* Asked for: up from now for SHOW_MS. */
    void ask(uint32_t now) {
        until_ = now + SHOW_MS;
        if (until_ == 0) until_ = 1;
        pending_ = false;
        self_ = false;
    }
    /* Raised by the console: up for SHOW_MS from when it can be drawn. */
    void raise() {
        if (until_ == 0) {
            pending_ = true;
            self_ = true;
        }
    }
    /* It can be drawn now (the network is known). Starts a raised card's
     * time; true when that changed what is on the screen. */
    bool drawable(uint32_t now) {
        if (!pending_) return false;
        until_ = now + SHOW_MS;
        if (until_ == 0) until_ = 1;
        pending_ = false;
        return true;
    }
    void hide() {
        until_ = 0;
        pending_ = false;
        self_ = false;
    }
    /* Its time ran out: true once, when it goes. */
    bool expire(uint32_t now) {
        if (until_ == 0 || static_cast<int32_t>(now - until_) < 0) return false;
        hide();
        return true;
    }
    bool up(uint32_t now) const { return until_ != 0 && static_cast<int32_t>(now - until_) < 0; }
    /* Up, or waiting to be drawn. */
    bool asked() const { return until_ != 0 || pending_; }
    /* The console raised it, nobody asked. */
    bool self() const { return self_ && asked(); }

private:
    uint32_t until_ = 0;
    bool pending_ = false;
    bool self_ = false;
};

/* Whether a buzzer round may open over the quiz on screen: an answer grid
 * shown, its wait over, somebody to buzz, and no card over it. */
inline bool roundMayOpen(bool gridShown, bool waitOver, int connected, bool cardUp) {
    return gridShown && waitOver && connected > 0 && !cardUp;
}

}   // namespace PhoneJoinCard
