// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#pragma once

/* What kind of screen is up, for code outside the runtime that has to know.
 *
 * The picture does not say it. Four equal buttons are a quiz's answers, a
 * player's menu and a step of the setup alike; a number pad asks for the
 * administrator's PIN on one screen and takes a new one on another. The
 * runtime knows, so it says what it knows (BrainoApp::screenUp()), these
 * rules answer from that, and nobody guesses.
 *
 * Asked today by the Linux and Android builds before they let a phone press
 * anything (host/src/HostRuntime.cpp). No board has phones, so no board's
 * image carries it.
 *
 * Pure: test/host/phone_guard_test.cpp has a row for every kind of screen. */

namespace ScreenKind {

struct Facts {
    bool shown = false;      // a screen has the panel: not the saver, the lock screen, or a panel asleep
    bool playable = false;   // it is the game the games' arena holds, one of the catalogue's
    bool cardGame = false;   // it is a game from a card, loaded and running
    bool asksPin = false;    // it asks for the administrator's PIN: Profiles' pad, or the setup's
};

/* A game is being played. Not the launcher, a system app, the setup, or one
 * of the runtime's own screens: a splash, Carry on?, search. */
constexpr bool game(const Facts& f) { return f.shown && (f.playable || f.cardGame); }

/* A PIN put in here is judged against the administrator's. The pads that
 * choose a new PIN judge nothing, and are not this. */
constexpr bool pinPad(const Facts& f) { return f.shown && f.asksPin; }

}   // namespace ScreenKind
