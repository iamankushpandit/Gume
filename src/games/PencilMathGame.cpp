// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#include "PencilMathGame.h"
#include "PencilMathLayout.h"
#include "engine/AppRegistry.h"

namespace {
constexpr AppScoreInfo PENCIL_MATH_SCORE = {
    "pencilmath", "Pencil Math", "pencilBest", "stars", false
};

/* The screen's title is "Pencil": "Pencil Math" is 73px in the top bar's font,
 * and upright on a 240-wide panel with a battery badge the title has about 62.
 * The subtitle stays on one line in the 3x3 launcher's narrow tiles. */
constexpr AppMetadata PENCIL_MATH_METADATA = {
    "pencilmath",
    "Pencil Math",
    "Pencil",
    "Every step by hand.",
    "Pencil Math",
    "Add, take away, times, divide, step by step.",
    &PENCIL_MATH_SCORE,
    LauncherIcon::PencilMath,
    40,
    true,
};

namespace CC = PencilMathCourse;
namespace CS = PencilMathSheet;
using PencilMathLayout::layoutFor;

/* A worked example: each box's sources are lit and its words shown for
 * LOOK_MS, then the digit is written and stays for WRITE_MS before the next.
 * Slow enough to read the line at the speed a young player reads. */
constexpr uint32_t LOOK_MS = 1700;
constexpr uint32_t WRITE_MS = 700;
/* The waiting box's blink: on, off, twice a second. Slow enough to be calm,
 * quick enough that the eye goes to it, and it changes colour, never size,
 * so nothing has to be erased around it. */
constexpr uint32_t BLINK_MS = 500;
/* The carry's flash over the next column: on and off this often, GHOST_FLASHES
 * changes, then (for a carry out of the last column) the drop. Done inside a
 * worked example's LOOK_MS, so the drop lands before the digit is written. */
constexpr uint32_t GHOST_MS = 250;
constexpr uint8_t GHOST_FLASHES = 5;
static_assert(GHOST_MS * (GHOST_FLASHES + 1) < LOOK_MS, "the carry's flash outlasts the look");
}

const AppMetadata& pencilMathAppMetadata() {
    return PENCIL_MATH_METADATA;
}

const char* PencilMathGame::title() const {
    return pencilMathAppMetadata().screenTitle != nullptr
        ? pencilMathAppMetadata().screenTitle
        : pencilMathAppMetadata().title;
}

/* A new visit, or New game from the Carry on card: the stars start over, the
 * levels do not, and the player chooses what to practise. */
void PencilMathGame::begin(AppContext& host) {
    stars_ = 0;
    bestSaid_ = false;
    best_ = static_cast<uint16_t>(host.getScore(pencilMathAppMetadata().score->bestKey, 0));
    for (uint8_t o = 0; o < CS::OP_COUNT; ++o) {
        levels_[o] = CC::clampLevel(static_cast<Op>(o), host.courseLevel(o));
    }
    phase_ = Phase::Pick;
    drawnPicker_ = false;
    markFullDirty();
}

/* Anything begun is something to come back to; the choice screen is not. */
Game::Keep PencilMathGame::keepsGame() const {
    return phase_ == Phase::Pick ? Keep::No : Keep::Ask;
}

/* Only a worked example runs on a clock; the time away is not its time. */
void PencilMathGame::resume(AppContext& host, uint32_t awayMs) {
    (void)host;
    movedOn(demoAt_, awayMs);
    movedOn(blinkAt_, awayMs);
    movedOn(ghostAt_, awayMs);
}

void PencilMathGame::choose(AppContext& host, Op op) {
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

void PencilMathGame::newProblem() {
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
    tensTyped_ = false;
    clearGhost();
    phase_ = Phase::Working;
    restartBlink();
    if (CC::taught(prob_.level)) showNext(millis());
    banner_ = announce_;
    announce_ = false;
    drawnSheet_ = false;
    drawnStrip_ = false;
    drawnHeader_ = false;
}

/* The sum on the paper is worked for the player. It is not theirs: it never
 * counts, and when it is done a tap brings a fresh one to do themselves. */
void PencilMathGame::startDemo(uint32_t now) {
    demoNext_ = false;
    phase_ = Phase::Demo;
    step_ = 0;
    demoStage_ = 0;
    demoAt_ = now;
    clearGhost();
    showNext(now);
    for (uint8_t i = 0; i < CS::MAX_STEPS; ++i) cell_[i] = Cell::Empty;
    drawnSheet_ = false;
    drawnStrip_ = false;
    drawnHeader_ = false;
}

void PencilMathGame::tickDemo(uint32_t now) {
    if (phase_ != Phase::Demo) return;
    if (now - demoAt_ < (demoStage_ == 0 ? LOOK_MS : WRITE_MS)) return;
    demoAt_ = now;
    touchStep(step_);
    if (demoStage_ == 0) {
        cell_[step_] = Cell::Right;
        demoStage_ = 1;
    } else {
        demoStage_ = 0;
        clearGhost();
        ++step_;
        if (step_ >= prob_.stepCount) {
            phase_ = Phase::DemoDone;
        } else {
            touchStep(step_);
            if (!showArrival(static_cast<uint8_t>(step_ - 1), now)) showNext(now);
        }
        banner_ = false;
        drawnStrip_ = false;
    }
    markDirty();
}

/* The boxes a step paints or lights: its own, its sources, and what writing
 * it strikes through or marks. */
void PencilMathGame::touchStep(uint8_t index) {
    if (index >= prob_.stepCount) return;
    const CS::Step& s = prob_.steps[index];
    touchCell(CS::cell(s.row, s.col));
    for (uint8_t f = 0; f < 3; ++f) touchCell(s.focus[f]);
    touchCell(s.strike);
    touchCell(s.ten);
}

void PencilMathGame::touchCell(uint8_t packed) {
    if (packed == CS::NO_CELL) return;
    const uint8_t r = CS::cellRow(packed);
    if (r < CS::MAX_ROWS) {
        dirtyCells_[r] = static_cast<uint8_t>(dirtyCells_[r] | (1u << CS::cellCol(packed)));
    }
}

/* Whether the boxes the current step comes from are lit: always while a sum
 * is worked for the player, always on a taught level, and on Hint after. */
bool PencilMathGame::lit() const {
    if (phase_ == Phase::Demo) return true;
    if (phase_ != Phase::Working) return false;
    return CC::taught(prob_.level) || hintOn_;
}

/* Only while a digit is awaited: a worked example lights its own boxes, and
 * a written-in digit waits for a tap anywhere. */
void PencilMathGame::tickBlink(uint32_t now) {
    if (phase_ != Phase::Working || step_ >= prob_.stepCount) return;
    if (now - blinkAt_ < BLINK_MS) return;
    blinkAt_ = now;
    blinkOn_ = !blinkOn_;
    touchCell(CS::cell(prob_.steps[step_].row, prob_.steps[step_].col));
    markDirty();
}

void PencilMathGame::restartBlink() {
    blinkOn_ = true;
    blinkAt_ = millis();
}

void PencilMathGame::nextStep() {
    touchStep(step_);
    clearGhost();
    ++step_;
    tries_ = 0;
    wrong_ = 0xFF;
    hintOn_ = false;
    banner_ = false;
    tensTyped_ = false;
    touchStep(step_);
    drawnStrip_ = false;
    restartBlink();
    const uint32_t now = millis();
    if (!showArrival(static_cast<uint8_t>(step_ - 1), now) && CC::taught(prob_.level)) showNext(now);
}

/* After a step is written, at every level: a borrow that has just finished
 * lands its ten in the corner of the column that needed it, flashing before
 * it settles. It shows what the player did, not what to do, so it never
 * gives anything away. True when it started. */
bool PencilMathGame::showArrival(uint8_t done, uint32_t now) {
    if (done >= prob_.stepCount || prob_.steps[done].ten == CS::NO_CELL) return false;
    const uint8_t at = prob_.steps[done].ten;
    startGhost(at, at, 1, true, true, now);
    return true;
}

/* Before a carry is written -- on a taught level, in a worked example, or on
 * Hint, never otherwise, since it shows the digit: where it comes from and
 * where it goes. A carry over the next column flashes in its small box. One
 * written in the answer row starts in the carry row above and drops into
 * its box. What a division leaves over flashes in the corner of the next
 * digit, where it is written. */
void PencilMathGame::showNext(uint32_t now) {
    if (step_ >= prob_.stepCount) return;
    const CS::Step& next = prob_.steps[step_];
    const uint8_t to = CS::cell(next.row, next.col);
    if (next.kind == CS::Kind::DivCarry || next.kind == CS::Kind::DivSkip) {
        startGhost(to, to, next.digit, true, false, now);
        return;
    }
    if (!CC::isCarry(next)) return;
    uint8_t from = to;
    if (!prob_.row[next.row].small) {
        for (int8_t r = static_cast<int8_t>(next.row) - 1; r >= 0; --r) {
            if (prob_.row[r].small) {
                from = CS::cell(static_cast<uint8_t>(r), next.col);
                break;
            }
        }
    }
    startGhost(from, to, next.digit, false, false, now);
}

void PencilMathGame::startGhost(uint8_t from, uint8_t to, uint8_t digit, bool corner, bool ends,
                             uint32_t now) {
    ghostCell_ = from;
    ghostTo_ = to;
    ghostDigit_ = digit;
    ghostCorner_ = corner;
    ghostEnds_ = ends;
    ghostStage_ = 0;
    ghostShown_ = true;
    ghostAt_ = now;
    touchCell(from);
    markDirty();
}

void PencilMathGame::tickGhost(uint32_t now) {
    if (ghostCell_ == CS::NO_CELL || ghostStage_ > GHOST_FLASHES) return;
    if (now - ghostAt_ < GHOST_MS) return;
    ghostAt_ = now;
    ++ghostStage_;
    touchCell(ghostCell_);
    if (ghostStage_ <= GHOST_FLASHES) {
        ghostShown_ = !ghostShown_;
    } else if (ghostEnds_) {
        /* A borrow's ten: its flash is over and the mark it leaves is the
         * ordinary one. */
        clearGhost();
    } else {
        /* The drop: from the carry row into the box it is written in. For a
         * carry into the next column the two are the same box. */
        ghostCell_ = ghostTo_;
        ghostShown_ = true;
        touchCell(ghostCell_);
    }
    markDirty();
}

void PencilMathGame::clearGhost() {
    touchCell(ghostCell_);
    ghostCell_ = CS::NO_CELL;
    ghostTo_ = CS::NO_CELL;
    ghostShown_ = false;
    ghostCorner_ = false;
    ghostEnds_ = false;
}

void PencilMathGame::enter(AppContext& host, uint8_t digit) {
    const CS::Step& s = prob_.steps[step_];
    const uint8_t total = CC::columnTotal(s);
    tensTyped_ = false;
    if (digit != s.digit && total >= 10 && digit == total / 10) {
        /* The 1 of 14, where the 4 goes: the player has the sum right and the
         * method not yet. On a taught level that is a thing to explain, not a
         * miss; after that it counts like any other wrong digit, but the
         * words still say why. */
        tensTyped_ = true;
        drawnStrip_ = false;
        restartBlink();
        if (CC::taught(prob_.level)) {
            host.beepError();
            return;
        }
    }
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

void PencilMathGame::finishProblem(AppContext& host) {
    phase_ = Phase::Solved;
    drawnStrip_ = false;
    drawnHeader_ = false;
    /* Right only if every box was: the carries and borrows are the skill. */
    const bool right = misses_ == 0;
    if (right) {
        ++stars_;
        if (host.saveBestScore(pencilMathAppMetadata().score->bestKey, stars_, false)) {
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

void PencilMathGame::update(AppContext& host, const TouchPoint& touch) {
    tickDemo(millis());
    tickBlink(millis());
    tickGhost(millis());
    if (!touch.justPressed) {
        return;
    }
    Ui::Renderer& tft = host.display();
    const PencilMathLayout::Layout l = layoutFor(static_cast<int16_t>(tft.width()),
                                              static_cast<int16_t>(tft.height()));

    if (phase_ == Phase::Pick) {
        for (uint8_t o = 0; o < CS::OP_COUNT; ++o) {
            if (PencilMathLayout::pickRect(l, o).contains(touch.x, touch.y, TOUCH_HIT_SLOP)) {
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
            showNext(millis());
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
        if (PencilMathLayout::keyRect(l, d).contains(touch.x, touch.y, TOUCH_HIT_SLOP)) {
            enter(host, d);
            markDirty();
            return;
        }
    }
}
