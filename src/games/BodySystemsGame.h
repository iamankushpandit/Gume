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
#include "engine/Course.h"
#include "BodySystemsCourse.h"
#include "BodySystemsLayout.h"
#include "LevelGoal.h"
#include "ui/Ui.h"
#include "catalog/GameListings.h"

/* A course about how the parts of the body work together, a system a level:
 * bones, muscles, breathing, blood, digestion, nerves, the senses, water,
 * defences and hormones, and all of them at once. Human Body asks what the
 * parts are; this asks what they do for each other.
 *
 * A level opens with its system drawn over the body and something travelling
 * along it. Most questions are done with the hands: tap four steps in order,
 * tap the body where the blood or a message goes next, find the part that
 * does not belong, pick the two systems that do a thing between them. A tap
 * that is wrong is said to be wrong and the player goes on to the end; the
 * first wrong one makes the question a miss for the ladder. Then a fact.
 *
 * The body is HumanBodyArt's, drawn by HumanBodyFigure as Human Body draws
 * it. Flow and input are in BodySystemsGame.cpp, the words and the answers in
 * BodySystemsDraw.cpp, the body and what travels in it in
 * BodySystemsScene.cpp, the course and the layout in pure headers. */
class BodySystemsGame : public AppGame {
public:
    const char* title() const override;
    void begin(AppContext& host) override;
    void update(AppContext& host, const TouchPoint& touch) override;
    void renderStatic(AppContext& host) override;
    void renderDynamic(AppContext& host) override;
    /* Nothing is timed, so there is no resume(). */
    Keep keepsGame() const override {
        return score_ > 0 || slipped_ || found_ > 0 || phase_ == Phase::Done ? Keep::Ask : Keep::No;
    }
    bool playsInPortrait() const override { return true; }
#if GUME_HAS_NAV_KEYS
    bool repaintUnderRing(AppContext& host, const Rect& box) override;
#endif

private:
    enum class Phase : uint8_t { Open, Ask, Done };
    /* What travels: nothing, round and round, or to a place to stand there. */
    enum class Go : uint8_t { None, Round, To };
    /* What an answer shows: untouched, tapped wrong, or the number of the
     * right tap it was. */
    static constexpr uint8_t PLAIN = 0;
    static constexpr uint8_t BAD = 0xFE;
    static constexpr uint8_t UNDRAWN = 0xFF;
    static constexpr uint32_t BEAT_MS = 60;

    void openLevel();
    void newQuestion();
    Rect answerRect(uint8_t i) const;
    int8_t answerAt(const TouchPoint& touch) const;
    void tap(AppContext& host, uint8_t answer);
    void finish(AppContext& host);
    void askAgain();     // everything of the question is to be painted

    bool onBody() const { return q_.kind == BodySystemsCourse::Kind::Next; }
    const char* hint(Ui::Renderer& tft, char* out, size_t size) const;
    void drawOpening(Ui::Renderer& tft);
    void drawHeader(Ui::Renderer& tft);
    void drawWords(Ui::Renderer& tft);
    void drawAnswer(Ui::Renderer& tft, uint8_t i);
    void drawWay(Ui::Renderer& tft);
    void drawFoot(Ui::Renderer& tft);
    void drawPin(Ui::Renderer& tft, uint8_t i);
    void drawLamp(Ui::Renderer& tft);

    void setFigure();
    void goTo(const BodySystemsCourse::Spot& spot);
    bool nextBeat();
    bool travellerAt(uint8_t system, uint16_t beat, float& x, float& y, bool& back) const;
    uint8_t travellers() const;
    uint8_t traveller(uint8_t k) const;
    void paintBody(Ui::Renderer& tft, const BodySystemsLayout::Box& clip);
    void paintTravellers(Ui::Renderer& tft);

    const BodySystemsLayout::Layout* L_ = &BodySystemsLayout::LANDSCAPE;
    Course::Ladder ladder_;
    LevelGoal goal_;
    Course::QuestionDeck deck_;
    BodySystemsCourse::Question q_ = {};
    BodySystemsLayout::Pin pin_[4] = {};
    uint32_t beatMs_ = 0;
    uint16_t item_ = 0;
    uint16_t score_ = 0;
    uint16_t streak_ = 0;
    Phase phase_ = Phase::Open;
    uint8_t state_[4] = {};
    uint8_t found_ = 0;             // right taps so far
    int8_t said_ = -1;              // the wrong answer the hint is about
    bool slipped_ = false;
    bool climbed_ = false;          // the answer on show moved the level up

    Go go_ = Go::None;
    BodySystemsCourse::Spot from_ = {}, to_ = {};
    uint16_t beat_ = 0;
    uint16_t drawnBeat_ = 0;
    uint8_t shown_ = 0;             // the system over the body, NO_SYSTEM for all
    uint8_t lamp_ = 0;              // with all of them, the one that is lit
    bool lit_ = false;              // the part the question is about is lit
    uint8_t drawnState_[4] = {};
    bool drawnHeader_ = false;
    bool drawnWords_ = false;
    bool drawnFigure_ = false;
    bool drawnFoot_ = false;
};
