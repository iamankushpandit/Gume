// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#include "LevelGoal.h"

#include "ui/Lang.h"
#include "ui/Renderer.h"
#include "ui/Type.h"
#include "ui/Ui.h"

#include <stdio.h>

using Lang::tr;

namespace {

void drawDot(Ui::Renderer& tft, int16_t x, int16_t cy, uint8_t index, bool isFull) {
    const int16_t cx = static_cast<int16_t>(x + LevelGoal::DOT_R + index * LevelGoal::DOT_STEP);
    tft.fillCircle(cx, cy, LevelGoal::DOT_R, isFull ? Ui::success() : Ui::muted());
    if (!isFull) tft.fillCircle(cx, cy, LevelGoal::DOT_R - 1, Ui::bg());
}

}  // namespace

bool LevelGoal::words(const Course::Ladder& ladder, char* out, size_t size) {
    if (ladder.atTop()) return false;
    snprintf(out, size, tr("%u more to Level %u"), static_cast<unsigned>(toGo(ladder)),
             static_cast<unsigned>(ladder.level() + 1));
    return true;
}

void LevelGoal::drawDots(Ui::Renderer& tft, int16_t x, int16_t cy, uint8_t fullDots) {
    for (uint8_t i = 0; i < DOTS; ++i) drawDot(tft, x, cy, i, i < fullDots);
}

void LevelGoal::draw(Ui::Renderer& tft, const Course::Ladder& ladder, bool justUp, const Rect& room) {
    const uint8_t now = ladder.atTop() && !justUp ? TOP : full(ladder, justUp);
    if (now == drawn_) return;
    const int16_t cy = static_cast<int16_t>(room.y + room.h / 2);

    if (now == TOP) {
        tft.fillRect(room.x, room.y, room.w, room.h, Ui::bg());
        /* Whole or not at all: the level beside it is already the highest. */
        const char* top = tr("Top level");
        if (tft.textWidth(top, Ui::Type::Caption) <= room.w) {
            tft.setTextDatum(ML_DATUM);
            tft.setTextColor(Ui::text(), Ui::bg());
            tft.drawString(top, room.x, cy, Ui::Type::Caption);
            tft.setTextDatum(TL_DATUM);
        }
    } else if (drawn_ > DOTS) {
        tft.fillRect(room.x, room.y, room.w, room.h, Ui::bg());
        drawDots(tft, room.x, cy, now);
    } else {
        for (uint8_t i = 0; i < DOTS; ++i) {
            if ((i < now) != (i < drawn_)) drawDot(tft, room.x, cy, i, i < now);
        }
    }
    drawn_ = now;
}
