// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

/* Odd One Out's two modes: the choice between them, the bar chart Timed
 * shows after a right answer and the ranking that ends a timed run, and the
 * strip that gives Practice its Next button. The run itself, which both
 * modes share, is OddOneOutGame.cpp. */

#include "OddOneOutGame.h"
#include "ui/Lang.h"
#include "ui/Stops.h"

using Lang::tr;

namespace {
namespace OT = OddOneTimes;
constexpr uint16_t YELLOW = 0xFEC0;

/* "You placed 2nd of 4", each place a whole sentence: an ordinal ending
 * is English's, and a translation has its own. */
void placedLine(char* out, size_t cap, uint8_t place, uint8_t of) {
    const unsigned n = static_cast<unsigned>(of);
    switch (place) {
        case 1: snprintf(out, cap, tr("You placed 1st of %u"), n); break;
        case 2: snprintf(out, cap, tr("You placed 2nd of %u"), n); break;
        case 3: snprintf(out, cap, tr("You placed 3rd of %u"), n); break;
        default: snprintf(out, cap, tr("You placed %uth of %u"), static_cast<unsigned>(place), n); break;
    }
}


/* Timed, a right answer: the green ring alone for CHART_AFTER_MS, so the
 * player sees which card it was, then the chart until CHART_HOLD_MS after
 * the tap. Long enough to read two bars, short enough to keep the run
 * moving. */
constexpr uint32_t CHART_AFTER_MS = 300;
constexpr uint32_t CHART_HOLD_MS = 1700;

/* The chart sits over the middle of the grid (cards from y=70 to 210). Its
 * outline is a pixel outside its fill, so it is not a fill and an outline of
 * one box: the d-pad's selector must not stop on a picture. */
constexpr Rect CHART = {40, 92, 240, 96};
constexpr int16_t CHART_HEAD_Y = CHART.y + 16;
constexpr int16_t ROW_H = 16;
constexpr int16_t ROW_YOU = CHART.y + 44;       // centre of the first bar
constexpr int16_t ROW_FASTEST = CHART.y + 72;   // centre of the second
constexpr int16_t LABEL_X = CHART.x + 12;
constexpr int16_t BAR_X = CHART.x + 80;
constexpr int16_t BAR_FULL = 96;
constexpr int16_t BAR_LEAST = 4;
/* "65.5 s", the longest a bar's figure can read, is about 42px at font 2. */
constexpr int16_t VALUE_GAP = 6;
static_assert(BAR_X + BAR_FULL + VALUE_GAP + 44 <= CHART.x + CHART.w, "the figure fits the chart");
static_assert(ROW_FASTEST + ROW_H / 2 + 6 <= CHART.y + CHART.h, "the second bar fits the chart");

/* Practice's strip under the grid. The rings end at 213 (cards to 210,
 * ring 3), so it starts two below them and runs to the foot of the canvas;
 * the Next button and its drop shadow fit inside it. */
constexpr int16_t STRIP_Y = 70 + 2 * 50 + 40 + 3 + 2;
constexpr Rect STRIP = {8, STRIP_Y, 304, static_cast<int16_t>(GAME_CANVAS_HEIGHT - STRIP_Y)};
constexpr Rect NEXT = {110, STRIP_Y, 100, 21};
static_assert(NEXT.y + NEXT.h + Ui::BUTTON_SHADOW_DY <= GAME_CANVAS_HEIGHT, "Next and its shadow fit");

/* The choice: two cards side by side under one line. */
constexpr int16_t CHOOSE_Y = 76;
constexpr int16_t CHOOSE_W = 136;
constexpr int16_t CHOOSE_H = 118;

struct ModeCard {
    const char* name;
    const char* line1;
    const char* line2;
};
constexpr ModeCard MODE_CARDS[2] = {
    {Lang::key("Timed"), Lang::key("Race the clock"), Lang::key("Beat your fastest")},
    {Lang::key("Practice"), Lang::key("No clock"), Lang::key("Next when ready")},
};
}

Rect OddOneOutGame::chooseRect(uint8_t index) {
    return Rect{static_cast<int16_t>(index == 0 ? 20 : 164), CHOOSE_Y, CHOOSE_W, CHOOSE_H};
}

Rect OddOneOutGame::nextRect() {
    return NEXT;
}

void OddOneOutGame::updateChoose(AppContext& host, const TouchPoint& touch) {
    if (!touch.justPressed) return;
    for (uint8_t i = 0; i < 2; ++i) {
        if (!chooseRect(i).contains(touch.x, touch.y, TOUCH_HIT_SLOP)) continue;
        const OT::Mode chosen = i == 0 ? OT::Mode::Timed : OT::Mode::Practice;
        mode_ = chosen;
        if (save_.mode != static_cast<uint8_t>(chosen)) {
            save_.mode = static_cast<uint8_t>(chosen);
            host.saveBlob(OT::SAVE_KEY, &save_, sizeof(save_));
        }
        host.beepOk();
        startRun(host);
        return;
    }
}

/* A new scene: the two modes, the one chosen last filled in the accent and
 * marked, so a single tap carries on as before. Each card is a fill and an
 * outline of one box, a stop for the d-pad. */
void OddOneOutGame::renderChoose(AppContext& host) {
    Ui::Renderer& tft = host.display();
    Ui::clear(tft);
    host.drawTopBar(title());
    tft.setTextDatum(MC_DATUM);
    tft.setTextColor(Ui::text(), Ui::bg());
    Ui::setNextStop(tft, chooseRect(static_cast<uint8_t>(mode_)));   // the one played last
    tft.drawString(tr("How do you want to play?"), GAME_CANVAS_WIDTH / 2, 56, 2);
    for (uint8_t i = 0; i < 2; ++i) {
        const Rect r = chooseRect(i);
        const bool last = static_cast<uint8_t>(mode_) == i;
        const uint16_t fill = last ? Ui::accent() : Ui::panel();
        tft.fillRoundRect(r.x, r.y, r.w, r.h, 8, fill);
        tft.drawRoundRect(r.x, r.y, r.w, r.h, 8, Ui::outline());
        const int16_t cx = static_cast<int16_t>(r.x + r.w / 2);
        tft.setTextColor(Ui::onFill(fill), fill);
        tft.drawString(tr(MODE_CARDS[i].name), cx, r.y + 28, 4);
        tft.drawString(tr(MODE_CARDS[i].line1), cx, r.y + 62, 2);
        tft.drawString(tr(MODE_CARDS[i].line2), cx, r.y + 82, 2);
        if (last) {
            tft.setTextColor(Ui::onFillSoft(fill), fill);
            tft.drawString(tr("Last time"), cx, r.y + 104, 1);
        }
    }
    tft.setTextDatum(TL_DATUM);
}

/* A right answer in Timed: kept if it is this level's fastest, and the
 * chart armed to show it against the fastest before it. */
void OddOneOutGame::recordTime(AppContext& host) {
    chart_ = OT::record(save_, round_.level, OT::toMs(reactionUs_));
    if (chart_.newBest) {
        host.saveBlob(OT::SAVE_KEY, &save_, sizeof(save_));
    }
    const uint32_t now = millis();
    chartDue_ = true;
    chartUp_ = false;
    chartAt_ = now + CHART_AFTER_MS;
    feedbackUntil_ = now + CHART_HOLD_MS;
}

/* Two bars, labelled, each with its seconds: this answer, and the fastest
 * right answer at this level before it. The longer fills the bar's room. */
void OddOneOutGame::renderChart(Ui::Renderer& tft) const {
    tft.fillRoundRect(CHART.x, CHART.y, CHART.w, CHART.h, 8, Ui::panel());
    tft.drawRoundRect(CHART.x - 1, CHART.y - 1, CHART.w + 2, CHART.h + 2, 9, Ui::outline());

    /* The heading says the gap in seconds: how far behind the fastest, or
     * how far ahead of it. */
    const int16_t cx = static_cast<int16_t>(CHART.x + CHART.w / 2);
    char heading[120];
    const bool good = OT::chartHeading(chart_, heading, sizeof(heading), Lang::tr);
    tft.setTextDatum(MC_DATUM);
    tft.setTextColor(Ui::readOn(good ? Ui::success() : Ui::text(), Ui::panel()), Ui::panel());
    tft.drawString(heading, cx, CHART_HEAD_Y, 2);

    const uint16_t longest = chart_.youMs > chart_.fastestMs ? chart_.youMs : chart_.fastestMs;
    const int16_t youW = OT::barWidth(chart_.youMs, longest, BAR_FULL, BAR_LEAST);
    const int16_t fastW = OT::barWidth(chart_.fastestMs, longest, BAR_FULL, BAR_LEAST);
    char value[36];
    auto row = [&](int16_t y, const char* label, uint16_t ms, int16_t w, int16_t otherW, uint16_t colour) {
        tft.setTextDatum(ML_DATUM);
        tft.setTextColor(Ui::text(), Ui::panel());
        tft.drawString(tr(label), LABEL_X, y, 2);
        const int16_t top = static_cast<int16_t>(y - ROW_H / 2);
        tft.fillRect(BAR_X, top, w, ROW_H, colour);
        /* The part of the longer bar past the shorter one is the gap, in its
         * own colour, so the distance can be seen as well as read. */
        if (otherW > 0 && w > otherW) {
            tft.fillRect(static_cast<int16_t>(BAR_X + otherW), top, static_cast<int16_t>(w - otherW),
                         ROW_H, Ui::warning());
        }
        OT::seconds(ms, value, sizeof(value), Lang::tr);
        tft.setTextColor(Ui::text(), Ui::panel());
        tft.drawString(value, static_cast<int16_t>(BAR_X + w + VALUE_GAP), y, 2);
    };
    if (chart_.fastestMs > 0) {
        row(ROW_YOU, Lang::key("You"), chart_.youMs, youW, fastW, Ui::accent());
        row(ROW_FASTEST, Lang::key("Fastest"), chart_.fastestMs, fastW, youW, Ui::success());
        /* A line down from the end of the shorter bar through the longer
         * one: where the gap starts. */
        const int16_t gx = static_cast<int16_t>(BAR_X + (youW < fastW ? youW : fastW));
        if (youW != fastW) {
            tft.drawFastVLine(gx, static_cast<int16_t>(ROW_YOU - ROW_H / 2 - 2),
                              static_cast<int16_t>(ROW_FASTEST - ROW_YOU + ROW_H + 4), Ui::text());
        }
    } else {
        row(ROW_YOU, Lang::key("You"), chart_.youMs, youW, 0, Ui::accent());
        tft.setTextDatum(ML_DATUM);
        tft.setTextColor(Ui::muted(), Ui::panel());
        tft.drawString(tr("Your first at this level"), LABEL_X, ROW_FASTEST, 2);
    }
    tft.setTextDatum(TL_DATUM);
}

/* Practice's header: the level and the tally, and which mode this is where
 * Timed counts wrong answers. Clears what the Timed header would. */
void OddOneOutGame::renderPracticeHeader(Ui::Renderer& tft) const {
    tft.fillRect(10, 33, GAME_CANVAS_WIDTH - 18, 18, Ui::bg());
    char buf[120];
    snprintf(buf, sizeof(buf), tr("Level %u  Right %u of %u"), static_cast<unsigned>(round_.level),
             static_cast<unsigned>(score_), static_cast<unsigned>(rounds_));
    tft.setTextColor(Ui::text(), Ui::bg());
    tft.setTextDatum(TL_DATUM);
    tft.drawString(buf, 10, 35, 2);
    tft.setTextColor(Ui::muted(), Ui::bg());
    tft.setTextDatum(TR_DATUM);
    tft.drawString(tr("Practice"), GAME_CANVAS_WIDTH - 8, 35, 2);
    tft.setTextDatum(TL_DATUM);
}

/* Under the grid: a reminder there is no clock, and once answered the
 * button to the next grid. */
void OddOneOutGame::renderPracticeStrip(Ui::Renderer& tft) const {
    tft.fillRect(STRIP.x, STRIP.y, STRIP.w, STRIP.h, Ui::bg());
    if (answered_) {
        Ui::drawButton(tft, NEXT, tr("Next"), Ui::success(), Ui::outline(), Ui::onFill(Ui::success()));
        Ui::setNextStop(tft, NEXT);
        return;
    }
    tft.setTextColor(Ui::muted(), Ui::bg());
    tft.setTextDatum(MC_DATUM);
    tft.drawString(tr("No clock: take your time"), GAME_CANVAS_WIDTH / 2, STRIP.y + 11, 2);
    tft.setTextDatum(TL_DATUM);
}

/* Timed only: Practice has no run to end. */
Rect OddOneOutGame::againRect() {
    return Rect{24, 208, 132, 28};
}

Rect OddOneOutGame::homeRect() {
    return Rect{164, 208, 132, 28};
}

/* The run is over: how it went, where it places, and everyone's best. */
void OddOneOutGame::renderOver(AppContext& host) {
    Ui::Renderer& tft = host.display();
    Ui::clear(tft);
    host.drawTopBar(title());
    const int16_t cx = GAME_CANVAS_WIDTH / 2;
    char line[192];

    tft.setTextDatum(MC_DATUM);
    tft.setTextColor(Ui::readOn(Ui::error(), Ui::bg()), Ui::bg());
    tft.drawString(tr("Five wrong in a row"), cx, 44, 2);

    tft.setTextColor(Ui::text(), Ui::bg());
    snprintf(line, sizeof(line), tr("This run: %u right, avg %lu us"),
             static_cast<unsigned>(score_), static_cast<unsigned long>(averageUs()));
    tft.drawString(line, cx, 62, 2);

    tft.setTextColor(Ui::readOn(YELLOW, Ui::bg()), Ui::bg());
    if (tableCount_ > 1) {
        placedLine(line, sizeof(line), place_, tableCount_);
    } else {
        snprintf(line, sizeof(line), "%s", newBest_ ? tr("Your best run yet") : tr("Run over"));
    }
    tft.drawString(line, cx, 86, 4);
    if (tableCount_ > 1 && newBest_) {
        tft.setTextColor(Ui::readOn(Ui::success(), Ui::bg()), Ui::bg());
        tft.drawString(tr("Your best run yet"), cx, 106, 1);
    }

    /* Everyone's best, with this run among them. */
    for (uint8_t i = 0; i < tableCount_; ++i) {
        const Standing& s = table_[i];
        const int16_t y = static_cast<int16_t>(112 + i * 15);
        tft.setTextColor(Ui::readOn(s.you ? YELLOW : Ui::text(), Ui::bg()), Ui::bg());
        tft.setTextDatum(TL_DATUM);
        snprintf(line, sizeof(line), "%u.", static_cast<unsigned>(i + 1));
        tft.drawString(line, 24, y, 2);
        /* A player's name as it is; this run's row is "You", kept in
         * English and translated here. */
        tft.drawString(s.you ? tr(s.name) : s.name, 48, y, 2);
        tft.setTextDatum(TR_DATUM);
        snprintf(line, sizeof(line), tr("%u right"), static_cast<unsigned>(s.right));
        tft.drawString(line, 196, y, 2);
        if (s.avgUs > 0) {
            snprintf(line, sizeof(line), tr("%lu us"), static_cast<unsigned long>(s.avgUs));
        } else {
            snprintf(line, sizeof(line), "%s", "-");
        }
        tft.drawString(line, 296, y, 2);
    }
    tft.setTextDatum(TL_DATUM);

    Ui::drawButton(tft, againRect(), tr("Play again"), Ui::success(), Ui::outline(),
                   Ui::inkFor(Ui::success()));
    Ui::drawButton(tft, homeRect(), tr("Home"), Ui::panel(), Ui::outline(), Ui::text());
    Ui::setNextStop(tft, againRect());
}
