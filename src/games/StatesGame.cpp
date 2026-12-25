// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#include "StatesGame.h"
#include "engine/AppRegistry.h"
#include "ui/Lang.h"
#include "ui/Stops.h"

using Lang::tr;

namespace {
String fitLabel(Ui::Renderer& tft, const String& in, int16_t maxW, uint8_t font) {
    /* Ui::fitted() ends between characters, which a translated line needs:
     * cutting a byte at a time split a two-byte letter in half. */
    return Ui::fitted(tft, in, maxW, font);
}

}

const char* StatesGame::title() const {
    return statesAppMetadata().screenTitle != nullptr
        ? statesAppMetadata().screenTitle
        : statesAppMetadata().title;
}

/* Two layouts, one per canvas (Game::playsInPortrait()). Landscape is the
 * one this screen always had, number for number: the subject large, the
 * question under it and a 2x2 of answers. Portrait stacks the same pieces on
 * the turned canvas with the answers as full-width rows, the frame the
 * name-it-then-its-capital games use (Flags, State Flags, State Maps), here
 * taller because there is no picture above them. Every draw and hit test
 * asks layoutFor() with the canvas it has now, so a device pivoted
 * mid-question redraws the same question the other way up. */
namespace {
struct Layout {
    int16_t subjectY;              // centre of the subject, font 4
    int16_t promptY;               // and of the question under it, font 2
    int16_t buttonX, buttonTop, buttonW, buttonH;
    uint8_t cols;                  // answers per row
    int16_t colStep, rowStep;
};

constexpr Layout layoutFor(int16_t w, int16_t h) {
    return h > w
        ? Layout{90, 130, 12, 160, static_cast<int16_t>(w - 24), 34, 1, 0, 40}
        : Layout{72, 112, 6, 150, 150, 36, 2, 158, 40};
}

constexpr Layout LAND = layoutFor(GAME_CANVAS_WIDTH, GAME_CANVAS_HEIGHT);
constexpr Layout PORT = layoutFor(GAME_CANVAS_HEIGHT, GAME_CANVAS_WIDTH);
static_assert(LAND.buttonTop + LAND.rowStep + LAND.buttonH + Ui::BUTTON_SHADOW_DY <= GAME_CANVAS_HEIGHT &&
                  PORT.buttonTop + 3 * PORT.rowStep + PORT.buttonH + Ui::BUTTON_SHADOW_DY <= GAME_CANVAS_WIDTH,
              "the answers would leave the canvas");
/* Font 4 is 26px tall and font 2 16px. The widest subject, New Hampshire,
 * is 179px at font 4 and the widest question, "is the postal code of which
 * state?", 216px at font 2 (TFT_eSPI's widths): both inside the 240px
 * canvas, the question with the 8px a side fitLabel() keeps. */
static_assert(PORT.subjectY - 13 > 31 + 16 && PORT.subjectY + 13 < PORT.promptY - 8 &&
                  PORT.promptY + 8 < PORT.buttonTop,
              "the portrait subject, question and answers would overlap");
}  // namespace

Rect StatesGame::tierRect(int16_t w) const {
    return Rect{static_cast<int16_t>(w / 2 - 28), 31, 56, 16};
}

Rect StatesGame::answerRect(uint8_t i, int16_t w, int16_t h) const {
    const Layout l = layoutFor(w, h);
    const int16_t col = i % l.cols;
    const int16_t row = i / l.cols;
    return Rect{static_cast<int16_t>(l.buttonX + col * l.colStep),
                static_cast<int16_t>(l.buttonTop + row * l.rowStep), l.buttonW, l.buttonH};
}

namespace SC = StatesCourse;

/* The states of the ladder's level; a deck item is a state and a direction. */
void StatesGame::startLevel() {
    states_ = 0;
    for (uint8_t i = 0; i < STATE_COUNT && states_ < sizeof(pool_); ++i) {
        if (SC::asks(ladder_.level(), STATE_FACTS[i].tier)) pool_[states_++] = i;
    }
    deck_.reset(SC::poolSize(ladder_.level(), states_));
}

bool StatesGame::canOffer(const StateFact* cand, bool close) const {
    if (cand == nullptr || cand == current_) return false;
    if (!SC::offers(ladder_.level(), cand->tier)) return false;
    const char* mine = SC::label(mode_, current_->name, current_->capital, current_->code);
    if (strcmp(SC::label(mode_, cand->name, cand->capital, cand->code), mine) == 0) return false;
    if (close && cand->code[0] != current_->code[0]) return false;
    for (uint8_t j = 0; j < OPTION_COUNT; ++j) {
        if (options_[j] == cand) return false;
    }
    return true;
}

void StatesGame::newQuestion() {
    const uint8_t level = ladder_.level();
    if (states_ == 0) { current_ = nullptr; return; }
    item_ = deck_.next(esp_random());
    const uint8_t dirs = SC::dirCount(level);
    current_ = &STATE_FACTS[pool_[(item_ / dirs) % states_]];
    mode_ = SC::dirAt(level, static_cast<uint8_t>(item_ % dirs));

    correctBtn_ = static_cast<uint8_t>(random(OPTION_COUNT));
    for (uint8_t i = 0; i < OPTION_COUNT; ++i) options_[i] = current_;
    for (uint8_t i = 0; i < OPTION_COUNT; ++i) {
        if (i == correctBtn_) continue;
        /* Close wrong answers first where the level asks for them -- the
         * eight M states for MA -- then anything the level offers. */
        for (uint8_t pass = SC::prefersClose(level) ? 0 : 1; pass < 2 && options_[i] == current_; ++pass) {
            for (uint8_t attempt = 0; attempt < 40; ++attempt) {
                const StateFact* cand = &STATE_FACTS[random(STATE_COUNT)];
                if (!canOffer(cand, pass == 0)) continue;
                options_[i] = cand;
                break;
            }
        }
        /* Every question has three: test/host/states_course_test.cpp. */
        if (options_[i] == current_) {
            for (uint8_t k = 0; k < STATE_COUNT; ++k) {
                if (!canOffer(&STATE_FACTS[k], false)) continue;
                options_[i] = &STATE_FACTS[k];
                break;
            }
        }
    }

    selected_ = -1;
    phase_ = Phase::Asking;
    feedbackUntil_ = 0;
    markFullDirty();
}

void StatesGame::begin(AppContext& host) {
    uint8_t stored = host.courseLevel();
    if (stored == 0) {
        /* A player who climbed the old tiers starts where they were. */
        const uint8_t tier = static_cast<uint8_t>(host.getScore("stateTier", 1));
        stored = tier >= 3 ? 6 : (tier == 2 ? 4 : 1);
    }
    ladder_.start(SC::LEVEL_COUNT, stored);
    announce_ = false;
    score_ = 0;
    rounds_ = 0;
    current_ = nullptr;
    startLevel();
    newQuestion();
}

/* The feedback pause is the only clock: moved on, so the right answer is
 * still on show when the player comes back. */
void StatesGame::resume(AppContext& host, uint32_t awayMs) {
    (void)host;
    if (phase_ == Phase::Feedback) {
        movedOn(feedbackUntil_, awayMs);
    }
}

void StatesGame::update(AppContext& host, const TouchPoint& touch) {
    const uint32_t now = millis();

    if (phase_ == Phase::Feedback && now >= feedbackUntil_) {
        newQuestion();
        return;
    }
    if (!touch.justPressed) return;

    if (phase_ != Phase::Asking) return;
    /* The level button steps up one and wraps, as the tier button did; after
     * the phase test, so a tap during feedback does not throw it away. */
    const int16_t w = host.display().width(), h = host.display().height();
    if (tierRect(w).contains(touch.x, touch.y, TOUCH_HIT_SLOP)) {
        ladder_.setLevel(ladder_.atTop() ? 1 : static_cast<uint8_t>(ladder_.level() + 1));
        host.setCourseLevel(ladder_.level());
        host.playSound(Sound::Select);
        startLevel();
        announce_ = true;
        newQuestion();
        return;
    }
    if (current_ == nullptr) return;

    /* The portrait rows are 6px apart and the slop is 8, so a press near the
     * top of a lower button also fell inside the one above it, and the first
     * match won. A button the press is really inside wins first, as in
     * Flags. */
    int8_t hit = -1;
    for (uint8_t i = 0; i < OPTION_COUNT && hit < 0; ++i) {
        if (answerRect(i, w, h).contains(touch.x, touch.y, 0)) hit = static_cast<int8_t>(i);
    }
    for (uint8_t i = 0; i < OPTION_COUNT && hit < 0; ++i) {
        if (answerRect(i, w, h).contains(touch.x, touch.y, TOUCH_HIT_SLOP)) hit = static_cast<int8_t>(i);
    }
    for (uint8_t i = 0; i < OPTION_COUNT; ++i) {
        if (static_cast<int8_t>(i) != hit) continue;

        selected_ = static_cast<int8_t>(i);
        lastCorrect_ = (i == correctBtn_);
        ++rounds_;
        announce_ = false;
        if (lastCorrect_) ++score_;
        if (!lastCorrect_) deck_.missed(item_);   // before the ladder moves
        const Course::Ladder::Step step = ladder_.answer(lastCorrect_);
        if (step != Course::Ladder::Step::Stay) {
            host.setCourseLevel(ladder_.level());
            startLevel();
        }
        if (step == Course::Ladder::Step::Up) {
            announce_ = true;   // named over the next question
            host.pulseRgb(0, 255, 40, 450);
            host.playSound(Sound::LevelUp);
        } else {
            lastCorrect_ ? host.beepOk() : host.beepError();
        }
        host.saveBestScore(statesAppMetadata().score->bestKey, score_, false);
        feedbackUntil_ = now + 1600UL;
        phase_ = Phase::Feedback;
        markFullDirty();
        return;
    }
}

void StatesGame::render(AppContext& host) {
    Ui::Renderer& tft = host.display();
    const int16_t w = tft.width(), h = tft.height();
    const Layout l = layoutFor(w, h);
    Ui::clear(tft);
    host.drawTopBar(title());

    tft.setTextDatum(TL_DATUM);
    tft.setTextColor(Ui::text(), Ui::bg());
    char buf[48];
    snprintf(buf, sizeof(buf), "%u/%u", score_, rounds_);
    tft.drawString(buf, 8, 33, 2);

    snprintf(buf, sizeof(buf), tr("Level %u"), static_cast<unsigned>(ladder_.level()));
    Ui::drawButton(tft, tierRect(w), buf, Ui::panel(), Ui::outline(), Ui::text(), false, 1);
    const bool justUp = announce_ && phase_ == Phase::Feedback;
    goal_.forget();
    goal_.draw(tft, ladder_, justUp, LevelGoal::besideButton(tierRect(w), static_cast<int16_t>(w - 8)));

    if (current_ == nullptr) {
        Ui::drawLabel(tft, Rect{20, 110, static_cast<int16_t>(w - 40), 20}, tr("No states available"),
                      Ui::error(), 2, Align::Center);
        return;
    }

    // Subject first and large, question underneath.
    tft.setTextDatum(MC_DATUM);
    tft.setTextColor(Ui::readOn(Ui::rgb(90, 170, 255), Ui::bg()), Ui::bg());
    tft.drawString(SC::subject(mode_, current_->name, current_->capital, current_->code),
                   static_cast<int16_t>(w / 2), l.subjectY, 4);

    const bool done = (phase_ == Phase::Feedback);
    tft.setTextColor(Ui::readOn(done ? (lastCorrect_ ? Ui::success() : Ui::error()) : Ui::text(), Ui::bg()), Ui::bg());

    char prompt[144];
    if (done) {
        /* A state's name, capital and code are proper names and stay as
         * they are; the sentence round them is translated whole. */
        snprintf(prompt, sizeof(prompt), lastCorrect_ ? tr("Yes! %s") : tr("It is %s"),
                 SC::label(mode_, current_->name, current_->capital, current_->code));
    } else if (announce_) {
        SC::levelLine(ladder_.level(), prompt, sizeof(prompt), Lang::tr);   // a step up
        tft.setTextColor(Ui::readOn(Ui::rgb(255, 200, 0), Ui::bg()), Ui::bg());
    } else {
        snprintf(prompt, sizeof(prompt), "%s", SC::question(mode_, Lang::tr));
    }
    tft.drawString(fitLabel(tft, prompt, static_cast<int16_t>(w - 16), 2), static_cast<int16_t>(w / 2),
                   l.promptY, 2);
    /* Under the question, in the rows left before the answers. */
    if (!justUp) {
        const int16_t top = static_cast<int16_t>(l.promptY + 11);
        LevelGoal::line(tft, ladder_, Rect{8, top, static_cast<int16_t>(w - 16),
                                           static_cast<int16_t>(l.buttonTop - 3 - top)}, Ui::Type::Text);
    }

    for (uint8_t i = 0; i < OPTION_COUNT; ++i) {
        const StateFact* opt = options_[i];
        if (opt == nullptr) continue;

        uint16_t fill = Ui::panel();
        uint16_t tc   = Ui::text();
        if (done) {
            if (i == correctBtn_) { fill = Ui::success(); tc = Ui::inkFor(fill); }
            else if (i == static_cast<uint8_t>(selected_)) { fill = Ui::error(); tc = Ui::inkFor(fill); }
        }
        const Rect r = answerRect(i, w, h);
        const char* label = SC::label(mode_, opt->name, opt->capital, opt->code);
        /* The whole name, which drawButton() keeps whole (issue 194). */
        Ui::drawButton(tft, r, label, fill, Ui::outline(), tc, false, Ui::Type::Text);
    }
    /* The d-pad starts on the first answer, not on Level, where one OK too
     * many moved the player to another level, which is kept (issue 176).
     * The same rect for every question, so a new one leaves the ring where
     * the player put it. */
    Ui::setNextStop(tft, answerRect(0, w, h));
    tft.setTextDatum(TL_DATUM);
}
