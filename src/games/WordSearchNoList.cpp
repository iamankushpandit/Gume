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
constexpr int16_t LINE_W = 50;             // a six-letter word's, whatever the word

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
        openPictures(puzzle_.words[seen.word]);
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

/* How many of the hidden words are found, "1 of 3 words", and then how many
 * words nobody hid as well, "1 of 3 +2". */
void WordSearchGame::drawFindCount(Ui::Renderer& tft) const {
    const Rect r = WS::linesFor(layout(), puzzle_.count).count;
    tft.fillRect(r.x, r.y, r.w, r.h, Ui::bg());
    const uint8_t hidden = WS::bitsIn(found_);
    char text[48], more[48];
    snprintf(text, sizeof(text), tr("%u of %u"), static_cast<unsigned>(hidden), static_cast<unsigned>(puzzle_.count));
    const bool extra = finds_.count > hidden;
    if (extra) snprintf(more, sizeof(more), "+%u", static_cast<unsigned>(finds_.count - hidden));
    else snprintf(more, sizeof(more), "%s", tr("words"));
    const uint8_t role = extra ? Ui::Type::Text : Ui::Type::Caption;
    const int16_t x = static_cast<int16_t>(r.x + 6 + tft.textWidth(text, Ui::Type::Text));
    const int16_t cy = static_cast<int16_t>(r.y + r.h / 2);
    tft.setTextDatum(ML_DATUM);
    tft.setTextColor(Ui::text());
    tft.drawString(text, r.x + 2, cy, Ui::Type::Text);
    tft.setTextColor(Ui::muted());
    /* The word gives way where a language has no room for it. */
    if (x + tft.textWidth(more, role) <= r.x + r.w) tft.drawString(more, x, extra ? cy : cy + 1, role);
    tft.setTextDatum(TL_DATUM);
}

/* A line for each hidden word, all alike until its word is found and written
 * on it; at the end the missed ones too, on the colour they are lit in. Rows
 * left over have the newest words nobody hid, with a plus. The ground is clear. */
void WordSearchGame::drawFindRow(Ui::Renderer& tft, uint8_t row) const {
    const Rect r = WS::linesFor(layout(), puzzle_.count).at(row);
    char text[WS::MAX_COLS + 2] = "";
    uint16_t ink = Ui::text();
    if (row < puzzle_.count) {
        const int8_t word = WS::wordOnLine(puzzle_, finds_, found_, row);
        const bool got = row < WS::bitsIn(found_);
        if (word < 0 || (!got && phase_ != Phase::Done)) {
            tft.fillRect(r.x + 2, r.y + r.h - 4, LINE_W, 1, Ui::muted());
            return;
        }
        snprintf(text, sizeof(text), "%s", WS::WORDS[puzzle_.words[word].word]);
        if (!got) {
            tft.fillRect(r.x, r.y, tft.textWidth(text, Ui::Type::Text) + 4, r.h - 1, Ui::warning());
            ink = Ui::onFill(Ui::warning());
        }
    } else {
        WS::Find extra;
        if (!WS::extraAt(puzzle_, finds_, static_cast<uint8_t>(row - puzzle_.count), extra)) return;
        text[0] = '+';
        WS::readLine(puzzle_, extra, text + 1);
        ink = Ui::muted();
    }
    /* The letters alone, no ground: a row can be lower than the font's box. */
    char fitted[WS::MAX_COLS + 2];
    Ui::fitInto(tft, text, fitted, sizeof(fitted), static_cast<int16_t>(r.w - 4), Ui::Type::Text);
    tft.setTextColor(ink);
    tft.setTextDatum(ML_DATUM);
    tft.drawString(fitted, r.x + 2, static_cast<int16_t>(r.y + r.h / 2 + 1), Ui::Type::Text);
    tft.setTextDatum(TL_DATUM);
}

void WordSearchGame::renderPanelNoList(Ui::Renderer& tft) {
    const WS::Layout l = layout();
    const bool over = phase_ == Phase::Done;
    const bool all = !drawnPanel_;
    const bool ready = say_ == Say::Check;
    if (all) {
        /* Check is gone once the puzzle is over. */
        if (over) tft.fillRect(l.check.x, l.check.y, l.check.w + Ui::BUTTON_SHADOW_DX,
                              l.check.h + Ui::BUTTON_SHADOW_DY, Ui::bg());
        drawLevel(tft);
        tft.fillRect(l.wordsX + 2, l.wordsY - WS::RULE_GAP, l.check.x == l.wordsX ? l.wordW - 4 : 2 * l.wordW - 4, 1, Ui::outline());
        Ui::drawButton(tft, l.hint, over ? tr("Next") : tr("Done"), Ui::panel(), Ui::outline(), Ui::text());
    }
    if (all || drawnFinds_ != finds_.count) {
        drawFindCount(tft);
        /* The whole list is cleared and then written: a row's own clearing
         * would cut the feet off the word above it, where the letters come
         * out a little taller than a row. */
        const WS::Lines n = WS::linesFor(l, puzzle_.count);
        tft.fillRect(n.x, n.y, n.rows > n.perColumn ? 2 * n.w : n.w, n.perColumn * n.pitch, Ui::bg());
        for (uint8_t i = 0; i < n.rows; ++i) drawFindRow(tft, i);
    }
    if (!over && (all || drawnCheck_ != ready)) {
        const uint16_t fill = ready ? Ui::accent() : Ui::surface();
        Ui::drawButton(tft, l.check, tr("Check"), fill, Ui::outline(), ready ? Ui::onFill(fill) : Ui::muted());
    }
    drawnFinds_ = finds_.count;
    drawnCheck_ = ready;
    drawnPanel_ = true;
}
