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

struct AppMetadata;

const AppMetadata& diceAppMetadata();

/* A dice roller: pick one, two or three dice and throw them.
 *
 * There is no score. A "best total" here would be pure luck, reachable in a
 * handful of taps and then frozen at 18 forever, so it would only add a dead
 * row to the Scores app. The metadata leaves score null, as Trace does. */
class DiceGame : public AppGame {
public:
    const char* title() const override;
    void begin(AppContext& host) override;
    void update(AppContext& host, const TouchPoint& touch) override;
    /* Two-phase. Already partial -- it wiped a band rather than the screen --
     * so the gain here is narrowing that band while the dice are tumbling.
     * See docs/RENDER_AUDIT.md. */
    void renderStatic(AppContext& host) override;
    void renderDynamic(AppContext& host) override;
    Keep keepsGame() const override;
    bool playsInPortrait() const override { return true; }
    void resume(AppContext& host, uint32_t awayMs) override;

private:
    static constexpr uint8_t MAX_DICE = 3;
    /* How long the faces tumble, and how often they change while they do.
     * 90ms is fast enough to read as a throw rather than a slideshow, and slow
     * enough that a player can see individual faces go past. */
    static constexpr uint32_t TUMBLE_MS = 1000;
    static constexpr uint32_t TUMBLE_STEP_MS = 90;

    Rect countRect(uint8_t index, int16_t w, int16_t h) const;
    Rect rollRect(int16_t w, int16_t h) const;
    Rect dieRect(uint8_t index, int16_t w, int16_t h) const;
    /* The band that changes between throws. Everything outside it is chrome
     * and is painted only on a full render. */
    Rect activeBand(int16_t w, int16_t h) const;

    void drawDie(Ui::Renderer& tft, const Rect& r, uint8_t face) const;
    void reroll();

    uint8_t count_ = 2;
    uint8_t faces_[MAX_DICE] = {1, 1, 1};
    bool rolling_ = false;
    bool thrown_ = false;

    /* Whether the previous paint was also a tumbling frame. While that stays
     * true the status line under the dice reads "Rolling..." and does not
     * move, so only the dice themselves need clearing. */
    bool drawnRolling_ = false;   // false until the first throw, so no total is shown
    uint32_t rollUntilMs_ = 0;
    uint32_t nextTumbleMs_ = 0;
};
