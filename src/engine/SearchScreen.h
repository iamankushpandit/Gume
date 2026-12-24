// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#pragma once

#include "engine/Game.h"
#include "engine/GameSearch.h"
#include "ui/Ui.h"

/* The launcher's search: type a few letters of a game's name and open it
 * from what is found. It is reached from the magnifier at the top of the
 * launcher's A-Z rail and changes nothing else about the launcher -- the
 * tiles, the pages and the rail are as they were (the owner's decision,
 * 2026-12-21, made for the day there are far more games than pages).
 *
 * It is the runtime's screen, like Carry on? and the splash. What it finds
 * is exactly what the launcher shows this player (GameHost::launcherEntry()),
 * so a game hidden from the player is not found, a system app the player may
 * open is, and a game this console does not play is found and opens on the
 * Compatibility screen as its tile does. Opening goes through
 * GameHost::openApp(), the tile's own door.
 *
 * Two views of one screen. Typing: the field, the best few matches under it
 * as buttons, and the keypad. OK on the keypad puts the keypad away and
 * gives its room to the list; the Keyboard button brings it back. Nothing is
 * kept between visits. */
class SearchScreen : public Game {
public:
    const char* title() const override;
    void begin(GameHost& host) override;
    void update(GameHost& host, const TouchPoint& touch) override;
    void renderStatic(GameHost& host) override;
    void renderDynamic(GameHost& host) override;
    Keep keepsGame() const override { return Keep::No; }

private:
    static constexpr uint8_t MAX_SHOWN = 24;

    struct Layout {
        Rect field;
        Rect results;       // the buttons' area
        Rect keyboard;      // the button that brings the keypad back; empty while typing
        uint8_t cols, rows;
        int16_t chipW;
    };
    Layout layoutFor(int16_t w, int16_t h) const;
    Rect chipRect(const Layout& l, uint8_t i) const;
    void find(GameHost& host, uint8_t room);
    void applyKey(GameHost& host, char key);

    char query_[GameSearch::QUERY_MAX + 1] = {};
    uint8_t length_ = 0;
    uint8_t shown_[MAX_SHOWN] = {};     // launcher entries, best first
    uint8_t shownCount_ = 0;
    uint8_t matches_ = 0;               // every match, shown or not
    bool listOnly_ = false;             // the keypad is put away
    bool lower_ = false;
};
