// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#include "BodySystemsGame.h"

#include "engine/AppRegistry.h"
#include "ui/Stops.h"

namespace BC = BodySystemsCourse;
namespace BL = BodySystemsLayout;

namespace {
Rect rect(const BL::Box& b) { return Rect{b.x, b.y, b.w, b.h}; }
}  // namespace

const char* BodySystemsGame::title() const { return bodySystemsAppMetadata().title; }

void BodySystemsGame::begin(AppContext& host) {
    score_ = 0;
    streak_ = 0;
    ladder_.start(BC::LEVEL_COUNT, host.courseLevel());
    deck_.reset(BC::poolSize(ladder_.level()));
    openLevel();
}

void BodySystemsGame::openLevel() {
    phase_ = Phase::Open;
    slipped_ = false;
    climbed_ = false;
    found_ = 0;
    said_ = -1;
    setFigure();
    markFullDirty();
}

void BodySystemsGame::newQuestion() {
    item_ = deck_.next(esp_random());
    BC::make(ladder_.level(), item_, esp_random(), q_);
    if (onBody()) BL::pins(q_.spot, pin_);
    phase_ = Phase::Ask;
    slipped_ = false;
    climbed_ = false;
    found_ = 0;
    said_ = -1;
    for (uint8_t& s : state_) s = PLAIN;
    setFigure();
    askAgain();
    drawnHeader_ = false;
    markDirty();
}

void BodySystemsGame::askAgain() {
    drawnWords_ = false;
    drawnFigure_ = false;
    drawnFoot_ = false;
    for (uint8_t& s : drawnState_) s = UNDRAWN;
}

Rect BodySystemsGame::answerRect(uint8_t i) const {
    return rect(onBody() ? BL::pinBox(*L_, pin_[i]) : L_->answer(i));
}

/* The answer a press is on: the one it is inside before the one it is near,
 * and on the body the place itself as well as its letter. */
int8_t BodySystemsGame::answerAt(const TouchPoint& touch) const {
    for (int16_t pad : {static_cast<int16_t>(0), static_cast<int16_t>(TOUCH_HIT_SLOP)}) {
        for (uint8_t i = 0; i < 4; ++i) {
            const Rect r = answerRect(i);
            if (r.contains(touch.x, touch.y, pad)) return static_cast<int8_t>(i);
        }
    }
    if (!onBody()) return -1;
    constexpr int32_t NEAR = 14;
    int32_t best = NEAR * NEAR;
    int8_t at = -1;
    for (uint8_t i = 0; i < 4; ++i) {
        const int32_t dx = touch.x - (L_->bodyX() + q_.spot[i].x);
        const int32_t dy = touch.y - (L_->bodyY() + q_.spot[i].y);
        if (dx * dx + dy * dy < best) {
            best = dx * dx + dy * dy;
            at = static_cast<int8_t>(i);
        }
    }
    return at;
}

void BodySystemsGame::update(AppContext& host, const TouchPoint& touch) {
    L_ = host.display().width() < host.display().height() ? &BL::PORTRAIT : &BL::LANDSCAPE;

    /* The body and the answers take a press while there is a question.
     * Once it is answered a press anywhere goes on, and Next says so. */
    if (phase_ == Phase::Open) {
        Ui::clearBoardStops();
    } else {
        Ui::setBoardStops(rect(L_->body), phase_ == Phase::Ask, rect(L_->answers()));
    }

    const uint32_t now = millis();
    if (now - beatMs_ >= BEAT_MS) {
        beatMs_ = now;
        if (drawnFigure_ && nextBeat()) markDirty();
    }

    if (!touch.justPressed) return;
    switch (phase_) {
        case Phase::Open:
            if (!rect(L_->start).contains(touch.x, touch.y, TOUCH_HIT_SLOP)) return;
            host.playSound(Sound::Select);
            newQuestion();
            markFullDirty();
            return;
        case Phase::Done:
            if (climbed_) {
                openLevel();
            } else {
                newQuestion();
            }
            return;
        case Phase::Ask: {
            const int8_t hit = answerAt(touch);
            if (hit >= 0 && state_[hit] == PLAIN) tap(host, static_cast<uint8_t>(hit));
            return;
        }
    }
}

void BodySystemsGame::tap(AppContext& host, uint8_t answer) {
    const bool order = q_.kind == BC::Kind::Order;
    const bool right = order ? q_.rank[answer] == found_ : q_.rank[answer] != BC::WRONG;
    drawnFoot_ = false;
    markDirty();
    if (!right) {
        slipped_ = true;
        said_ = static_cast<int8_t>(answer);
        if (!order) state_[answer] = BAD;   // in an order its turn still comes
        host.beepError();
        return;
    }
    said_ = -1;
    state_[answer] = ++found_;
    goTo(q_.spot[answer]);
    if (found_ < q_.need) {
        host.playSound(Sound::Step);
        return;
    }
    finish(host);
}

/* The first try is what counts: a question with a wrong tap in it is a miss,
 * however it ended. */
void BodySystemsGame::finish(AppContext& host) {
    phase_ = Phase::Done;
    if (slipped_) {
        streak_ = 0;
        deck_.missed(item_);   // before the ladder moves
    } else {
        ++score_;
        ++streak_;
        host.saveBestScore(bodySystemsAppMetadata().score->bestKey, score_, false);
    }
    const Course::Ladder::Step step = ladder_.answer(!slipped_);
    if (step != Course::Ladder::Step::Stay) {
        host.setCourseLevel(ladder_.level());
        deck_.reset(BC::poolSize(ladder_.level()));
    }
    climbed_ = step == Course::Ladder::Step::Up;
    if (climbed_) {
        host.pulseRgb(0, 255, 40, 450);
        host.playSound(Sound::LevelUp);
    } else {
        host.beepOk();
    }
    drawnWords_ = false;
    drawnHeader_ = false;
    /* An order's traveller is on its way to the last step, or sets out now
     * that it gives nothing away. Any other body changes only where the answer
     * lights something, takes something on or belongs to another system. */
    if (!onBody() && (go_ == Go::To || (go_ == Go::Round && q_.after == q_.system && !BC::somewhere(q_.lit)))) return;
    setFigure();
    drawnFigure_ = false;
}
