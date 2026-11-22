// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#include "ColumnsGame.h"
#include "ColumnsLayout.h"
#include "engine/AppRegistry.h"

namespace {
constexpr AppScoreInfo COLUMNS_SCORE = {
    "columns", "Column Sums", "columnsBest", "stars", false
};

/* The screen's title is "Columns": "Column Sums" is cut short in the top bar
 * upright, where the bar is 240 wide. */
constexpr AppMetadata COLUMNS_METADATA = {
    "columns",
    "Column Sums",
    "Columns",
    "on squared paper",
    "Columns",
    "Add, take away, times, divide on paper.",
    &COLUMNS_SCORE,
    LauncherIcon::Columns,
    40,
    true,
};

namespace CC = ColumnsCourse;
namespace CS = ColumnsSheet;
using ColumnsLayout::layoutFor;

/* A worked example: each box's sources are lit and its words shown for
 * LOOK_MS, then the digit is written and stays for WRITE_MS before the next.
 * Slow enough to read the line at the speed a young player reads. */
constexpr uint32_t LOOK_MS = 1700;
constexpr uint32_t WRITE_MS = 700;
/* The waiting box's blink: on, off, twice a second. Slow enough to be calm,
 * quick enough that the eye goes to it, and it changes colour, never size,
 * so nothing has to be erased around it. */
constexpr uint32_t BLINK_MS = 500;
}

const AppMetadata& columnsAppMetadata() {
    return COLUMNS_METADATA;
}

const char* ColumnsGame::title() const {
    return columnsAppMetadata().screenTitle != nullptr
        ? columnsAppMetadata().screenTitle
        : columnsAppMetadata().title;
}

/* A new visit, or New game from the Carry on card: the stars start over, the
 * levels do not, and the player chooses what to practise. */
void ColumnsGame::begin(AppContext& host) {
    stars_ = 0;
    bestSaid_ = false;
    best_ = static_cast<uint16_t>(host.getScore(columnsAppMetadata().score->bestKey, 0));
    for (uint8_t o = 0; o < CS::OP_COUNT; ++o) {
        levels_[o] = CC::clampLevel(static_cast<Op>(o), host.courseLevel(o));
    }
    phase_ = Phase::Pick;
    drawnPicker_ = false;
    markFullDirty();
}

/* Anything begun is something to come back to; the choice screen is not. */
Game::Keep ColumnsGame::keepsGame() const {
    return phase_ == Phase::Pick ? Keep::No : Keep::Ask;
}

/* Only a worked example runs on a clock; the time away is not its time. */
void ColumnsGame::resume(AppContext& host, uint32_t awayMs) {
    (void)host;
    movedOn(demoAt_, awayMs);
    movedOn(blinkAt_, awayMs);
}

void ColumnsGame::choose(AppContext& host, Op op) {
    op_ = op;
    const uint8_t track = static_cast<uint8_t>(op);
    ladder_.start(CC::levelCount(op), host.courseLevel(track));
    levels_[track] = ladder_.level();
    recent_.reset();
    announce_ = true;
    demoNext_ = CC::taught(ladder_.level());
    newProblem();
    if (demoNext_) startDemo(millis());
    markFullDirty();
}

void ColumnsGame::newProblem() {
    const uint8_t lvl = ladder_.level();
    for (uint8_t tries = 0; tries < 20; ++tries) {
        CC::make(op_, lvl, esp_random(), prob_);
        if (!recent_.recentlyUsed(CC::token(prob_))) break;
    }
    recent_.remember(CC::token(prob_));
    for (uint8_t i = 0; i < CS::MAX_STEPS; ++i) cell_[i] = Cell::Empty;
    step_ = 0;
    tries_ = 0;
    misses_ = 0;
    wrong_ = 0xFF;
    hintOn_ = false;
    phase_ = Phase::Working;
    restartBlink();
    banner_ = announce_;
    announce_ = false;
    drawnSheet_ = false;
    drawnStrip_ = false;
    drawnHeader_ = false;
}

/* The sum on the paper is worked for the player. It is not theirs: it never
 * counts, and when it is done a tap brings a fresh one to do themselves. */
void ColumnsGame::startDemo(uint32_t now) {
    demoNext_ = false;
    phase_ = Phase::Demo;
    step_ = 0;
    demoStage_ = 0;
    demoAt_ = now;
    for (uint8_t i = 0; i < CS::MAX_STEPS; ++i) cell_[i] = Cell::Empty;
    drawnSheet_ = false;
    drawnStrip_ = false;
    drawnHeader_ = false;
}

void ColumnsGame::tickDemo(uint32_t now) {
    if (phase_ != Phase::Demo) return;
    if (now - demoAt_ < (demoStage_ == 0 ? LOOK_MS : WRITE_MS)) return;
    demoAt_ = now;
    touchStep(step_);
    if (demoStage_ == 0) {
        cell_[step_] = Cell::Right;
        demoStage_ = 1;
    } else {
        demoStage_ = 0;
        ++step_;
        if (step_ >= prob_.stepCount) {
            phase_ = Phase::DemoDone;
        } else {
            touchStep(step_);
        }
        banner_ = false;
        drawnStrip_ = false;
    }
    markDirty();
}

/* The boxes a step paints or lights: its own, its sources, and what writing
 * it strikes through or marks. */
void ColumnsGame::touchStep(uint8_t index) {
    if (index >= prob_.stepCount) return;
    const CS::Step& s = prob_.steps[index];
    touchCell(CS::cell(s.row, s.col));
    for (uint8_t f = 0; f < 3; ++f) touchCell(s.focus[f]);
    touchCell(s.strike);
    touchCell(s.ten);
}

void ColumnsGame::touchCell(uint8_t packed) {
    if (packed == CS::NO_CELL) return;
    const uint8_t r = CS::cellRow(packed);
    if (r < CS::MAX_ROWS) {
        dirtyCells_[r] = static_cast<uint8_t>(dirtyCells_[r] | (1u << CS::cellCol(packed)));
    }
}

/* Whether the boxes the current step comes from are lit: always while a sum
 * is worked for the player, always on a taught level, and on Hint after. */
bool ColumnsGame::lit() const {
    if (phase_ == Phase::Demo) return true;
    if (phase_ != Phase::Working) return false;
    return CC::taught(prob_.level) || hintOn_;
}

/* Only while a digit is awaited: a worked example lights its own boxes, and
 * a written-in digit waits for a tap anywhere. */
void ColumnsGame::tickBlink(uint32_t now) {
    if (phase_ != Phase::Working || step_ >= prob_.stepCount) return;
    if (now - blinkAt_ < BLINK_MS) return;
    blinkAt_ = now;
    blinkOn_ = !blinkOn_;
    touchCell(CS::cell(prob_.steps[step_].row, prob_.steps[step_].col));
    markDirty();
}

void ColumnsGame::restartBlink() {
    blinkOn_ = true;
    blinkAt_ = millis();
}

void ColumnsGame::nextStep() {
    touchStep(step_);
    ++step_;
    tries_ = 0;
    wrong_ = 0xFF;
    hintOn_ = false;
    banner_ = false;
    touchStep(step_);
    drawnStrip_ = false;
    restartBlink();
}

void ColumnsGame::enter(AppContext& host, uint8_t digit) {
    const CS::Step& s = prob_.steps[step_];
    if (digit == s.digit) {
        cell_[step_] = Cell::Right;
        host.beepOk();
        nextStep();
        if (step_ >= prob_.stepCount) finishProblem(host);
        return;
    }
    ++tries_;
    ++misses_;
    wrong_ = digit;
    host.beepError();
    restartBlink();
    touchStep(step_);
    drawnStrip_ = false;
    if (tries_ >= 2) {
        cell_[step_] = Cell::Given;
        phase_ = Phase::Shown;
    }
}

void ColumnsGame::finishProblem(AppContext& host) {
    phase_ = Phase::Solved;
    drawnStrip_ = false;
    drawnHeader_ = false;
    /* Right only if every box was: the carries and borrows are the skill. */
    const bool right = misses_ == 0;
    if (right) {
        ++stars_;
        if (host.saveBestScore(columnsAppMetadata().score->bestKey, stars_, false)) {
            if (best_ > 0 && !bestSaid_) {
                host.playSound(Sound::HighScore);
                bestSaid_ = true;
            }
            best_ = stars_;
        }
    }
    const Course::Ladder::Step step = ladder_.answer(right);
    if (step != Course::Ladder::Step::Stay) {
        const uint8_t track = static_cast<uint8_t>(op_);
        host.setCourseLevel(ladder_.level(), track);
        levels_[track] = ladder_.level();
        recent_.reset();
    }
    if (step == Course::Ladder::Step::Up) {
        announce_ = true;
        demoNext_ = CC::taught(ladder_.level());
        host.pulseRgb(0, 255, 40, 450);
        host.playSound(Sound::LevelUp);
    } else if (right) {
        /* The star: a coin's worth, and the LED says so on a silent board. */
        host.pulseRgb(255, 200, 0, 300);
        host.playSound(Sound::Coin);
    }
}

void ColumnsGame::update(AppContext& host, const TouchPoint& touch) {
    tickDemo(millis());
    tickBlink(millis());
    if (!touch.justPressed) {
        return;
    }
    Ui::Renderer& tft = host.display();
    const ColumnsLayout::Layout l = layoutFor(static_cast<int16_t>(tft.width()),
                                              static_cast<int16_t>(tft.height()));

    if (phase_ == Phase::Pick) {
        for (uint8_t o = 0; o < CS::OP_COUNT; ++o) {
            if (ColumnsLayout::pickRect(l, o).contains(touch.x, touch.y, TOUCH_HIT_SLOP)) {
                choose(host, static_cast<Op>(o));
                return;
            }
        }
        return;
    }

    if (l.chip.contains(touch.x, touch.y, TOUCH_HIT_SLOP)) {
        phase_ = Phase::Pick;
        drawnPicker_ = false;
        markFullDirty();
        return;
    }
    if (l.hint.contains(touch.x, touch.y, TOUCH_HIT_SLOP)) {
        if (CC::taught(ladder_.level())) {
            /* Show me: a sum worked through, then a fresh one. The one on the
             * paper is left unfinished and counts neither way. */
            newProblem();
            startDemo(millis());
        } else if (phase_ == Phase::Working && !hintOn_) {
            hintOn_ = true;
            touchStep(step_);
            drawnStrip_ = false;
        }
        markDirty();
        return;
    }

    switch (phase_) {
        case Phase::Demo:
            /* A tap hurries it: everything written, then the player's turn. */
            for (uint8_t i = 0; i < prob_.stepCount; ++i) cell_[i] = Cell::Right;
            step_ = prob_.stepCount;
            phase_ = Phase::DemoDone;
            banner_ = false;
            drawnSheet_ = false;
            drawnStrip_ = false;
            markDirty();
            return;
        case Phase::DemoDone:
        case Phase::Solved:
            newProblem();
            if (demoNext_) startDemo(millis());
            markDirty();
            return;
        case Phase::Shown:
            phase_ = Phase::Working;
            nextStep();
            if (step_ >= prob_.stepCount) finishProblem(host);
            markDirty();
            return;
        default:
            break;
    }

    for (uint8_t d = 0; d <= 9; ++d) {
        if (ColumnsLayout::keyRect(l, d).contains(touch.x, touch.y, TOUCH_HIT_SLOP)) {
            enter(host, d);
            markDirty();
            return;
        }
    }
}
