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

bool LevelGoal::say(const Course::Ladder& ladder, char* out, size_t size) {
    if (ladder.atTop()) return false;
    const int n = snprintf(out, size, tr("%u more to Level %u"), static_cast<unsigned>(toGo(ladder)),
                           static_cast<unsigned>(ladder.level() + 1));
    return n > 0 && static_cast<size_t>(n) < size;
}

bool LevelGoal::words(Ui::Renderer& tft, const Course::Ladder& ladder, int16_t width, char* out,
                      size_t size) {
    return say(ladder, out, size) && tft.textWidth(out, Ui::Type::Text) <= width;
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
        /* Whole, or the row full: there is nothing left to fill. */
        const char* top = tr("Top level");
        if (tft.textWidth(top, Ui::Type::Caption) <= room.w) {
            tft.setTextDatum(ML_DATUM);
            tft.setTextColor(Ui::text(), Ui::bg());
            tft.drawString(top, room.x, cy, Ui::Type::Caption);
            tft.setTextDatum(TL_DATUM);
        } else if (room.w >= ROW_W) {
            drawDots(tft, room.x, cy, DOTS);
        }
    } else if (room.w < ROW_W) {
        /* Dots cut short would say a shorter way: none, then. */
        if (room.w > 0) tft.fillRect(room.x, room.y, room.w, room.h, Ui::bg());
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

void LevelGoal::between(Ui::Renderer& tft, const Course::Ladder& ladder, bool justUp, int16_t from,
                        int16_t to, int16_t rowY) {
    draw(tft, ladder, justUp, Rect{from, static_cast<int16_t>(rowY + 3), static_cast<int16_t>(to - from), 10});
}

Rect LevelGoal::besideButton(const Rect& button, int16_t rightEdge) {
    const int16_t x = static_cast<int16_t>(button.x + button.w + Ui::BUTTON_SHADOW_DX + 3);
    return Rect{x, static_cast<int16_t>(button.y + 2), static_cast<int16_t>(rightEdge - x), 12};
}

void LevelGoal::beside(Ui::Renderer& tft, const Course::Ladder& ladder, bool justUp, int16_t levelX,
                       uint8_t level, int16_t rightEdge, const char* right, int16_t rowY) {
    char buf[48];
    snprintf(buf, sizeof(buf), tr("Level %u"), static_cast<unsigned>(level));
    const int16_t from = static_cast<int16_t>(levelX + tft.textWidth(buf, Ui::Type::Text) + 7);
    const int16_t to = static_cast<int16_t>(rightEdge - tft.textWidth(right, Ui::Type::Text) - 4);
    between(tft, ladder, justUp, from, to, rowY);
}

void LevelGoal::line(Ui::Renderer& tft, const Course::Ladder& ladder, const Rect& room, uint8_t font) {
    char buf[96];
    if (!say(ladder, buf, sizeof(buf))) return;
    if (tft.textWidth(buf, font) > room.w) font = Ui::Type::Caption;
    if (tft.textWidth(buf, font) > room.w) return;
    tft.setTextDatum(MC_DATUM);
    tft.setTextColor(Ui::muted(), Ui::bg());
    tft.drawString(buf, static_cast<int16_t>(room.x + room.w / 2),
                   static_cast<int16_t>(room.y + room.h / 2), font);
    tft.setTextDatum(TL_DATUM);
}

void LevelGoal::column(Ui::Renderer& tft, const Course::Ladder& ladder, bool justUp, const Rect& room) {
    char buf[96];
    if (justUp) {
        snprintf(buf, sizeof(buf), "%s", tr("Level up!"));
    } else if (!say(ladder, buf, sizeof(buf))) {
        return;                   // the dots' place says "Top level"
    }
    constexpr uint8_t ROWS = 4;
    char lines[ROWS][Ui::WRAP_LINE_MAX];
    const uint8_t rows = Ui::wrapLines(tft, buf, room.w, Ui::Type::Text, lines, ROWS);
    if (rows > ROWS || rows * 18 > room.h) return;              // all of it or none
    for (uint8_t i = 0; i < rows; ++i) {
        if (tft.textWidth(lines[i], Ui::Type::Text) > room.w) return;
    }
    tft.setTextDatum(TL_DATUM);
    tft.setTextColor(Ui::text(), Ui::bg());
    for (uint8_t i = 0; i < rows; ++i) {
        tft.drawString(lines[i], room.x, static_cast<int16_t>(room.y + i * 18), Ui::Type::Text);
    }
}

void LevelGoal::row(Ui::Renderer& tft, const Course::Ladder& ladder, bool justUp, const Rect& room,
                    const char* banner) {
    const bool top = ladder.atTop() && !justUp;
    /* The words count past the dots after a miss, so they are what changed. */
    const uint8_t now = top ? TOP : justUp ? 0 : toGo(ladder);
    if (now == drawn_) return;
    drawn_ = now;
    tft.fillRect(room.x, room.y, room.w, room.h, Ui::bg());
    char buf[96];
    if (banner != nullptr) {
        snprintf(buf, sizeof(buf), "%s", banner);
    } else if (top || justUp) {
        snprintf(buf, sizeof(buf), "%s", top ? tr("Top level") : tr("Level up!"));
    } else if (!say(ladder, buf, sizeof(buf))) {
        buf[0] = '\0';
    }
    const int16_t dots = top ? 0 : ROW_W;
    const int16_t left = static_cast<int16_t>(room.w - (top ? 0 : ROW_W + 8));
    uint8_t font = Ui::Type::Text;
    if (tft.textWidth(buf, font) > left) font = Ui::Type::Caption;
    int16_t wide = static_cast<int16_t>(tft.textWidth(buf, font));
    if (wide > left) wide = 0;                                  // dots alone
    const int16_t cy = static_cast<int16_t>(room.y + room.h / 2);
    int16_t x = static_cast<int16_t>(room.x + (room.w - dots - wide - (dots > 0 && wide > 0 ? 8 : 0)) / 2);
    if (!top) {
        drawDots(tft, x, cy, full(ladder, justUp));
        x = static_cast<int16_t>(x + ROW_W + 8);
    }
    if (wide == 0) return;
    tft.setTextDatum(ML_DATUM);
    tft.setTextColor(banner != nullptr ? Ui::readOn(Ui::warning(), Ui::bg()) : Ui::text(), Ui::bg());
    tft.drawString(buf, x, cy, font);
    tft.setTextDatum(TL_DATUM);
}
