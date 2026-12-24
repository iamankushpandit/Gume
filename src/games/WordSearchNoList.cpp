// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

/* Word Search with no list: what a line is worth, how the puzzle ends, and
 * the panel beside the grid. The rules are WordSearchNoList.h's; making a
 * line, by a drag or by taps and Check, is the two players' own
 * (WordSearchTwo.cpp), because there too a line is judged only when the
 * player says so -- CAR must not be taken from a player on the way to
 * CARROT. */

#include "WordSearchGame.h"
#include "WordSearchLayout.h"
#include "MirabbleWords.h"
#include "ui/Lang.h"

using Lang::tr;

#include <stdio.h>
#include <string.h>

namespace {
namespace WS = WordSearch;
constexpr uint32_t WRONG_MS = 600;

/* Mirabble's list, two to eight letters. */
bool realWord(const char* text, uint8_t len) {
    return len <= Mb::MAX_WORD_LEN && Mb::isWord(text, len);
}
}  // namespace

void WordSearchGame::startNoList(AppContext& host) {
    two_ = false;
    noList_ = true;
    announce_ = false;
    ladder_.start(WS::LEVEL_COUNT, host.courseLevel(WS::NO_LIST_TRACK));
    newPuzzle();
    markFullDirty();
}

void WordSearchGame::judgeNoList(AppContext& host) {
    WS::Find line;
    line.from = anchor_;
    line.to = dragTo_;
    const WS::Look1 seen = WS::lookAt(puzzle_, found_, finds_, line, realWord);
    letGo(Say::Turn);
    switch (seen.what) {
    case WS::Seen::Slip:
    case WS::Seen::Already:
        host.playSound(Sound::Tap);
        return;
    case WS::Seen::NoWord:
        wrongFrom_ = line.from;
        wrongTo_ = line.to;
        wrongUntil_ = millis() + WRONG_MS;
        host.beepError();
        return;
    case WS::Seen::Hidden:
    case WS::Seen::Extra:
        break;
    }
    finds_.add(seen.find);
    if (seen.what == WS::Seen::Hidden) {
        found_ = static_cast<uint8_t>(found_ | (1u << seen.word));
        openPictures(puzzle_.words[seen.word].word, seen.find.from, seen.find.to);
    } else {
        /* A word nobody hid has a picture too, if it is one of the words. */
        char text[WS::MAX_COLS + 1];
        WS::readLine(puzzle_, seen.find, text);
        for (uint16_t i = 0; i < WS::WORD_COUNT; ++i) {
            if (strcmp(WS::WORDS[i], text) == 0) openPictures(i, seen.find.from, seen.find.to);
        }
    }
    if (found_ == (1u << puzzle_.count) - 1) {
        finishNoList(host);
    } else {
        host.playSound(Sound::Coin);
    }
}

/* Done, or nothing hidden is left. One answer to this course -- unless
 * nothing was found at all, which is a press of Done and not an answer. */
void WordSearchGame::finishNoList(AppContext& host) {
    letGo(Say::Turn);
    wrongFrom_ = wrongTo_ = NONE;             // no red line left standing
    phase_ = Phase::Done;
    drawnPanel_ = false;
    if (finds_.count == 0) {
        host.playSound(Sound::Reveal);
        return;
    }
    const Course::Ladder::Step step = ladder_.answer(WS::rightWithNoList(found_, puzzle_.count));
    if (step != Course::Ladder::Step::Stay) host.setCourseLevel(ladder_.level(), WS::NO_LIST_TRACK);
    if (step == Course::Ladder::Step::Up) {
        announce_ = true;
        host.pulseRgb(0, 255, 40, 450);
        host.playSound(Sound::LevelUp);
    } else {
        host.beepOk();
    }
}

/* The finished puzzle stays until Next: the words that were missed are
 * something to look at. */
void WordSearchGame::updateNoListDone(AppContext& host, const TouchPoint& touch) {
    if (!touch.justPressed || !hintRect().contains(touch.x, touch.y, TOUCH_HIT_SLOP / 2)) return;
    host.playSound(Sound::Select);
    announce_ = false;
    newPuzzle();
    markFullDirty();
}

/* Everything found, hidden or not, and at the end what was missed. */
WordSearchGame::Look WordSearchGame::lookOfNoList(uint8_t row, uint8_t col) const {
    for (uint8_t i = 0; i < finds_.count; ++i) {
        const WS::Find& f = finds_.list[i];
        if (WS::onSegment(f.from / WS::MAX_COLS, f.from % WS::MAX_COLS, f.to / WS::MAX_COLS,
                          f.to % WS::MAX_COLS, row, col)) return Found;
    }
    if (phase_ != Phase::Done) return Plain;
    for (uint8_t i = 0; i < puzzle_.count; ++i) {
        if ((found_ & (1u << i)) == 0 && WS::covers(puzzle_.words[i], row, col)) return Hinted;
    }
    return Plain;
}

/* While playing: how many, then the newest finds that fit. At the end: the
 * words that were hidden, a missed one on the colour it is lit in. */
void WordSearchGame::drawFindRow(Ui::Renderer& tft, uint8_t row) const {
    const Rect r = wordRowRect(row);
    const bool over = phase_ == Phase::Done;
    tft.fillRect(r.x, r.y, r.w, r.h, Ui::bg());
    char text[48] = "";
    uint16_t fill = Ui::bg(), ink = Ui::text();
    if (over) {
        if (row >= puzzle_.count) return;
        snprintf(text, sizeof(text), "%s", WS::WORDS[puzzle_.words[row].word]);
        if ((found_ & (1u << row)) != 0) {
            ink = Ui::muted();
        } else {
            fill = Ui::warning();
            ink = Ui::onFill(fill);
        }
    } else if (row == 0) {
        snprintf(text, sizeof(text), tr("Found: %u"), static_cast<unsigned>(finds_.count));
    } else {
        if (row > finds_.count) return;
        WS::readLine(puzzle_, finds_.list[finds_.count - row], text);
        ink = Ui::muted();
    }
    char fitted[48];
    Ui::fitInto(tft, text, fitted, sizeof(fitted), static_cast<int16_t>(r.w - 4), Ui::Type::Text);
    const int16_t w = tft.textWidth(fitted, Ui::Type::Text);
    const int16_t cy = static_cast<int16_t>(r.y + r.h / 2);
    if (fill != Ui::bg()) tft.fillRect(r.x, r.y, w + 4, r.h - 1, fill);
    tft.setTextColor(ink, fill);
    tft.setTextDatum(ML_DATUM);
    tft.drawString(fitted, r.x + 2, cy, Ui::Type::Text);
    tft.setTextDatum(TL_DATUM);
    if (over && (found_ & (1u << row)) != 0) tft.fillRect(r.x + 1, cy, w + 2, 2, Ui::success());
}

void WordSearchGame::renderPanelNoList(Ui::Renderer& tft) {
    const WS::Layout l = layout();
    const bool over = phase_ == Phase::Done;
    const bool all = !drawnPanel_;
    const bool ready = say_ == Say::Check;
    const uint8_t rows = over ? WS::MAX_WORDS : WS::findRows(l, wordRowRect(0).y);
    if (all) {
        if (over) {
            /* Check has gone, and the words that were hidden need its room. */
            tft.fillRect(l.check.x, l.check.y, l.check.w, l.check.h + Ui::BUTTON_SHADOW_DY, Ui::bg());
        }
        drawLevel(tft);
    }
    if (all || drawnFinds_ != finds_.count) {
        for (uint8_t i = 0; i < rows; ++i) drawFindRow(tft, i);
    }
    if (all) {
        Ui::drawButton(tft, l.hint, over ? tr("Next") : tr("Done"), Ui::panel(), Ui::outline(), Ui::text());
    }
    if (!over && (all || drawnCheck_ != ready)) {
        const uint16_t fill = ready ? Ui::accent() : Ui::surface();
        Ui::drawButton(tft, l.check, tr("Check"), fill, Ui::outline(), ready ? Ui::onFill(fill) : Ui::muted());
    }
    drawnFinds_ = finds_.count;
    drawnCheck_ = ready;
    drawnPanel_ = true;
}
