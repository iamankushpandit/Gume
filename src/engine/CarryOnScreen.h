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
#include "ui/Lang.h"
#include "ui/Ui.h"

struct AppDefinition;

/* The one question the runtime asks on the way back into a game that was
 * left with something in it: carry on, or start a new one.
 *
 * It is the runtime's own screen, not a game's, so that forty games do not
 * each draw one and no game can forget to. It is shown as the game it stands
 * in front of -- the same title in the top bar, the same canvas and rotation
 * -- and takes no decision itself: the runtime reads take() after update()
 * and either resumes the game or begins it. See Game::keepsGame().
 *
 * The rotation is the game's answer, passed in: a game played upright is
 * asked about upright, as its splash is (SplashScreen). Without it the
 * question lay on its side in front of every such game on a console held
 * upright (issue 168). */
class CarryOnScreen : public Game {
public:
    enum class Choice : uint8_t { None, CarryOn, NewGame };

    /** Which game is waiting, and whether it is played upright
     *  (Game::playsInPortrait()). Call before begin(). */
    void offer(const AppDefinition& app, bool upright) {
        app_ = &app;
        upright_ = upright;
        ask(Lang::tr("Carry on?"), Lang::tr("Your game is where you left it."),
            Lang::tr("Carry on"), Lang::tr("New game"));
    }
    /* The same screen asking something else in front of the same game: an
     * invitation to join (BrainoApp::askJoin()). The first answer is the
     * filled one. Copied, so the caller's buffers may go. */
    void ask(const char* headline, const char* sentence, const char* yes, const char* no);
    /** What was pressed since the last call; None until something is. */
    Choice take() {
        const Choice chosen = choice_;
        choice_ = Choice::None;
        return chosen;
    }

    const char* title() const override;
    void begin(GameHost& host) override;
    void update(GameHost& host, const TouchPoint& touch) override;
    void renderStatic(GameHost& host) override;
    /* On the canvas the game it asks about is drawn on, either way up. */
    bool playsInPortrait() const override { return upright_; }
    /* Leaving the question is not leaving a game: the game it asks about is
     * still waiting, and this screen has nothing of its own to keep. */
    Keep keepsGame() const override { return Keep::No; }

private:
    const AppDefinition* app_ = nullptr;
    Choice choice_ = Choice::None;
    bool upright_ = false;
    char headline_[64] = {};
    char sentence_[96] = {};
    char yes_[32] = {};
    char no_[32] = {};
};
