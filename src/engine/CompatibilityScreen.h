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
#include "ui/Ui.h"

struct AppDefinition;

/* What a player sees on opening a game this console does not play: what the
 * game needs, whether this console gives each of those, and the kinds of
 * console that do play it. The game's tile is on the launcher, dimmed, so
 * that a player knows the game exists and why it is not here (the owner's
 * decision, 2026-12-21); this is what the tile opens.
 *
 * It is the runtime's screen, like CarryOnScreen and SplashScreen, and is
 * shown with the game's title in the top bar. The game itself is never
 * built: nothing is put in the games' arena, so a game a player left is
 * still there to carry on. Every word of it comes from engine/Compatibility.h
 * and the two answers it compares (GameNeeds::of(), PlayAbilities::provided()),
 * so the screen cannot say anything the launcher did not act on.
 *
 * One button, OK, which goes Home; so does Home. */
class CompatibilityScreen : public Game {
public:
    /** Which game was asked for. Call before begin(). */
    void offer(const AppDefinition& app) { app_ = &app; }
    /** OK was pressed. */
    bool done() const { return done_; }

    const char* title() const override;
    void begin(GameHost& host) override;
    void update(GameHost& host, const TouchPoint& touch) override;
    void renderStatic(GameHost& host) override;
    Keep keepsGame() const override { return Keep::No; }

private:
    const AppDefinition* app_ = nullptr;
    bool done_ = false;
};
