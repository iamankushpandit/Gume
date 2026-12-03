// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#include "CircuitsGame.h"
#include "CircuitsLayout.h"
#include "engine/AppRegistry.h"

#include <esp_system.h>   // esp_random(), for dealing the puzzles

namespace {
namespace CC = CircuitsCourse;
namespace CL = CircuitsLayout;
using Circuit::EDGES;
using Circuit::Part;

/* How long a powered circuit is left on show. One whose switches matter is
 * shown with them closed, open, closed and open again. */
constexpr uint32_t SOLVED_MS = 1900;
constexpr uint32_t FAILED_MS = 2500;
constexpr uint32_t BOTH_WAYS_MS = 3200;
constexpr uint32_t SWITCH_EVERY_MS = 800;
constexpr uint32_t SHOWN_MS = 3600;
/* Powered this many times without it working, the course shows one way. */
constexpr uint8_t SHOW_AFTER = 3;

constexpr AppScoreInfo CIRCUITS_SCORE = {
    "circuits", "Circuits", "circBest", "pts", false
};

constexpr AppMetadata CIRCUITS_METADATA = {
    "circuits",
    "Circuits",
    nullptr,
    "Build & power.",
    "Circuits",
    "Build a circuit, then switch it on.",
    &CIRCUITS_SCORE,
    LauncherIcon::Circuits,
    42,
    true,
};
}

const AppMetadata& circuitsAppMetadata() {
    return CIRCUITS_METADATA;
}

const char* CircuitsGame::title() const {
    return circuitsAppMetadata().screenTitle != nullptr
        ? circuitsAppMetadata().screenTitle
        : circuitsAppMetadata().title;
}

/* A new visit, or New game from the Carry on card: the score starts over,
 * the level does not. */
void CircuitsGame::begin(AppContext& host) {
    score_ = 0;
    attempts_ = 0;
    streak_ = 0;
    bestStreak_ = static_cast<uint16_t>(host.getScore(circuitsAppMetadata().score->bestKey, 0));
    ladder_.start(CC::LEVEL_COUNT, host.courseLevel());
    startLevel();
    announce_ = false;
    startLesson();
}

/* A circuit half built is worth coming back to, and so is the score. */
Game::Keep CircuitsGame::keepsGame() const {
    return Keep::Ask;
}

/* A powered circuit stays on show for the rest of its time. */
void CircuitsGame::resume(AppContext& host, uint32_t awayMs) {
    (void)host;
    movedOn(until_, awayMs);
    movedOn(poweredAt_, awayMs);
}

void CircuitsGame::startLevel() {
    deck_.reset(CC::poolSize(ladder_.level()));
}

/* Before the first puzzle of a level, the parts it brings in: on every visit,
 * and again when the course steps up. A whole new picture, so a full repaint
 * -- as is each card after it, and the first puzzle after the last. */
void CircuitsGame::startLesson() {
    questionLevel_ = ladder_.level();
    banner_ = announce_;
    phase_ = Phase::Learn;
    card_ = 0;
    markFullDirty();
}

void CircuitsGame::goalLine() {
    snprintf(line_, sizeof(line_), "%s", q_.text);
    lineKind_ = LineKind::Goal;
    drawnLine_ = false;
}

void CircuitsGame::newPuzzle() {
    questionLevel_ = ladder_.level();
    item_ = deck_.next(esp_random());
    CC::make(questionLevel_, item_, q_);
    banner_ = announce_;
    announce_ = false;
    phase_ = Phase::Build;
    selected_ = 0;
    tried_ = false;
    fails_ = 0;
    showOff_ = false;
    goalLine();
    drawnHeader_ = false;
    drawnBoard_ = false;
    drawnTray_ = false;
}

const Circuit::Sim* CircuitsGame::shown() const {
    if (phase_ != Phase::Powered) return nullptr;
    return showOff_ ? &off_ : &on_;
}

/* One press on a socket: the part in hand goes in, or comes out if it was
 * already there. A cell goes in, turns round, then comes out, because which
 * way it faces is part of the answer. */
void CircuitsGame::place(uint8_t edge) {
    const Part hand = q_.tray[selected_];
    Part& there = q_.board.part[edge];
    if (hand == Part::Cell) {
        there = there == Part::Cell ? Part::CellRev
              : there == Part::CellRev ? Part::Gap : Part::Cell;
    } else {
        there = there == hand ? Part::Gap : hand;
    }
}

void CircuitsGame::powerOn(AppContext& host) {
    const CC::Verdict verdict = CC::judge(q_.board, q_.goal, on_, off_);
    const bool right = verdict == CC::Verdict::Works;
    bool cued = false;
    if (!tried_) {
        tried_ = true;
        ++attempts_;
        if (right) {
            ++score_;
            ++streak_;
            if (host.saveBestScore(circuitsAppMetadata().score->bestKey, streak_, false)) {
                bestStreak_ = streak_;
            }
        } else {
            streak_ = 0;
            /* Before the ladder moves: a step resets the deck. */
            deck_.missed(item_);
        }
        const Course::Ladder::Step step = ladder_.answer(right);
        if (step != Course::Ladder::Step::Stay) {
            host.setCourseLevel(ladder_.level());
            startLevel();
        }
        if (step == Course::Ladder::Step::Up) {
            announce_ = true;
            host.pulseRgb(0, 255, 40, 450);
            host.playSound(Sound::LevelUp);
            cued = true;
        }
        drawnHeader_ = false;
    }
    if (!cued) {
        if (right) {
            host.beepOk();
        } else {
            host.beepError();
        }
    }
    if (!right) ++fails_;
    outcome_ = right ? Outcome::Solved : Outcome::Failed;
    CC::verdictLine(questionLevel_, verdict, q_.goal, on_, line_, sizeof(line_));
    lineKind_ = right ? LineKind::Good : LineKind::Bad;
    drawnLine_ = false;

    phase_ = Phase::Powered;
    showOff_ = false;
    poweredAt_ = millis();
    const bool bothWays = CC::showsBothWays(q_.goal) && !on_.shorted;
    until_ = poweredAt_ + (bothWays ? BOTH_WAYS_MS : right ? SOLVED_MS : FAILED_MS);
}

/* The show is over: on to the next puzzle, back to building, or -- after
 * enough tries -- one way of doing it, so nobody is left stuck on a puzzle. */
void CircuitsGame::afterPower(AppContext& host) {
    if (outcome_ != Outcome::Failed) {
        if (announce_) {
            startLesson();
        } else {
            newPuzzle();
        }
        return;
    }
    if (fails_ < SHOW_AFTER) {
        phase_ = Phase::Build;
        showOff_ = false;
        goalLine();
        return;
    }
    for (uint8_t e = 0; e < EDGES; ++e) q_.board.part[e] = q_.solution[e];
    CC::judge(q_.board, q_.goal, on_, off_);
    outcome_ = Outcome::Shown;
    snprintf(line_, sizeof(line_), "Here is one way.");
    lineKind_ = LineKind::Told;
    drawnLine_ = false;
    showOff_ = false;
    poweredAt_ = millis();
    until_ = poweredAt_ + SHOWN_MS;
    host.playSound(Sound::Reveal);
}

void CircuitsGame::update(AppContext& host, const TouchPoint& touch) {
    if (phase_ == Phase::Powered) {
        const uint32_t now = millis();
        if (now >= until_) {
            afterPower(host);
            markDirty();
            return;
        }
        if (CC::showsBothWays(q_.goal) && !on_.shorted) {
            const bool off = ((now - poweredAt_) / SWITCH_EVERY_MS) % 2 == 1;
            if (off != showOff_) {
                showOff_ = off;
                markDirty();
            }
        }
        return;
    }
    if (!touch.justPressed) {
        return;
    }
    if (phase_ == Phase::Learn) {
        if (!CL::CARD_NEXT_RECT.contains(touch.x, touch.y, TOUCH_HIT_SLOP)) {
            return;
        }
        host.playSound(Sound::Tap);
        if (++card_ >= CC::lessonOf(questionLevel_).count) {
            newPuzzle();
        }
        markFullDirty();
        return;
    }
    for (uint8_t i = 0; i < q_.trayCount; ++i) {
        if (CL::trayRect(i).contains(touch.x, touch.y, TOUCH_HIT_SLOP / 2)) {
            if (selected_ != i) {
                selected_ = i;
                host.playSound(Sound::Tap);
                markDirty();
            }
            return;
        }
    }
    if (CL::POWER_RECT.contains(touch.x, touch.y, TOUCH_HIT_SLOP / 2)) {
        powerOn(host);
        markDirty();
        return;
    }
    for (uint8_t e = 0; e < EDGES; ++e) {
        if (!q_.board.slot[e] || !CL::partRect(e).contains(touch.x, touch.y, TOUCH_HIT_SLOP)) {
            continue;
        }
        place(e);
        host.playSound(q_.board.part[e] == Part::Gap ? Sound::Tap : Sound::Pop);
        markDirty();
        return;
    }
}
