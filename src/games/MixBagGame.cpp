// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#include "MixBagGame.h"

#include <esp_system.h>   // esp_random(), for the deal and the shuffle

#include "MixBagLayout.h"
#include "engine/AppRegistry.h"
#include "ui/Stops.h"

using Lang::tr;
using MixBag::Mode;
namespace ML = MixBagLayout;

namespace {
/* Timed moves on by itself: long enough to see which answer was right, and
 * longer when the player's was not. The clock is stopped meanwhile. */
constexpr uint32_t RIGHT_HOLD_MS = 900;
constexpr uint32_t WRONG_HOLD_MS = 2600;
/* A press this soon after was meant for the answer still on show. */
constexpr uint32_t DEAF_MS = 400;
constexpr const char* MODE_KEY = "mixMode";
constexpr const char* PRACTICE_BEST_KEY = "mixPracBest";
const char* bestKey(Mode mode) { return mode == Mode::Timed ? mixBagAppMetadata().score->bestKey : PRACTICE_BEST_KEY; }
}

const char* MixBagGame::title() const { return mixBagAppMetadata().title; }

uint32_t MixBagGame::best(AppContext& host, Mode mode) const {
    return host.getScore(bestKey(mode), 0);
}

void MixBagGame::begin(AppContext& host) {
    mode_ = host.getScore(MODE_KEY, 0) == 1 ? Mode::Timed : Mode::Practice;
    phase_ = Phase::Choose;
    run_ = MixBag::Run();
    ladder_.start(MixBag::LEVEL_COUNT, host.courseLevel());
    justUp_ = newLevel_ = false;
    markFullDirty();
}

/* The choice is a menu, and a finished game is a result: neither is a game
 * to come back to. */
Game::Keep MixBagGame::keepsGame() const {
    return phase_ == Phase::Play && !none_ && run_.ending() == MixBag::Ending::None && run_.begun() ? Keep::Ask
                                                                                                   : Keep::No;
}

/* Also after the saver, sleep and the lock screen. The practice record was
 * closed if the game was left, so it is opened again. */
void MixBagGame::resume(AppContext& host, uint32_t awayMs) {
    run_.away(awayMs);
    movedOn(moveOnAt_, awayMs);
    movedOn(deafUntil_, awayMs);
    if (phase_ != Phase::Choose && !recording_) record(host);
}

void MixBagGame::end(AppContext& host) {
    host.practiceEnd();
    recording_ = false;
}

void MixBagGame::record(AppContext& host) {
    host.practiceBegin(Quiz::SUBJECT_COUNT);
    recording_ = true;
}

/* Every playable game is asked whether it is a quiz; none is known here. */
void MixBagGame::collect(AppContext& host) {
    quizCount_ = 0;
    subjectsOffered_ = 0;
    for (uint8_t i = 0; quizCount_ < MixBagDeal::QUIZ_MAX; ++i) {
        Quiz::Source s;
        if (!host.quizAt(i, s)) break;
        if (s.provider == nullptr) continue;
        place_[quizCount_] = i;
        subject_[quizCount_] = static_cast<uint8_t>(s.provider->subject);
        if (s.offered) subjectsOffered_ |= 1u << subject_[quizCount_];
        ++quizCount_;
    }
}

void MixBagGame::startRun(AppContext& host, Mode mode) {
    mode_ = mode;
    host.setScore(MODE_KEY, mode == Mode::Timed ? 1 : 0);
    collect(host);
    bag_.reset();
    run_.start(mode);
    if (!recording_) record(host);
    phase_ = Phase::Play;
    newBest_ = false;
    justUp_ = false;
    newQuestion(host);
    markFullDirty();
}

void MixBagGame::newQuestion(AppContext& host) {
    /* Asked again for every question, so a game hidden or shown from the
     * console while this one is open counts from here. */
    uint64_t offered = 0;
    for (uint8_t i = 0; i < quizCount_; ++i) {
        Quiz::Source s;
        if (host.quizAt(place_[i], s) && s.offered) offered |= static_cast<uint64_t>(1) << i;
    }
    selected_ = -1;
    answered_ = false;
    newLevel_ = justUp_;
    justUp_ = false;
    moveOnAt_ = 0;
    deafUntil_ = 0;
    drawnPanel_ = false;
    drawnHeader_ = false;
    drawnNote_ = false;
    for (uint8_t& b : drawnButton_) b = 0xFF;

    none_ = true;
    for (uint8_t tries = 0; tries < 4 && none_; ++tries) {
        if (!bag_.next(offered, subject_, esp_random(), ticket_)) {
            markFullDirty();
            return;
        }
        host.quizAt(place_[ticket_.quiz], source_);
        if (!ticket_.again) {
            const Quiz::Provider& p = *source_.provider;
            ticket_.track = static_cast<uint8_t>(esp_random() % p.tracks);
            ticket_.level = MixBag::questionLevel(host.courseLevelOf(p.id, ticket_.track), ladder_.level());
            ticket_.seed = esp_random();
        }
        none_ = !Quiz::ask(*source_.provider, ticket_.track, ticket_.level, ticket_.seed, q_, Quiz::speech());
    }
    madeIn_ = Lang::current();
    subjectsOffered_ |= 1u << subject_[ticket_.quiz];
    for (uint8_t i = 0; i < 4; ++i) order_[i] = i;
    for (uint8_t i = 3; i > 0; --i) {
        const uint8_t j = static_cast<uint8_t>(esp_random() % (i + 1u));
        const uint8_t t = order_[i];
        order_[i] = order_[j];
        order_[j] = t;
    }
    run_.asked(millis());
    drawnSecond_ = 0xFFFF;
    markDirty();
}

/* The same question in the language current now. */
void MixBagGame::makeQuestion() {
    Quiz::ask(*source_.provider, ticket_.track, ticket_.level, ticket_.seed, q_, Quiz::speech());
    madeIn_ = Lang::current();
}

/* `button` is -1 when a question's own clock ran out. */
void MixBagGame::answer(AppContext& host, int8_t button) {
    const uint32_t now = millis();
    const bool right = button >= 0 && order_[button] == 0;
    selected_ = button;
    answered_ = true;
    const uint8_t subject = subject_[ticket_.quiz];
    host.practiceAnswer(static_cast<uint8_t>(subject + 1), right, run_.waitedMs(now));
    run_.answer(static_cast<Quiz::Subject>(subject), right, now);
    keepScore(host);
    if (!right) bag_.missed(ticket_);
    const Course::Ladder::Step step = ladder_.answer(right);
    if (step != Course::Ladder::Step::Stay) host.setCourseLevel(ladder_.level());
    justUp_ = step == Course::Ladder::Step::Up;
    if (justUp_) {
        host.playSound(Sound::LevelUp);
        host.pulseRgb(0, 255, 40, 450);
    } else {
        right ? host.beepOk() : host.beepError();
    }
    if (mode_ == Mode::Timed) {
        moveOnAt_ = now + (right ? RIGHT_HOLD_MS : WRONG_HOLD_MS);
        if (moveOnAt_ == 0) moveOnAt_ = 1;
    }
    drawnNote_ = false;
    drawnHeader_ = false;
    markDirty();
}

/* With the answer, not at the end: Home is one press, and it can come before
 * the chart does. The worst is of whole games, so it waits for the end. */
void MixBagGame::keepScore(AppContext& host) {
    if (run_.score() == 0 || host.consolePlayerActive() == 0xFF) return;
    if (run_.score() > best(host, mode_)) {
        newBest_ = true;
        host.setScore(bestKey(mode_), run_.score());
    }
    if (run_.ending() != MixBag::Ending::None) host.saveBestScore(bestKey(mode_), run_.score(), false);
}

void MixBagGame::finish(AppContext& host) {
    bestShown_ = best(host, mode_);
    /* Guest's best is not kept, so it is what this game made. */
    if (bestShown_ < run_.score()) bestShown_ = run_.score();
    host.playSound(newBest_ ? Sound::HighScore : Sound::GameOver);
    phase_ = Phase::Result;
    markFullDirty();
}

void MixBagGame::updatePlay(AppContext& host, const TouchPoint& touch) {
    const uint32_t now = millis();
    if (none_) {
        if (touch.justPressed) host.goHome();
        return;
    }
    if (answered_) {
        const bool due = moveOnAt_ != 0 && static_cast<int32_t>(now - moveOnAt_) >= 0;
        if (!due && !touch.justPressed) return;
        if (run_.ending() != MixBag::Ending::None) finish(host);
        else newQuestion(host);
        if (phase_ == Phase::Play && !touch.justPressed) deafUntil_ = now + DEAF_MS == 0 ? 1 : now + DEAF_MS;
        return;
    }
    if (run_.clocked()) {
        const uint32_t left = run_.leftMs(now);
        if (left == 0) {
            if (run_.rules().eachQuestion) {
                answer(host, -1);
            } else {
                run_.timeUp(now);
                keepScore(host);
                finish(host);
            }
            return;
        }
        const uint16_t second = MixBag::seconds(left);
        if (second != drawnSecond_) {
            if (second <= 5 && drawnSecond_ != 0xFFFF) host.playSound(Sound::Countdown);
            markDirty();
        }
    }
    if (deafUntil_ != 0 && static_cast<int32_t>(now - deafUntil_) >= 0) deafUntil_ = 0;
    if (!touch.justPressed || deafUntil_ != 0) return;
    /* An answer the press is really inside wins before the slop is tried:
     * portrait's rows are closer than the slop. */
    const ML::Layout l = ML::layoutFor(host.display().width(), host.display().height());
    for (const int16_t slop : {static_cast<int16_t>(0), static_cast<int16_t>(TOUCH_HIT_SLOP)}) {
        for (uint8_t i = 0; i < 4; ++i) {
            if (ML::answerRect(l, i).contains(touch.x, touch.y, slop)) {
                answer(host, static_cast<int8_t>(i));
                return;
            }
        }
    }
}

void MixBagGame::update(AppContext& host, const TouchPoint& touch) {
    if (phase_ == Phase::Play) {
        /* A question's picture is only to look at, whatever a quiz draws it
         * from: Fingers' hands are fills and outlines, as buttons are. */
        Ui::setBoardStops(ML::layoutFor(host.display().width(), host.display().height()).panel, false);
        updatePlay(host, touch);
        return;
    }
    Ui::clearBoardStops();
    if (!touch.justPressed) return;
    const int16_t w = host.display().width(), h = host.display().height();
    if (phase_ == Phase::Choose) {
        for (uint8_t i = 0; i < 2; ++i) {
            if (!ML::modeRect(w, h, i).contains(touch.x, touch.y, 0)) continue;
            host.playSound(Sound::Select);
            startRun(host, static_cast<Mode>(i));
            return;
        }
        return;
    }
    if (phase_ == Phase::Days) {
        updateDays(host, touch, w, h);
        return;
    }
    if (ML::footRect(w, h, 0).contains(touch.x, touch.y, 0)) {
        host.playSound(Sound::Select);
        startRun(host, mode_);
    } else if (ML::footRect(w, h, 1).contains(touch.x, touch.y, 0)) {
        host.playSound(Sound::Select);
        dayView_ = 0;
        loadDays(host);
        phase_ = Phase::Days;
        markFullDirty();
    } else if (ML::footRect(w, h, 2).contains(touch.x, touch.y, 0)) {
        host.goHome();
    }
}

void MixBagGame::updateDays(AppContext& host, const TouchPoint& touch, int16_t w, int16_t h) {
    if (ML::footRect(w, h, 0).contains(touch.x, touch.y, 0)) {
        startRun(host, mode_);
    } else if (ML::footRect(w, h, 1).contains(touch.x, touch.y, 0)) {
        phase_ = Phase::Result;
        markFullDirty();
    } else if (ML::footRect(w, h, 2).contains(touch.x, touch.y, 0)) {
        host.goHome();
        return;
    } else {
        /* Round and round, past the subjects with nothing in them. */
        const bool back = ML::dayPrev().contains(touch.x, touch.y, TOUCH_HIT_SLOP);
        if (!back && !ML::dayNext(w).contains(touch.x, touch.y, TOUCH_HIT_SLOP)) return;
        constexpr uint8_t VIEWS = Quiz::SUBJECT_COUNT + 1;
        for (uint8_t i = 0; i < VIEWS; ++i) {
            dayView_ = static_cast<uint8_t>((dayView_ + (back ? VIEWS - 1 : 1)) % VIEWS);
            if (dayView_ == 0 || host.practiceSummary(dayView_).tried > 0) break;
        }
        loadDays(host);
        markDirty();
    }
    host.playSound(Sound::Select);
}

void MixBagGame::loadDays(AppContext& host) { dayCount_ = host.practiceDays(dayView_, dayKey_, daySum_); }

void MixBagGame::renderStatic(AppContext& host) {
    Ui::Renderer& tft = host.display();
    if (phase_ == Phase::Play && !none_ && madeIn_ != Lang::current()) makeQuestion();
    Ui::clear(tft);
    host.drawTopBar(title());
    drawnPanel_ = false;
    drawnHeader_ = false;
    drawnNote_ = false;
    drawnSecond_ = 0xFFFF;
    for (uint8_t& b : drawnButton_) b = 0xFF;
    if (phase_ == Phase::Choose) renderChoose(host);
    if (phase_ == Phase::Result) renderResult(host);
}

void MixBagGame::renderDynamic(AppContext& host) {
    Ui::Renderer& tft = host.display();
    if (phase_ == Phase::Days) {
        renderDays(host);
        return;
    }
    if (phase_ != Phase::Play) return;
    if (answered_ && !drawnNote_ && !none_) {
        /* An explanation taller than its box moves the question over it. */
        const ML::Layout l = ML::layoutFor(tft.width(), tft.height());
        const ML::Look look = lookOf();
        char lines[NOTE_LINES][Ui::WRAP_LINE_MAX];
        if (ML::noteGrows(l, look, noteLines(tft, ML::noteBox(l, look).w, lines), ML::notePitch())) drawnPanel_ = false;
    }
    if (!drawnPanel_) drawPanel(tft);
    if (none_) return;
    if (!drawnHeader_) drawHeader(tft);
    drawClock(tft);
    if (!drawnNote_) drawNote(tft);
    drawAnswers(tft);
}
