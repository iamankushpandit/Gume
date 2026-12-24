// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#pragma once

/* The Wi-Fi station while a game from a card is open, as bookkeeping. Pure
 * and header-only, so test/host/wifi_rest_test.cpp compiles it as it is;
 * WasmApp.cpp gives it the board.
 *
 * A card game runs with the station stopped, for the memory it holds, and
 * the station is started again when the game closes. The console stops and
 * starts the same station for its own sleep, and there is one switch for
 * both (Board::wifiResting()). What the switch cannot say is who stopped it,
 * so that is what is kept here: that it was this game, which therefore owes
 * the console its Wi-Fi when it closes.
 *
 * It is owed until the game closes, whatever covers the game in between, and
 * the two things that cover one leave the station differently:
 *
 *   the screen saver, and the lock screen after it, never touch it: when the
 *     player comes back it is still stopped, and still by this game;
 *   the panel's sleep ends by starting it (BrainoApp::wakeFromSleep()), so
 *     when the player comes back it is running and is stopped again.
 *
 * Station answers resting(), and stops and starts with rest() and wake(). */
class WifiRest {
public:
    /* The game opens: stops a station that is running, and owes it. One that
     * is stopped already is somebody else's to start -- unless this game
     * stopped it, which a game begun over without closing did. True when it
     * was stopped just now. */
    template <class Station>
    bool open(Station& station) {
        if (station.resting()) return false;
        station.rest();
        if (!station.resting()) return false;   // there was none to stop
        owed_ = true;
        return true;
    }
    /* The player comes back to the game. True when it was stopped again. */
    template <class Station>
    bool back(Station& station) {
        return owed_ && open(station);
    }
    /* The game closes, by any way out: the station goes back on if this game
     * is why it is off. */
    template <class Station>
    void close(Station& station) {
        if (!owed_) return;
        owed_ = false;
        station.wake();
    }

private:
    bool owed_ = false;
};
