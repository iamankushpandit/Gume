// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#pragma once

#include "engine/Course.h"
#include "engine/Game.h"
#include "LevelGoal.h"
#include "ui/Ui.h"

#include "CircuitsCourse.h"
#include "catalog/GameListings.h"

/* A course in electric circuits, built rather than answered: the player
 * fills the sockets of a half-made circuit from a tray of parts, then
 * switches the power on and sees what it does. The levels, the puzzles and
 * the arithmetic are in CircuitsCourse.h and CircuitSim.h; this is the
 * screen. CircuitsGame.cpp is the flow and the input, CircuitsDraw.cpp every
 * pixel. */
class CircuitsGame : public AppGame {
public:
    const char* title() const override;
    void begin(AppContext& host) override;
    void update(AppContext& host, const TouchPoint& touch) override;
    /* Nothing here clears the screen but entering it. A new puzzle clears the
     * board's own area; everything else -- a part placed, the power going on,
     * the switches opening and closing -- repaints only the edges whose
     * picture changed, each by a function that paints its whole box. */
    void renderStatic(AppContext& host) override;
    void renderDynamic(AppContext& host) override;
    Keep keepsGame() const override;
    void resume(AppContext& host, uint32_t awayMs) override;
#if GUME_HAS_NAV_KEYS
    bool repaintUnderRing(AppContext& host, const Rect& box) override;
#endif

private:
    enum class Phase : uint8_t { Learn, Build, Powered };
    enum class Outcome : uint8_t { Failed, Solved, Shown };
    enum class LineKind : uint8_t { Goal, Good, Bad, Told };

    void startLevel();
    void startLesson();
    void newPuzzle();
    void place(uint8_t edge);
    void powerOn(AppContext& host);
    void afterPower(AppContext& host);
    void goalLine();

    /* What the board is showing: nothing powered, or one of the two ways the
     * switches can be. */
    const Circuit::Sim* shown() const;
    bool switchesClosed() const { return phase_ == Phase::Powered && !showOff_; }
    uint16_t edgeCode(uint8_t edge) const;
    uint16_t wireColour(uint8_t edge) const;

    void drawEdge(Ui::Renderer& tft, uint8_t edge) const;
    void drawJunctions(Ui::Renderer& tft) const;
    void drawVolts(Ui::Renderer& tft) const;
    void drawTrayButton(Ui::Renderer& tft, uint8_t index) const;
    void drawPower(Ui::Renderer& tft) const;
    void drawCard(Ui::Renderer& tft) const;

    Course::Ladder ladder_;
    LevelGoal goal_;                // the dots beside the level
    Course::QuestionDeck deck_;
    CircuitsCourse::Question q_;
    Circuit::Sim on_;
    Circuit::Sim off_;
    uint16_t item_ = 0;
    uint8_t questionLevel_ = 1;
    bool announce_ = false;
    bool banner_ = false;

    Phase phase_ = Phase::Build;
    /* Which card of the lesson is up, while phase_ is Learn. */
    uint8_t card_ = 0;
    Outcome outcome_ = Outcome::Failed;
    uint8_t selected_ = 0;
    /* The first time the power goes on is the one that moves the ladder. */
    bool tried_ = false;
    uint8_t fails_ = 0;
    bool showOff_ = false;
    uint32_t poweredAt_ = 0;
    uint32_t until_ = 0;

    uint16_t score_ = 0;
    uint16_t attempts_ = 0;
    uint16_t streak_ = 0;
    uint16_t bestStreak_ = 0;

    /* The line under the header, in English: the goal or "Here is one way.",
     * translated as it is drawn. A verdict is kept as the verdict and told
     * as it is drawn, from `verdict_`, `q_.goal` and `on_`, so a game kept
     * across a change of language never holds the old language's words. */
    char line_[64] = "";
    LineKind lineKind_ = LineKind::Goal;
    CircuitsCourse::Verdict verdict_ = CircuitsCourse::Verdict::Works;

    bool drawnHeader_ = false;
    bool drawnLine_ = false;
    bool drawnBoard_ = false;
    bool drawnTray_ = false;
    bool drawnCard_ = false;
    uint8_t drawnSelected_ = 0xFF;
    uint8_t drawnPower_ = 0xFF;
    uint16_t drawnEdge_[Circuit::EDGES] = {};
};
