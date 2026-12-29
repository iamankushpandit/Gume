// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#pragma once

/* A remote's keys on Android, in the emulator's test build alone.
 *
 * A tablet is played by touch, so this platform has no selector and a phone
 * has no remote here (HostPhones::Setup::keys is unset). The shared tests
 * find their way by the controls on the screen and press them, so a test
 * build gives a phone's keys to the same HostInput the PC and the Raspberry
 * Pi use, which also says the controls in words (BRAINO_WALK_LOG). A finger
 * does not come through here: a test's goes through Android, as a player's
 * does. In every other build each of these is nothing. */

#include "HostInput.h"
#include "HostPhones.h"

#include <cstdint>

#include <TFT_eSPI.h>

namespace AndroidTestKeys {

#if GUME_HOST_TEST_HOOKS

constexpr bool ON = true;

/* HostPlatformAndroid.cpp's own clock, for a key that arrives between two
 * services. */
inline uint32_t& clock() {
    static uint32_t now = 0;
    return now;
}

/* As onKey() in host/src/HostPlatform.cpp gives them their jobs. */
inline void onKey(HostPhones::Key key, bool down) {
    using K = HostPhones::Key;
    using D = HostInput::Dir;
    const uint32_t now = clock();
    HostInput::fromPhone(true);
    if (!(down && HostInput::wakeInstead(now))) {
        switch (key) {
            case K::Up: HostInput::key(D::Up, down); break;
            case K::Down: HostInput::key(D::Down, down); break;
            case K::Left: HostInput::key(D::Left, down); break;
            case K::Right: HostInput::key(D::Right, down); break;
            case K::Ok: HostInput::keyTouch(down); break;
            case K::Home: HostInput::keyHome(down); break;
            case K::Back: if (down) HostInput::pressBack(now); break;
            case K::Tab: if (down) HostInput::pressMenu(now); break;
            case K::Prev: if (down) HostInput::pressPager(false, now); break;
            case K::Next: if (down) HostInput::pressPager(true, now); break;
        }
    }
    HostInput::fromPhone(false);
}

inline void begin(HostPhones::Setup& phones, int frameW, int frameH, int uiScale) {
    HostInput::setFrame(frameW, frameH, uiScale);
    HostInput::adoptConsole();
    phones.keys = onKey;
}
inline void attachPanel(TFT_eSPI* panel) { HostInput::attachPanel(panel); }
inline void tick(uint32_t now) { clock() = now; }
inline void step(uint32_t now) { HostInput::step(now); }
inline HostPlatform::Contact contact(uint32_t now) { return HostInput::contact(now); }
inline bool homeHeld(uint32_t now) { return HostInput::homeHeld(now); }

#else

constexpr bool ON = false;
inline void begin(HostPhones::Setup&, int, int, int) {}
inline void attachPanel(TFT_eSPI*) {}
inline void tick(uint32_t) {}
inline void step(uint32_t) {}
inline HostPlatform::Contact contact(uint32_t) { return {}; }
inline bool homeHeld(uint32_t) { return false; }

#endif

}   // namespace AndroidTestKeys
