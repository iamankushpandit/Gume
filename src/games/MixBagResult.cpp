// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#include "MixBagGame.h"

#include "MixBagLayout.h"
#include "engine/AppRegistry.h"
#include "hal/Clock.h"

/* How a game of Mix Bag ended, by subject, and how the last thirty days have
 * gone. */

using Lang::tr;
using MixBag::Ending;
namespace ML = MixBagLayout;

namespace {

void drawFoot(Ui::Renderer& tft, const char* middle) {
    const int16_t w = tft.width(), h = tft.height();
    const char* labels[3] = {tr("Play again"), middle, tr("Home")};
    for (uint8_t i = 0; i < 3; ++i) {
        const Rect r = ML::footRect(w, h, i);
        const uint16_t fill = i == 0 ? Ui::accent() : Ui::surface();
        Ui::drawButton(tft, r, labels[i], fill, Ui::outline(), i == 0 ? Ui::onFill(fill) : Ui::text());
    }
}

}   // namespace

/* A right answer is a solid cell with a tick, a wrong one an empty cell with
 * a cross, and every row's cells are one width: a row is as long as the
 * number asked, so one question looks like one question. */
void MixBagGame::renderResult(AppContext& host) {
    Ui::Renderer& tft = host.display();
    const int16_t w = tft.width(), h = tft.height();
    char line[64];
    snprintf(line, sizeof(line), tr("%u right"), static_cast<unsigned>(run_.score()));
    tft.setTextColor(Ui::text(), Ui::bg());
    tft.drawString(line, 10, 34, Ui::Type::Display);
    tft.setTextDatum(TR_DATUM);
    tft.setTextColor(Ui::muted(), Ui::bg());
    tft.drawString(run_.ending() == Ending::Time ? tr("Time is up") : tr("Five wrong answers"), w - 10, 35,
                   Ui::Type::Caption);
    if (newBest_) snprintf(line, sizeof(line), "%s", tr("New best!"));
    else snprintf(line, sizeof(line), tr("Best %u"), static_cast<unsigned>(bestShown_));
    tft.setTextColor(Ui::readOn(newBest_ ? Ui::success() : Ui::text(), Ui::bg()), Ui::bg());
    tft.drawString(line, w - 10, 45, Ui::Type::Text);

    uint8_t rows = 0;
    for (uint8_t s = 0; s < Quiz::SUBJECT_COUNT; ++s) rows = static_cast<uint8_t>(rows + ((subjectsOffered_ >> s) & 1u));
    const int16_t pitch = ML::rowPitch(h, rows);
    const int16_t cellH = static_cast<int16_t>(min<int16_t>(pitch - 3, 17));
    const int16_t room = static_cast<int16_t>(w - 10 - ML::GRAPH_FIGURES - ML::GRAPH_X);
    const uint16_t longest = run_.mostAsked();
    const int16_t cell = MixBag::cellWidth(longest, room, ML::CELL_MAX);
    int16_t y = ML::GRAPH_TOP;
    for (uint8_t s = 0; s < Quiz::SUBJECT_COUNT; ++s) {
        if (!((subjectsOffered_ >> s) & 1u)) continue;
        const MixBag::Tally& t = run_.tally(s);
        const int16_t mid = static_cast<int16_t>(y + cellH / 2);
        char name[64];
        Ui::fitInto(tft, tr(Quiz::subjectName(static_cast<Quiz::Subject>(s))), name, sizeof(name), ML::GRAPH_X - 14,
                    Ui::Type::Text);
        tft.setTextDatum(ML_DATUM);
        tft.setTextColor(t.asked ? Ui::text() : Ui::muted(), Ui::bg());
        tft.drawString(name, 10, mid, Ui::Type::Text);
        if (t.asked == 0) {
            tft.drawString(tr("not asked"), ML::GRAPH_X, mid, Ui::Type::Caption);
        } else if (cell >= 3) {
            for (uint16_t k = 0; k < t.asked; ++k) {
                const int16_t x = static_cast<int16_t>(ML::GRAPH_X + k * cell);
                const int16_t cw = static_cast<int16_t>(cell - (cell >= 14 ? 3 : 1));
                const int16_t cx = static_cast<int16_t>(x + cw / 2);
                if (k < t.right) {
                    tft.fillRect(x, y, cw, cellH, Ui::success());
                    if (cell >= 14) Ui::drawTick(tft, cx, mid, Ui::onFill(Ui::success()));
                } else {
                    tft.drawRect(x, y, cw, cellH, Ui::error());
                    if (cell >= 14) ML::drawCross(tft, cx, mid, 7, Ui::error());
                }
            }
        } else {
            const int16_t all = static_cast<int16_t>(static_cast<int32_t>(room) * t.asked / longest);
            const int16_t good = static_cast<int16_t>(static_cast<int32_t>(room) * t.right / longest);
            tft.drawRect(ML::GRAPH_X, y, all, cellH, Ui::error());
            tft.fillRect(ML::GRAPH_X, y, good, cellH, Ui::success());
        }
        if (t.asked) {
            snprintf(line, sizeof(line), tr("%u of %u"), static_cast<unsigned>(t.right), static_cast<unsigned>(t.asked));
            tft.setTextDatum(MR_DATUM);
            tft.setTextColor(Ui::text(), Ui::bg());
            tft.drawString(line, w - 10, mid, Ui::Type::Text);
        }
        y = static_cast<int16_t>(y + pitch);
    }
    tft.setTextDatum(TL_DATUM);
    drawFoot(tft, tr("Over time"));
}

/* One bar a day, its height the share right, from the player's practice
 * record; the newest on the right. Redrawn whole under the top bar when the
 * subject changes. */
void MixBagGame::renderDays(AppContext& host) {
    Ui::Renderer& tft = host.display();
    const int16_t w = tft.width(), h = tft.height();
    const Rect chart = ML::dayChart(w, h);
    const int16_t top = static_cast<int16_t>(ML::dayPrev().y + ML::dayPrev().h + Ui::BUTTON_SHADOW_DY);
    const Rect prev = ML::dayPrev(), next = ML::dayNext(w);
    tft.fillRect(prev.x + prev.w + 3, prev.y, next.x - prev.x - prev.w - 6, prev.h, Ui::bg());
    tft.fillRect(0, top, w, ML::footRect(w, h, 0).y - top, Ui::bg());
    Ui::drawButton(tft, prev, "<", Ui::surface(), Ui::outline(), Ui::text());
    Ui::drawButton(tft, next, ">", Ui::surface(), Ui::outline(), Ui::text());

    char line[96];
    tft.setTextDatum(MC_DATUM);
    tft.setTextColor(Ui::text(), Ui::bg());
    Ui::fitInto(tft, dayView_ == 0 ? tr("All subjects") : tr(Quiz::subjectName(static_cast<Quiz::Subject>(dayView_ - 1))),
                line, sizeof(line), static_cast<int16_t>(next.x - prev.x - prev.w - 12), Ui::Type::Display);
    tft.drawString(line, w / 2, prev.y + prev.h / 2, Ui::Type::Display);

    /* Guest has today alone, so the note under the chart stands where the
     * dates do. */
    const bool guest = host.consolePlayerActive() == 0xFF;
    Practice::Summary all;
    for (uint8_t i = 0; i < dayCount_; ++i) {
        all.right += daySum_[i].right;
        all.tried += daySum_[i].tried;
    }
    if (all.tried == 0) {
        tft.setTextColor(Ui::muted(), Ui::bg());
        tft.drawString(tr("Not practised yet"), w / 2, chart.y + chart.h / 2, Ui::Type::Text);
    } else {
        snprintf(line, sizeof(line), tr("%u%% right, %u questions"), static_cast<unsigned>(all.percent()),
                 static_cast<unsigned>(all.tried));
        tft.drawString(line, w / 2, 74, Ui::Type::Text);
        const int16_t foot = static_cast<int16_t>(chart.y + chart.h);
        tft.setTextColor(Ui::muted(), Ui::bg());
        tft.setTextDatum(MR_DATUM);
        for (const uint8_t pct : {0, 50, 100}) {
            const int16_t y = static_cast<int16_t>(foot - chart.h * pct / 100);
            tft.drawFastHLine(chart.x, y, chart.w, Ui::outline());
            snprintf(line, sizeof(line), "%u", static_cast<unsigned>(pct));
            tft.drawString(line, chart.x - 4, y, Ui::Type::Caption);
        }
        /* At least ten places, so a first day is a bar and not a slab. */
        const int16_t slot = static_cast<int16_t>(chart.w / max<uint8_t>(dayCount_, 10));
        for (uint8_t i = 0; i < dayCount_; ++i) {
            const uint8_t pct = daySum_[i].percent();
            const int16_t bar = static_cast<int16_t>(max<int32_t>(2, chart.h * pct / 100));
            const int16_t x = static_cast<int16_t>(chart.x + i * slot + 1);
            tft.fillRect(x, foot - bar, slot > 4 ? slot - 3 : slot - 1, bar, Ui::accent());
        }
        const auto label = [&](uint8_t i, int16_t x, uint8_t datum) {
            const uint16_t key = dayKey_[i];
            if (Practice::isSession(key)) {
                snprintf(line, sizeof(line), "#%u", static_cast<unsigned>(key & ~Practice::SESSION_BIT));
            } else {
                int year = 0, month = 0, day = 0;
                Practice::dateOf(key, year, month, day);
                Clock::monthDay(static_cast<uint8_t>(month - 1), static_cast<uint8_t>(day), line, sizeof(line));
            }
            tft.setTextDatum(datum);
            tft.drawString(line, x, foot + 4, Ui::Type::Caption);
        };
        if (!guest) label(0, chart.x, TL_DATUM);
        if (!guest && dayCount_ > 1) {
            const int16_t end = static_cast<int16_t>(chart.x + dayCount_ * slot);
            if (end - chart.x > 90) label(static_cast<uint8_t>(dayCount_ - 1), end, TR_DATUM);
        }
    }
    if (guest) {
        tft.setTextDatum(TC_DATUM);
        tft.setTextColor(Ui::muted(), Ui::bg());
        tft.drawString(tr("Guests' practice is not kept"), w / 2, chart.y + chart.h + 4, Ui::Type::Caption);
    }
    tft.setTextDatum(TL_DATUM);
    drawFoot(tft, tr("Results"));
}
