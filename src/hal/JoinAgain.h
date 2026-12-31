// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#pragma once

/* ASKING FOR THE NETWORK AGAIN WHEN THE ROUTER SAID NO.
 *
 * A router now and then refuses a console that left it a moment ago: up to 8
 * of 200 joins were, measured on the bench, nearly all as "authentication
 * failed" with the right password. The Arduino core asks again by itself
 * after most failures and not after that one, and nothing here did: a console
 * that had just closed a game from a card, or just woken, was left off the
 * network until the next resync, six hours later as it comes. Asked again a
 * second later, all 200 of 200 were on it, the slowest after 1.9 s.
 *
 * So once the console has asked, this watches until it is told to stop. A
 * refusal is answered after a second, silence after ten; each further try
 * waits longer, up to five minutes, because a password that was changed is
 * refused for ever. A connection lost later is watched the same way.
 *
 * `refusals` is a count that only goes up, of the times the platform gave up
 * on a join (SleepPower::joinsRefused()). A status would not do: the core's
 * says "failed" until the next success, so a try under way reads as refused.
 *
 * Pure: test/host/join_again_test.cpp. Board runs it from tickTimeSync(). */

#include <stdint.h>

class JoinAgain {
public:
    static constexpr uint32_t REFUSED_MS = 1000;
    static constexpr uint32_t SILENT_MS = 10000;
    static constexpr uint32_t MOST_MS = 5UL * 60UL * 1000UL;

    enum class Do : uint8_t { Nothing, Ask, Joined };

    /* The console has just asked, for the first time or because of Ask. */
    void asked(uint32_t now, uint32_t refusals) {
        watching_ = true;
        up_ = false;
        since(now, refusals);
    }
    /* Nobody wants the network now, or somebody else is asking for one. */
    void stop() {
        watching_ = false;
        tries_ = 0;
    }
    bool watching() const { return watching_; }

    /* Joined is said once for each time it gets there. */
    Do tick(uint32_t now, bool connected, uint32_t refusals) {
        if (!watching_) return Do::Nothing;
        if (connected) {
            const bool news = !up_;
            up_ = true;
            tries_ = 0;
            seen_ = refusals;
            return news ? Do::Joined : Do::Nothing;
        }
        if (up_) {   // lost: the platform's own second try comes first
            up_ = false;
            sinceMs_ = now;
            refused_ = false;
        }
        if (refusals != seen_) {
            seen_ = refusals;
            sinceMs_ = now;
            refused_ = true;
        }
        if (now - sinceMs_ < waits()) return Do::Nothing;
        if (tries_ < 16) ++tries_;
        since(now, refusals);
        return Do::Ask;
    }

private:
    void since(uint32_t now, uint32_t refusals) {
        sinceMs_ = now;
        seen_ = refusals;
        refused_ = false;
    }
    /* Doubled from the third try on. */
    uint32_t waits() const {
        const uint32_t first = refused_ ? REFUSED_MS : SILENT_MS;
        const uint32_t w = first << (tries_ > 1 ? tries_ - 1 : 0);
        return w < MOST_MS ? w : MOST_MS;
    }

    bool watching_ = false;
    bool up_ = false;
    bool refused_ = false;
    uint8_t tries_ = 0;
    uint32_t seen_ = 0;
    uint32_t sinceMs_ = 0;
};
