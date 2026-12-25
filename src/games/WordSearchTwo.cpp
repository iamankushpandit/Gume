// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

/* Word Search for two players passing one console: the turns, and the line
 * each one marks -- made here for a player with no list too. What a line is worth is WordSearchTurns.h's; what it all
 * looks like is WordSearchTwoDraw.cpp's. */

#include "WordSearchGame.h"
#include "WordSearchLayout.h"

namespace {
namespace WS = WordSearch;

/* A drag is judged this long after the finger comes up. A resistive panel
 * loses a finger that is still there for a few tens of milliseconds, and a
 * line judged on such a gap would cost a turn nobody took. */
constexpr uint32_t LIFT_GRACE_MS = 150;
/* What a line was worth stays up this long before the turn passes: a word
 * found, for its pictures (they end the wait); extra letters longest, because the red letters are
 * what the two players look at together. */
constexpr uint32_t FOUND_MS = 0;
constexpr uint32_t EXTRA_MS = 2400;
constexpr uint32_t NO_WORD_MS = 1500;
constexpr uint32_t HINT_MS = 1800;

uint8_t firstWord(uint8_t words) {
    uint8_t i = 0;
    while (i < WS::MAX_WORDS && (words & (1u << i)) == 0) ++i;
    return i;
}
}  // namespace

void WordSearchGame::startTwo(AppContext& host) {
    two_ = true;
    noList_ = false;
    ladder_.start(WS::LEVEL_COUNT, host.courseLevel());
    match_ = WS::Match();
    newPuzzle();
    if (!ruled_) say_ = Say::Rule;
    ruled_ = true;
    markFullDirty();
}

/* The line goes and the turn stays: nothing was answered. */
void WordSearchGame::letGo(Say say) {
    anchor_ = dragTo_ = NONE;
    dragging_ = false;
    liftedAt_ = 0;
    say_ = say;
    markDirty();
}

void WordSearchGame::startBeat(Say say, uint32_t ms) {
    letGo(say);
    phase_ = Phase::Beat;
    until_ = millis() + ms;
}

/* What the line was worth has been seen: the turn passes, or the puzzle is
 * over. */
void WordSearchGame::endBeat(AppContext& host) {
    wrongFrom_ = wrongTo_ = NONE;
    hintCell_ = NONE;
    given_ = 0;
    if (match_.over(puzzle_.count)) {
        match_.countPuzzle();
        phase_ = Phase::Result;
        host.playSound(Sound::Victory);
        markFullDirty();
        return;
    }
    match_.pass();
    phase_ = Phase::Play;
    say_ = Say::Turn;
    host.playSound(Sound::YourTurn);
    markDirty();
}

/* The line the player holds, from anchor_ to dragTo_, is their answer. */
void WordSearchGame::judgeTwo(AppContext& host) {
    const uint8_t from = anchor_, to = dragTo_;
    const uint8_t r1 = from / WS::MAX_COLS, c1 = from % WS::MAX_COLS;
    const uint8_t r2 = to / WS::MAX_COLS, c2 = to % WS::MAX_COLS;
    const WS::Judged j = WS::judge(puzzle_, match_.found(), r1, c1, r2, c2);
    match_.take(j);
    switch (j.verdict) {
    case WS::Verdict::Slip:
        host.playSound(Sound::Tap);
        letGo(WS::inLine(r1, c1, r2, c2) ? Say::Short : Say::Crooked);
        return;
    case WS::Verdict::FoundAlready:
        host.playSound(Sound::Tap);
        letGo(Say::Already);
        return;
    case WS::Verdict::Exact:
        sayWord_ = firstWord(j.words);
        host.playSound(Sound::Coin);
        startBeat(Say::Found, FOUND_MS);
        openPictures(puzzle_.words[sayWord_]);
        return;
    case WS::Verdict::Extra:
    case WS::Verdict::NoWord:
        wrongFrom_ = from;
        wrongTo_ = to;
        given_ = j.words;
        host.beepError();
        if (j.words != 0) startBeat(Say::Extra, EXTRA_MS);
        else startBeat(Say::NoWord, NO_WORD_MS);
        return;
    }
}

/* A word's first letter lights for both players, and the turn passes: a
 * puzzle neither can finish can always be finished, and asking is not free. */
void WordSearchGame::hintTwo(AppContext& host) {
    const uint8_t found = match_.found();
    for (uint8_t i = 0; i < puzzle_.count; ++i) {
        if ((found & (1u << i)) != 0) continue;
        hintCell_ = static_cast<uint8_t>(puzzle_.words[i].row * WS::MAX_COLS + puzzle_.words[i].col);
        host.playSound(Sound::Reveal);
        startBeat(Say::Hint, HINT_MS);
        return;
    }
}

void WordSearchGame::pressLine(AppContext& host, const TouchPoint& touch, uint32_t now) {
    const WS::Layout l = layout();
    if (l.check.contains(touch.x, touch.y, 2)) {
        if (anchor_ != NONE && dragTo_ != NONE) noList_ ? judgeNoList(host) : judgeTwo(host);
        return;
    }
    if (l.hint.contains(touch.x, touch.y, 2)) {
        noList_ ? finishNoList(host) : hintTwo(host);
        return;
    }
    const uint8_t cell = cellAt(touch.x, touch.y);
    if (cell == NONE) return;
    /* The finger that was on the first letter a moment ago is back on it: a
     * drag that lost touch as it began, not a second tap. */
    if (cell == anchor_ && dragTo_ == NONE && liftedAt_ != 0 && now - liftedAt_ < LIFT_GRACE_MS) {
        liftedAt_ = 0;
        dragging_ = true;
        return;
    }
    liftedAt_ = 0;
    host.playSound(Sound::Tap);
    switch (WS::twoTap(WS::MAX_COLS, NONE, anchor_, dragTo_, cell)) {
    case WS::TwoTap::LetGo:
        letGo(Say::Turn);
        return;
    case WS::TwoTap::Judge:
        noList_ ? judgeNoList(host) : judgeTwo(host);
        return;
    case WS::TwoTap::Extend:
        dragTo_ = cell;
        say_ = Say::Check;
        markDirty();
        return;
    case WS::TwoTap::Start:
        anchor_ = cell;
        dragTo_ = NONE;
        dragging_ = true;
        say_ = Say::Turn;
        markDirty();
        return;
    }
}

void WordSearchGame::updateLine(AppContext& host, const TouchPoint& touch, uint32_t now) {
    if (phase_ == Phase::Beat) {
        if (now >= until_) endBeat(host);
        return;
    }
    if (dragging_) {
        if (touch.down) {
            liftedAt_ = 0;
            const uint8_t cell = cellAt(touch.x, touch.y);
            const uint8_t to = cell == anchor_ ? NONE : cell;
            if (cell != NONE && to != dragTo_) {
                dragTo_ = to;
                markDirty();
            }
            return;
        }
        if (liftedAt_ == 0) liftedAt_ = now != 0 ? now : 1;
        if (dragTo_ == NONE) {
            dragging_ = false;              // a tap: its letter stays held
        } else if (now - liftedAt_ >= LIFT_GRACE_MS) {
            noList_ ? judgeNoList(host) : judgeTwo(host);
        }
        return;
    }
    if (touch.justPressed) pressLine(host, touch, now);
}

void WordSearchGame::updateResult(AppContext& host, const TouchPoint& touch) {
    if (!touch.justPressed) return;
    if (resultButtonRect(0).contains(touch.x, touch.y)) {
        match_.nextPuzzle();                // the other player starts this one
        newPuzzle();
        host.playSound(Sound::YourTurn);
        markFullDirty();
    } else if (resultButtonRect(1).contains(touch.x, touch.y)) {
        two_ = false;
        phase_ = Phase::Choose;
        host.playSound(Sound::Select);
        markFullDirty();
    }
}
