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
 * The phones' join card: when it is up, for how long, and what it holds up or
 * off.
 *
 * The card (HostPhonesOverlay.cpp) covers the middle of the television. It
 * comes up two ways, and what takes it down follows from which.
 *
 * Somebody asks for it: the phone button, a phone's "show", group games
 * switched on. It is up for SHOW_MS, and its time starts when it has a code
 * to show. Finding a network for phones can take a minute and a half
 * (HotspotPolicy.h), and until then the card is drawn saying that the console
 * is looking (looking()). Its time used to run from the press, so it was over
 * before there was anything to see, and the button seemed to do nothing.
 *
 * Or the console raises it itself: at start on a console whose phone may be
 * its only remote, and when the network phones use has changed under them
 * (afterChange()). Nothing is drawn until there is a code. Where a phone may
 * be the only way in, it then stays up until a phone uses the console or
 * something on the console itself is pressed: it went after SHOW_MS once, and
 * a Raspberry Pi with nothing else to press with could not bring it back.
 *
 * That card also keeps the console awake (holdsAwake()). A sleeping console
 * draws nothing, and a phone that has never used it cannot wake it, so a
 * console waiting for its first phone went dark with the code six minutes
 * after it had started, and only its power switch brought either back. For
 * HOLD_AWAKE_MS and no longer: after that the console goes idle as any other
 * does, and the card goes with the picture.
 *
 * A press on the console itself (pressed()) puts away a card the console
 * raised: there is something here to press with after all. One somebody asked
 * for has buttons of its own, and those presses are for them.
 *
 * No buzzer round opens while any card is up or on its way (roundMayOpen()).
 *
 * Pure; test/host/party_screen_test.cpp.
 */

#include <cstdint>

namespace PhoneJoinCard {

constexpr uint32_t SHOW_MS = 20000;
/* Half an hour to find a phone and join it to a network. */
constexpr uint32_t HOLD_AWAKE_MS = 30u * 60u * 1000u;

class Card {
public:
    /* Asked for. `ready`: the network for phones is known, so there is a code
     * to show now. A card that stays goes on staying: asking for it takes no
     * time off it. */
    void ask(uint32_t now, bool ready) {
        self_ = false;
        state_ = ready ? State::Up : State::Waiting;
        until_ = now + SHOW_MS;
    }
    /* Raised by the console, and drawn once it can be. `stays`: with no time
     * limit, because a phone may be the only way in, and the console is kept
     * awake for it from now. A card that stays already is not given that time
     * again: a network that comes and goes would keep the console awake for as
     * long as it did. */
    void raise(bool stays) {
        if (state_ == State::Away) {
            state_ = State::Waiting;
            self_ = true;
        }
        if (stays && !stays_) {
            stays_ = true;
            hold_ = Hold::Begun;
        }
    }
    /* The network for phones is known, or that there is none, which is
     * `reachable` false: then the card is a message with nothing on it to
     * use, and never stays. Its time starts here. True when that changed what
     * is on the screen. */
    bool drawable(uint32_t now, bool reachable) {
        if (state_ != State::Waiting) return false;
        state_ = State::Up;
        until_ = now + SHOW_MS;
        if (!reachable) stayNoLonger();
        return true;
    }
    /* The network is being looked for again: what the card says may be wrong
     * by now, so it waits for the next drawable(). */
    void lost() {
        if (state_ == State::Up) state_ = State::Waiting;
    }
    void hide() {
        state_ = State::Away;
        self_ = false;
        stayNoLonger();
    }
    /* Its time ran out: true once, when it goes. Asked once a tick, which is
     * also what the time it keeps the console awake is counted by: from the
     * first tick after it was raised, because a console can wait hours for a
     * television before there is one. */
    bool expire(uint32_t now) {
        if (hold_ == Hold::Begun) {
            hold_ = Hold::Counted;
            holdFrom_ = now;
        } else if (hold_ == Hold::Counted && now - holdFrom_ >= HOLD_AWAKE_MS) {
            hold_ = Hold::None;   // for good, and not back as the clock comes round
        }
        if (state_ != State::Up || stays_ || !ranOut(now)) return false;
        hide();
        return true;
    }
    /* It waits for a phone to use the console, and the console stays awake
     * for it. That is nobody's use of the console: an administrator's session
     * ends under it on time (HostPhones::takeUse()). */
    bool holdsAwake() const { return hold_ != Hold::None; }
    /* Something on the console itself was pressed. `worksCard`: an arrow, OK
     * or Back, which the card's own buttons are worked with. True when all the
     * press did was put the card away: what is under a card cannot be seen, so
     * the press does nothing else. */
    bool pressed(uint32_t now, bool worksCard) {
        if (state_ == State::Away) return false;
        if (self_ || !worksCard) {
            const bool seen = drawn(now);
            hide();
            return seen;
        }
        until_ = now + SHOW_MS;   // somebody is using it
        stayNoLonger();           // and there is something here to press with
        return false;
    }
    /* A phone is using the console, so a card that stays until one does has
     * done its job. One somebody asked for keeps its time. True when it goes. */
    bool phoneUsed() {
        if (!stays_) return false;
        hide();
        return true;
    }
    /* Up, with a code or the reason there is none. */
    bool up(uint32_t now) const { return state_ == State::Up && (stays_ || !ranOut(now)); }
    /* Asked for while the network is still being looked for: drawn, saying
     * so. One the console raised itself waits unseen. */
    bool looking() const { return state_ == State::Waiting && !self_; }
    /* It has the screen. */
    bool drawn(uint32_t now) const { return up(now) || looking(); }
    /* Up, or on its way. */
    bool wanted() const { return state_ != State::Away; }

private:
    enum class State : uint8_t { Away, Waiting, Up };
    enum class Hold : uint8_t { None, Begun, Counted };
    bool ranOut(uint32_t now) const { return static_cast<int32_t>(now - until_) >= 0; }
    void stayNoLonger() {
        stays_ = false;
        hold_ = Hold::None;
    }

    State state_ = State::Away;
    uint32_t until_ = 0;
    bool self_ = false;    // the console raised it, nobody asked
    bool stays_ = false;   // no time limit
    Hold hold_ = Hold::None;
    uint32_t holdFrom_ = 0;   // once Counted
};

/* Whether the console puts the card up by itself once the network phones use
 * has changed under them and the new one is known. */
enum class Raise : uint8_t { No, Timed, Stays };

/*   sameAddress  phones find the console where it was, so nothing on the card
 *                is new, and an open page comes back by itself
 *   onlyWayIn    the page listens from start-up and nothing on the console has
 *                ever been pressed: a phone may be all there is to press with
 *   phoneWasOn   a phone had the page open on the network that went
 * Otherwise nobody here is using a phone, and the card would only cover what
 * somebody is doing. */
constexpr Raise afterChange(bool sameAddress, bool onlyWayIn, bool phoneWasOn) {
    if (sameAddress) return Raise::No;
    if (onlyWayIn) return Raise::Stays;
    return phoneWasOn ? Raise::Timed : Raise::No;
}

/* Whether a buzzer round may open over the quiz on screen: an answer grid
 * shown, its wait over, somebody to buzz, and no card over it or on its way
 * (wanted()). */
inline bool roundMayOpen(bool gridShown, bool waitOver, int connected, bool cardWanted) {
    return gridShown && waitOver && connected > 0 && !cardWanted;
}

}   // namespace PhoneJoinCard
