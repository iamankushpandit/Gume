// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

/* The Scores app's Practice tab: the player's practice, game by game, and a
 * chart of one game -- overall, or one level -- over its last thirty days.
 *
 * The list is the other tabs' list: same rows, same footer, same columns
 * (ScoresLayout.h), accuracy where Mine has best and time a question where it
 * has worst. Tapping a game opens its chart; the footer then steps through
 * Overall and each level the player has practised, and the middle button
 * goes back.
 *
 * A day is a calendar day when the clock was set, a numbered session when it
 * was not (engine/PracticeLog.h), and the chart labels it as whichever it is.
 * Everything here is read from storage once, when the tab or a view is
 * opened, and drawn from members after that: nothing is rebuilt per frame. */

#include <stdio.h>
#include <string.h>

#include "ScoresApp.h"
#include "ScoresLayout.h"
#include "engine/AppRegistry.h"
#include "engine/QuizQuestion.h"
#include "games/PracticeGames.h"
#include "hal/Clock.h"
#include "ui/Lang.h"

using Lang::tr;

namespace {

using namespace ScoresLayout;

constexpr int16_t HEAD_Y = ROWS_TOP + 2;      // "Level 3" and the game, font 2
constexpr int16_t SUB_Y = HEAD_Y + 18;        // the level's name and the legend, font 1
constexpr int16_t CHART_TOP = SUB_Y + 16;
constexpr int16_t Y_AXIS_W = 22;              // "100" at font 1, and a gap
constexpr int16_t PACE_AXIS_W = 28;           // "12.5s" at font 1, and a gap
constexpr int16_t UNDER_CHART = 26;           // x labels, then the summary line
constexpr uint8_t MIN_SLOTS = 10;             // a first day is a bar, not a slab

uint16_t accuracyColour(uint8_t percent) {
    if (percent >= 80) return Ui::success();
    if (percent >= 50) return Ui::warning();
    return Ui::error();
}

/* A game's name as the launcher calls it, from its own metadata. */
const char* gameLabel(const char* id) {
    for (uint8_t i = 0; i < playableAppCount(); ++i) {
        const AppDefinition& app = playableAppAt(i);
        if (strcmp(app.id(), id) == 0) return tr(app.label());
    }
    return id;
}

/* "Nov 3" for a date, "#12" for a session. */
void keyLabel(uint16_t key, char* out, size_t len) {
    if (Practice::isSession(key)) {
        snprintf(out, len, "#%u", static_cast<unsigned>(key & ~Practice::SESSION_BIT));
        return;
    }
    int y = 0, m = 0, d = 0;
    Practice::dateOf(key, y, m, d);
    Clock::monthDay(static_cast<uint8_t>(m - 1), static_cast<uint8_t>(d), out, len);
}

void tenthsLabel(uint16_t tenths, char* out, size_t len) {
    snprintf(out, len, tr("%u.%us"), static_cast<unsigned>(tenths / 10),
             static_cast<unsigned>(tenths % 10));
}

/* The chart's height is what the screen leaves it; at 320x240 that is 76px,
 * which still separates a 50% day from an 80% one at a glance. */
static_assert(GAME_CANVAS_HEIGHT - FOOTER_H - UNDER_CHART - CHART_TOP >= 70,
              "the practice chart has no height left in landscape");

}  // namespace

/* ---- the list ---------------------------------------------------------- */

void ScoresApp::buildPracticeTable(GameHost& host) {
    (void)host;
    practiceOpen_ = -1;
    practiceRowCount_ = 0;
    practiceScan_ = 0;
}

void ScoresApp::practiceScanStep(GameHost& host) {
    if (practiceScan_ >= PRACTICE_GAME_COUNT) {
        practiceScan_ = SCAN_DONE;
        markFullDirty();
        return;
    }
    const PracticeGame& g = PRACTICE_GAMES[practiceScan_];
    if (host.practiceLogOf(g.id, g.levels, practiceLog_)) {
        Practice::Summary sum;
        for (uint8_t l = 0; l < practiceLog_.levels; ++l) {
            const Practice::Summary s = Practice::total(practiceLog_.level[l]);
            sum.right += s.right;
            sum.tried += s.tried;
            sum.tenths += s.tenths;
        }
        if (sum.tried > 0 && practiceRowCount_ < MAX_PRACTICE_ROWS) {
            practiceRows_[practiceRowCount_].game = practiceScan_;
            practiceRows_[practiceRowCount_].sum = sum;
            ++practiceRowCount_;
        }
    }
    ++practiceScan_;
}

void ScoresApp::renderPracticeList(GameHost& host, Ui::Renderer& tft, int16_t sW, int16_t sH) {
    Board& board = host.board();
    tft.setTextColor(Ui::text(), Ui::bg());
    drawTabRowNote(tft, board.shownProfileName(board.activeProfile()), true, sW);

    const Rect message{static_cast<int16_t>(sW * 0.0625f), static_cast<int16_t>(sH * 0.42f),
                       static_cast<int16_t>(sW * 0.875f), 20};
    const Rect hint{message.x, static_cast<int16_t>(message.y + 24), message.w, 10};
    if (board.isGuest()) {
        Ui::drawLabel(tft, message, tr("Guests' practice is not kept"), Ui::muted(), Ui::Type::Text, Align::Center);
        Ui::drawLabel(tft, hint, tr("Switch to a player to keep it"), Ui::muted(), Ui::Type::Caption, Align::Center);
    } else if (practiceScan_ == SCAN_DONE && practiceRowCount_ == 0) {
        Ui::drawLabel(tft, message, tr("No practice yet"), Ui::muted(), Ui::Type::Text, Align::Center);
        Ui::drawLabel(tft, hint, tr("Start a number game and pick Practice"), Ui::muted(), Ui::Type::Caption,
                      Align::Center);
    }

    const uint8_t first = static_cast<uint8_t>(page_ * ROWS_PER_PAGE);
    for (uint8_t i = first, drawn = 0; i < practiceRowCount_ && drawn < ROWS_PER_PAGE; ++i, ++drawn) {
        const PracticeRow& row = practiceRows_[i];
        const Rect r = rowRect(drawn, sW, sH);
        tft.fillRoundRect(r.x, r.y, r.w, r.h, 4, Ui::surface());
        tft.drawRoundRect(r.x, r.y, r.w, r.h, 4, Ui::outline());
        const Columns col = columns(r);

        tft.setTextColor(Ui::text(), Ui::surface());
        tft.setTextDatum(ML_DATUM);
        tft.drawString(Ui::fitted(tft, gameLabel(PRACTICE_GAMES[row.game].id), col.labelMaxW, Ui::Type::Text),
                       r.x + 8, r.y + r.h / 2, Ui::Type::Text);

        char value[24];
        snprintf(value, sizeof(value), "%u%%", static_cast<unsigned>(row.sum.percent()));
        tft.setTextDatum(MR_DATUM);
        tft.setTextColor(Ui::readOn(accuracyColour(row.sum.percent()), Ui::surface()), Ui::surface());
        tft.drawString(value, col.firstRight, r.y + r.h / 2, Ui::Type::Text);
        if (col.showSecond) {
            tenthsLabel(row.sum.pace(), value, sizeof(value));
            tft.setTextColor(Ui::muted(), Ui::surface());
            tft.drawString(value, col.secondRight, r.y + r.h / 2, Ui::Type::Text);
        }
    }
    tft.setTextDatum(TL_DATUM);

    const uint8_t pages = max<uint8_t>(1, (practiceRowCount_ + ROWS_PER_PAGE - 1) / ROWS_PER_PAGE);
    Ui::drawPagerButton(tft, prevRect(sW, sH), tr("Prev"), page_ > 0);
    Ui::drawButton(tft, switchRect(sW, sH), tr("Profiles"), Ui::accent(), Ui::outline(),
                   Ui::onFill(Ui::accent()), false, Ui::Type::Text);
    Ui::drawPagerButton(tft, nextRect(sW, sH), tr("Next"), page_ + 1 < pages);
}

/* ---- one game ---------------------------------------------------------- */

void ScoresApp::openPractice(GameHost& host, uint8_t row) {
    const PracticeGame& g = PRACTICE_GAMES[practiceRows_[row].game];
    host.practiceLogOf(g.id, g.levels, practiceLog_);
    practiceOpen_ = static_cast<int8_t>(row);
    practiceView_ = 0;
    loadPracticeView();
}

bool ScoresApp::practiceViewHasData(uint8_t view) const {
    if (view == 0) return true;
    return view <= practiceLog_.levels && practiceLog_.level[view - 1].count > 0;
}

void ScoresApp::loadPracticeView() {
    if (practiceView_ == 0) {
        seriesCount_ = Practice::overall(practiceLog_, seriesKey_, seriesSum_);
        return;
    }
    const Practice::LevelLog& lvl = practiceLog_.level[practiceView_ - 1];
    seriesCount_ = lvl.count;
    for (uint8_t i = 0; i < lvl.count; ++i) {
        const Practice::Day& d = Practice::at(lvl, i);
        seriesKey_[i] = d.key;
        seriesSum_[i] = Practice::Summary{};
        seriesSum_[i].right = d.right;
        seriesSum_[i].tried = d.tried;
        seriesSum_[i].tenths = d.tenths;
    }
}

void ScoresApp::updatePractice(GameHost& host, const TouchPoint& touch, int16_t sW, int16_t sH) {
    if (practiceOpen_ < 0) {
        const uint8_t pages = max<uint8_t>(1, (practiceRowCount_ + ROWS_PER_PAGE - 1) / ROWS_PER_PAGE);
        if (prevRect(sW, sH).contains(touch.x, touch.y, TOUCH_HIT_SLOP) && page_ > 0) {
            --page_; markFullDirty(); return;
        }
        if (nextRect(sW, sH).contains(touch.x, touch.y, TOUCH_HIT_SLOP) && page_ + 1 < pages) {
            ++page_; markFullDirty(); return;
        }
        if (switchRect(sW, sH).contains(touch.x, touch.y, TOUCH_HIT_SLOP)) {
            host.openProfiles();
            return;
        }
        if (practiceScan_ != SCAN_DONE) return;
        const uint8_t first = static_cast<uint8_t>(page_ * ROWS_PER_PAGE);
        for (uint8_t r = 0; r < ROWS_PER_PAGE && first + r < practiceRowCount_; ++r) {
            if (rowRect(r, sW, sH).contains(touch.x, touch.y, 0)) {
                openPractice(host, static_cast<uint8_t>(first + r));
                host.playSound(Sound::Select);
                markFullDirty();
                return;
            }
        }
        return;
    }

    /* The chart: Prev and Next step to the nearest view with something in
     * it -- a level never practised has nothing to chart, and stepping
     * through twelve empty ones to find the two that were is a chore. */
    if (switchRect(sW, sH).contains(touch.x, touch.y, TOUCH_HIT_SLOP)) {
        practiceOpen_ = -1;
        markFullDirty();
        return;
    }
    if (prevRect(sW, sH).contains(touch.x, touch.y, TOUCH_HIT_SLOP)) {
        for (int v = static_cast<int>(practiceView_) - 1; v >= 0; --v) {
            if (practiceViewHasData(static_cast<uint8_t>(v))) {
                practiceView_ = static_cast<uint8_t>(v);
                loadPracticeView();
                markFullDirty();
                return;
            }
        }
        return;
    }
    if (nextRect(sW, sH).contains(touch.x, touch.y, TOUCH_HIT_SLOP)) {
        for (uint8_t v = static_cast<uint8_t>(practiceView_ + 1); v <= practiceLog_.levels; ++v) {
            if (practiceViewHasData(v)) {
                practiceView_ = v;
                loadPracticeView();
                markFullDirty();
                return;
            }
        }
    }
}

Rect ScoresApp::chartRect(int16_t screenW, int16_t screenH) const {
    const int16_t x = static_cast<int16_t>(MARGIN + Y_AXIS_W);
    const int16_t bottom = static_cast<int16_t>(screenH - FOOTER_H - UNDER_CHART);
    return Rect{x, CHART_TOP, static_cast<int16_t>(screenW - MARGIN - PACE_AXIS_W - x),
                static_cast<int16_t>(bottom - CHART_TOP)};
}

void ScoresApp::renderPracticeDetail(Ui::Renderer& tft, int16_t sW, int16_t sH) {
    const PracticeGame& g = PRACTICE_GAMES[practiceRows_[practiceOpen_].game];
    char line[128];

    /* The heading: which view, and whose game. */
    if (practiceView_ == 0) {
        snprintf(line, sizeof(line), "%s", tr("Overall"));
    } else if (g.subjects) {
        snprintf(line, sizeof(line), "%s", tr(g.name(practiceView_)));
    } else {
        snprintf(line, sizeof(line), tr("Level %u"), static_cast<unsigned>(practiceView_));
    }
    const int16_t headW = tft.textWidth(line, Ui::Type::Text);
    Ui::drawLabel(tft, Rect{MARGIN, HEAD_Y, static_cast<int16_t>(headW + 2), 16}, line, Ui::text(), Ui::Type::Text,
                  Align::Left);
    const int16_t gameRoom = static_cast<int16_t>(sW - 2 * MARGIN - headW - 8);
    tft.setTextColor(Ui::muted(), Ui::bg());
    tft.setTextDatum(TR_DATUM);
    tft.drawString(Ui::fitted(tft, gameLabel(g.id), gameRoom, Ui::Type::Text), sW - MARGIN, HEAD_Y, Ui::Type::Text);
    tft.setTextDatum(TL_DATUM);

    /* What the view is, and how to read the chart. The legend is the one
     * that gives way: the level's name says what was practised. */
    const char* sub = practiceView_ == 0 ? tr(g.subjects ? Quiz::everySubject()
                                                         : Lang::key("every level together"))
                                         : g.subjects ? ""
                                         : (g.name ? tr(g.name(practiceView_)) : "");
    const char* legend = tr("bars: % right  dots: time each");
    const int16_t subW = tft.textWidth(sub, Ui::Type::Caption);
    const int16_t room = static_cast<int16_t>(sW - 2 * MARGIN);
    const bool legendFits = subW + 12 + tft.textWidth(legend, Ui::Type::Caption) <= room;
    Ui::drawLabel(tft, Rect{MARGIN, SUB_Y, room, 10}, Ui::fitted(tft, sub, room, Ui::Type::Caption), Ui::muted(), Ui::Type::Caption,
                  Align::Left);
    if (legendFits) {
        tft.setTextColor(Ui::muted(), Ui::bg());
        tft.setTextDatum(TR_DATUM);
        tft.drawString(legend, sW - MARGIN, SUB_Y, Ui::Type::Caption);
        tft.setTextDatum(TL_DATUM);
    }

    const Rect c = chartRect(sW, sH);
    if (seriesCount_ == 0) {
        Ui::drawLabel(tft, Rect{c.x, static_cast<int16_t>(c.y + c.h / 2 - 8), c.w, 16},
                      tr("Not practised yet"), Ui::muted(), Ui::Type::Text, Align::Center);
    } else {
        /* Grid and both axes: accuracy on the left, 0 to 100; time a question
         * on the right, 0 to the slowest day in view. */
        uint16_t slowest = 10;
        Practice::Summary all;
        for (uint8_t i = 0; i < seriesCount_; ++i) {
            if (seriesSum_[i].pace() > slowest) slowest = seriesSum_[i].pace();
            all.right += seriesSum_[i].right;
            all.tried += seriesSum_[i].tried;
            all.tenths += seriesSum_[i].tenths;
        }
        const int16_t bottom = static_cast<int16_t>(c.y + c.h);
        tft.setTextColor(Ui::muted(), Ui::bg());
        tft.setTextDatum(MR_DATUM);
        static const uint8_t GRID[] = {0, 50, 100};
        for (uint8_t pct : GRID) {
            const int16_t y = static_cast<int16_t>(bottom - (c.h * pct) / 100);
            tft.drawFastHLine(c.x, y, c.w, Ui::outline());
            snprintf(line, sizeof(line), "%u", static_cast<unsigned>(pct));
            tft.drawString(line, c.x - 4, y, Ui::Type::Caption);
        }
        tft.setTextDatum(ML_DATUM);
        tenthsLabel(slowest, line, sizeof(line));
        tft.drawString(line, c.x + c.w + 4, c.y, Ui::Type::Caption);
        tft.drawString(tr("0s"), c.x + c.w + 4, bottom, Ui::Type::Caption);

        /* A slot a day; at least MIN_SLOTS of them, so a first day is a bar
         * rather than the whole width. */
        const uint8_t slots = seriesCount_ > MIN_SLOTS ? seriesCount_ : MIN_SLOTS;
        const int16_t slotW = static_cast<int16_t>(c.w / slots);
        int16_t barW = static_cast<int16_t>(slotW * 2 / 3);
        if (barW < 2) barW = 2;
        int16_t lastX = -1, lastY = -1;
        for (uint8_t i = 0; i < seriesCount_; ++i) {
            const Practice::Summary& s = seriesSum_[i];
            const int16_t cx = static_cast<int16_t>(c.x + slotW * i + slotW / 2);
            int16_t bh = static_cast<int16_t>((c.h * s.percent()) / 100);
            if (bh < 1) bh = 1;
            tft.fillRect(cx - barW / 2, bottom - bh, barW, bh, accuracyColour(s.percent()));

            const int16_t py = static_cast<int16_t>(bottom - (static_cast<int32_t>(c.h) * s.pace()) / slowest);
            if (lastX >= 0) tft.drawLine(lastX, lastY, cx, py, Ui::text());
            lastX = cx;
            lastY = py;
        }
        for (uint8_t i = 0; i < seriesCount_; ++i) {
            const int16_t cx = static_cast<int16_t>(c.x + slotW * i + slotW / 2);
            const int16_t py = static_cast<int16_t>(
                bottom - (static_cast<int32_t>(c.h) * seriesSum_[i].pace()) / slowest);
            tft.fillCircle(cx, py, 2, Ui::text());
        }

        /* The first and the last day under the chart, the first left-aligned
         * at its bar and the last right-aligned at its, so neither leaves the
         * chart however few days there are. */
        const int16_t labelY = static_cast<int16_t>(bottom + 7);
        tft.setTextColor(Ui::muted(), Ui::bg());
        keyLabel(seriesKey_[0], line, sizeof(line));
        tft.setTextDatum(ML_DATUM);
        const int16_t firstX = static_cast<int16_t>(c.x + slotW / 2 - barW / 2);
        tft.drawString(line, firstX, labelY, Ui::Type::Caption);
        if (seriesCount_ > 1) {
            const int16_t firstEnd = static_cast<int16_t>(firstX + tft.textWidth(line, Ui::Type::Caption));
            keyLabel(seriesKey_[seriesCount_ - 1], line, sizeof(line));
            const int16_t lastX2 = static_cast<int16_t>(c.x + slotW * (seriesCount_ - 1) + slotW / 2 + barW / 2);
            if (lastX2 - tft.textWidth(line, Ui::Type::Caption) > firstEnd + 6) {
                tft.setTextDatum(MR_DATUM);
                tft.drawString(line, lastX2, labelY, Ui::Type::Caption);
            }
        }

        /* The whole view in a sentence: the longest wording that fits. */
        const bool sessions = Practice::isSession(seriesKey_[seriesCount_ - 1]);
        char pace[24];
        tenthsLabel(all.pace(), pace, sizeof(pace));
        const unsigned days = seriesCount_;
        char span[48];
        snprintf(span, sizeof(span),
                 sessions ? (days == 1 ? tr("%u session") : tr("%u sessions"))
                          : (days == 1 ? tr("%u day") : tr("%u days")), days);
        snprintf(line, sizeof(line), tr("%u%% right of %lu, %s each, over %s"),
                 static_cast<unsigned>(all.percent()), static_cast<unsigned long>(all.tried), pace,
                 span);
        if (tft.textWidth(line, Ui::Type::Caption) > room) {
            snprintf(line, sizeof(line), tr("%u%% of %lu, %s each, %s"),
                     static_cast<unsigned>(all.percent()), static_cast<unsigned long>(all.tried), pace,
                     span);
        }
        Ui::drawLabel(tft, Rect{MARGIN, static_cast<int16_t>(bottom + 15), room, 10}, line, Ui::text(), Ui::Type::Caption,
                      Align::Center);
    }
    tft.setTextDatum(TL_DATUM);

    bool canPrev = false, canNext = false;
    for (uint8_t v = 0; v < practiceView_; ++v) canPrev = canPrev || practiceViewHasData(v);
    for (uint8_t v = static_cast<uint8_t>(practiceView_ + 1); v <= practiceLog_.levels; ++v) {
        canNext = canNext || practiceViewHasData(v);
    }
    Ui::drawPagerButton(tft, prevRect(sW, sH), tr("Prev"), canPrev);
    Ui::drawButton(tft, switchRect(sW, sH), tr("Back"), Ui::accent(), Ui::outline(),
                   Ui::onFill(Ui::accent()), false, Ui::Type::Text);
    Ui::drawPagerButton(tft, nextRect(sW, sH), tr("Next"), canNext);
}
