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

/* The card a game opens with: its launcher icon large on its tile colour,
 * its title, its subtitle, and a bar that fills for SHOW_MS before the game
 * starts. A press starts it at once.
 *
 * Every playable game gets one and none draws its own: everything on it is
 * the game's AppMetadata, so a game added tomorrow has a splash the day it is
 * added, and a game whose metadata lacks a title, a subtitle or an icon is
 * refused by tools/check_catalog.py rather than shown with a hole in it.
 *
 * It is the runtime's screen, like CarryOnScreen, and is shown as the game
 * it stands in front of -- that game's title in the top bar, its canvas and
 * its rotation. It decides nothing: BrainoApp::settleSplash() reads done()
 * after update() and goes on into the game as a tile press always did,
 * Carry on? included. Only a tile press brings it up (BrainoApp::openApp());
 * coming back from the lock screen, the saver or a Join does not. */
class SplashScreen : public Game {
public:
    static constexpr uint32_t SHOW_MS = 1500;

    /** Which game is opening, and its instance (for its orientation). Call
     *  before begin(). */
    void offer(const AppDefinition& app, const Game& game) {
        app_ = &app;
        game_ = &game;
    }
    /** The bar has filled, or the player pressed. */
    bool done() const { return done_; }

    const char* title() const override;
    void begin(GameHost& host) override;
    void update(GameHost& host, const TouchPoint& touch) override;
    void renderStatic(GameHost& host) override;
    void renderDynamic(GameHost& host) override;
    /* On the canvas the game will be drawn on, either way up. */
    bool playsInPortrait() const override { return game_ != nullptr && game_->playsInPortrait(); }
    /* Nothing of its own to keep; the game behind it has not been touched. */
    Keep keepsGame() const override { return Keep::No; }

private:
    const AppDefinition* app_ = nullptr;
    const Game* game_ = nullptr;
    uint32_t startMs_ = 0;
    int16_t barDrawn_ = 0;      // pixels of the bar already filled
    bool done_ = false;
};
