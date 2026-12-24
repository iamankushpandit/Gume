// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#include "PercentCircleGame.h"
#include "engine/AppRegistry.h"
#include "ui/Lang.h"

using Lang::tr;

namespace {
constexpr uint16_t PERCENT_FILL = 0xFCA8;     // Ui::rgb(255, 202, 84) - golden/orange
constexpr uint16_t PERCENT_EMPTY = 0x39EF;    // similar to surface
constexpr uint16_t PERCENT_OUTLINE = 0x2478;  // Ui::rgb(36, 132, 204) - blue
constexpr uint16_t YELLOW = 0xFEC0;
namespace PC = PercentCourse;

/* Two layouts, one per canvas (Game::playsInPortrait()). Landscape is the
 * one this screen always had, number for number: the circle on the left,
 * the answers in a two-by-two to its right, the note under them and the
 * counters along the bottom. Portrait stacks it: the counters under the top
 * bar, the question, the circle centred and bigger, the note, and the four
 * answers -- or the shading controls -- in one row along the bottom. Every
 * draw and every hit test asks layoutFor() with the canvas it has now, so a
 * device pivoted mid-round redraws the same round the other way up. */
struct Layout {
    int16_t statusY, statusH, statusTextY;      // "Level 1  Score 0  Streak 0"
    int16_t promptY, promptH, promptCy;         // the question's band
    int16_t circleCx, circleCy, circleR;
    int16_t optX, optY, optW, optH, optCol, optRow;
    uint8_t optCols;                            // the answers' grid, across
    Rect minus, value, plus, ok;                // the shading controls
    uint8_t valueFont;
    /* How the answer went, or a new level's name. It used to be a card drawn
     * over the circle and the buttons, which left pieces behind. */
    Rect note;
};

constexpr Layout layoutFor(int16_t w, int16_t h) {
    return h > w
        ? Layout{32, 14, 35,
                 48, 34, 64,
                 static_cast<int16_t>(w / 2), 154, 66,
                 12, 262, 50, 46, 55, 0,
                 4,
                 Rect{12, 262, 50, 46}, Rect{66, 262, 52, 46}, Rect{122, 262, 50, 46},
                 Rect{176, 262, 52, 46},
                 2,
                 Rect{0, 226, w, 32}}
        : Layout{222, 18, 226,
                 48, 34, 60,
                 96, 130, 62,
                 164, 96, 70, 38, 76, 44,
                 2,
                 Rect{164, 152, 34, 34}, Rect{200, 152, 38, 34}, Rect{240, 152, 34, 34},
                 Rect{276, 152, 34, 34},
                 1,
                 Rect{162, 190, 158, 30}};
}

constexpr Layout LAND = layoutFor(GAME_CANVAS_WIDTH, GAME_CANVAS_HEIGHT);
constexpr Layout PORT = layoutFor(GAME_CANVAS_HEIGHT, GAME_CANVAS_WIDTH);
/* Portrait, top to bottom: nothing overlaps its neighbour (the circle's ring
 * is three pixels outside its radius), and nothing leaves the canvas. */
static_assert(PORT.statusY >= TOP_BAR_HEIGHT && PORT.statusY + PORT.statusH <= PORT.promptY &&
                  PORT.promptY + PORT.promptH < PORT.circleCy - PORT.circleR - 3 &&
                  PORT.circleCy + PORT.circleR + 3 < PORT.note.y &&
                  PORT.note.y + PORT.note.h <= PORT.optY && PORT.note.y + PORT.note.h <= PORT.ok.y,
              "the portrait stack overlaps itself");
static_assert(PORT.optX + 3 * PORT.optCol + PORT.optW + 12 <= GAME_CANVAS_HEIGHT &&
                  PORT.optY + PORT.optH + Ui::BUTTON_SHADOW_DY <= GAME_CANVAS_WIDTH &&
                  PORT.ok.x + PORT.ok.w + 12 <= GAME_CANVAS_HEIGHT &&
                  PORT.ok.y + PORT.ok.h + Ui::BUTTON_SHADOW_DY <= GAME_CANVAS_WIDTH,
              "the portrait answers or controls would leave the canvas");
static_assert(2 * (PORT.circleR + 3) <= GAME_CANVAS_HEIGHT - 16, "the portrait circle is wider than the canvas");
static_assert(LAND.statusY + LAND.statusH <= GAME_CANVAS_HEIGHT, "the landscape counters would leave the canvas");
/* An answer is a percentage or a whole number, "100%" at its widest: 34px of
 * font 2 on a portrait button's 38. The level line is held to LEVEL_LINE_MAX
 * characters of font 1. */
static_assert(3 * 8 + 9 <= PORT.optW - 12, "an answer would not fit its portrait button");
static_assert(PC::LEVEL_LINE_MAX * 6 <= PORT.note.w - 16, "a level line would not fit the portrait note");

/* A selection that is not one of the four option buttons: the shading
 * round's OK. */
constexpr int8_t SUBMIT = 4;

}

const char* PercentCircleGame::title() const {
    return percentCircleAppMetadata().screenTitle != nullptr
        ? percentCircleAppMetadata().screenTitle
        : percentCircleAppMetadata().title;
}

/* A new visit, or New game from the Carry on card: the tally starts over,
 * the level does not. It used to follow the streak, so one wrong tap fell to
 * level 1, and every visit began there. */
void PercentCircleGame::begin(AppContext& host) {
    score_ = 0;
    rounds_ = 0;
    streak_ = 0;
    ladder_.start(PC::LEVEL_COUNT, host.courseLevel());
    startLevel();
    announce_ = false;
    newRound();
    markFullDirty();
}

/* One answered question is worth coming back to. Nothing here runs on a
 * clock. */
Game::Keep PercentCircleGame::keepsGame() const {
    return rounds_ > 0 ? Keep::Ask : Keep::No;
}

void PercentCircleGame::startLevel() {
    deck_.reset(PC::poolSize(ladder_.level()));
}

void PercentCircleGame::newRound() {
    item_ = deck_.next(esp_random());
    PC::make(ladder_.level(), item_, esp_random(), q_);
    banner_ = announce_;
    announce_ = false;
    selected_ = -1;
    roundComplete_ = false;
    currentPercent_ = 0;
}

/* One try: the right answer is shown either way, where wrong taps used to
 * be retried until right and still score. */
void PercentCircleGame::answer(AppContext& host, bool right, int8_t pressed) {
    selected_ = pressed;
    roundComplete_ = true;
    ++rounds_;
    if (right) {
        ++score_;
        ++streak_;
        host.saveBestScore(percentCircleAppMetadata().score->bestKey, score_, false);
    } else {
        streak_ = 0;
        deck_.missed(item_);
    }
    const Course::Ladder::Step step = ladder_.answer(right);
    if (step != Course::Ladder::Step::Stay) {
        host.setCourseLevel(ladder_.level());
        startLevel();
    }
    if (step == Course::Ladder::Step::Up) {
        announce_ = true;
        host.pulseRgb(0, 255, 40, 450);
        host.playSound(Sound::LevelUp);
    } else if (right) {
        host.beepOk();
    } else {
        host.beepError();
    }
}

void PercentCircleGame::fillSlice(Ui::Renderer& tft, int16_t cx, int16_t cy, int16_t radius, float startAngle, float endAngle, uint16_t color) const {
    /* Pre-correct the radius per axis so the wedge lands on the circle that
     * fillCircle actually drew.
     *
     * The renderer may scale x and y by different amounts -- on a 480x320
     * panel the game canvas stretches 1.5 across and 1.333 down. fillCircle
     * takes a single radius and uses the average of the two, so it stays a
     * circle. These wedge points are computed here in canvas space and then
     * scaled independently, so without this they land on an ellipse instead:
     * the fill bulges past the rim at the sides and falls short at the top and
     * bottom, which is what made the arcs look wrong rather than merely
     * mis-sized. Dividing by each axis and multiplying by the average puts
     * both back on the same circle. On a board where the scales are equal --
     * every board today -- avg/sx and avg/sy are 1 and this is the old code. */
    const float avg = tft.imageScale();
    const float sxAxis = tft.imageScaleX();
    const float syAxis = tft.imageScaleY();
    const float rx = (sxAxis > 0.0f) ? radius * avg / sxAxis : static_cast<float>(radius);
    const float ry = (syAxis > 0.0f) ? radius * avg / syAxis : static_cast<float>(radius);

    const float step = PI / 24.0f;
    float angle = startAngle;
    while (angle < endAngle) {
        const float next = min(endAngle, angle + step);
        const int16_t x1 = cx + static_cast<int16_t>(cosf(angle) * rx);
        const int16_t y1 = cy + static_cast<int16_t>(sinf(angle) * ry);
        const int16_t x2 = cx + static_cast<int16_t>(cosf(next) * rx);
        const int16_t y2 = cy + static_cast<int16_t>(sinf(next) * ry);
        tft.fillTriangle(cx, cy, x1, y1, x2, y2, color);
        angle = next;
    }
}

Rect PercentCircleGame::optionRect(uint8_t index, int16_t w, int16_t h) const {
    const Layout l = layoutFor(w, h);
    const int16_t col = index % l.optCols;
    const int16_t row = index / l.optCols;
    return Rect{static_cast<int16_t>(l.optX + col * l.optCol), static_cast<int16_t>(l.optY + row * l.optRow),
                l.optW, l.optH};
}

Rect PercentCircleGame::minusRect(int16_t w, int16_t h) const { return layoutFor(w, h).minus; }
Rect PercentCircleGame::valueRect(int16_t w, int16_t h) const { return layoutFor(w, h).value; }
Rect PercentCircleGame::plusRect(int16_t w, int16_t h) const { return layoutFor(w, h).plus; }
Rect PercentCircleGame::okRect(int16_t w, int16_t h) const { return layoutFor(w, h).ok; }

void PercentCircleGame::drawCircle(Ui::Renderer& tft, uint8_t percent, bool highlight) const {
    const Layout l = layoutFor(tft.width(), tft.height());
    const int16_t cx = l.circleCx;
    const int16_t cy = l.circleCy;
    const int16_t radius = l.circleR;
    tft.fillCircle(cx, cy, radius + 3, highlight ? Ui::warning() : Ui::surface());
    tft.fillCircle(cx, cy, radius, PERCENT_EMPTY);

    if (percent > 0) {
        const float fillAngle = (percent / 100.0f) * TWO_PI;
        fillSlice(tft, cx, cy, radius, -PI / 2.0f, -PI / 2.0f + fillAngle, PERCENT_FILL);
    }

    tft.drawCircle(cx, cy, radius, PERCENT_OUTLINE);

    for (uint8_t i = 0; i < 10; ++i) {
        const float angle = -PI / 2.0f + i * TWO_PI / 10.0f;
        const int16_t x = cx + static_cast<int16_t>(cosf(angle) * radius);
        const int16_t y = cy + static_cast<int16_t>(sinf(angle) * radius);
        tft.drawLine(cx, cy, x, y, Ui::rgb(100, 150, 200));
    }
}

void PercentCircleGame::drawOptions(Ui::Renderer& tft) const {
    char label[12];
    for (uint8_t i = 0; i < 4; ++i) {
        uint16_t fill = Ui::panel();
        uint16_t text = Ui::text();
        uint16_t outline = Ui::outline();
        if (roundComplete_ && i == q_.correct) {
            fill = Ui::success();
            text = Ui::onFill(fill);
            outline = Ui::success();
        } else if (roundComplete_ && i == selected_) {
            fill = Ui::error();
            text = Ui::onFill(fill);
            outline = Ui::error();
        }
        PC::optionText(q_, q_.options[i], label, sizeof(label));
        Ui::drawButton(tft, optionRect(i, tft.width(), tft.height()), label, fill, outline, text, false, 2);
    }
}

/* - the box + and OK. From Fives on the box says "?": the circle is what is
 * read, not the number beside it. */
void PercentCircleGame::drawShadeControls(Ui::Renderer& tft) const {
    const int16_t w = tft.width(), h = tft.height();
    const Layout l = layoutFor(w, h);
    const Rect box = valueRect(w, h);
    tft.fillRoundRect(box.x, box.y, box.w, box.h, 4, Ui::panel());
    tft.drawRoundRect(box.x, box.y, box.w, box.h, 4, Ui::outline());
    tft.setTextColor(Ui::text(), Ui::panel());
    tft.setTextDatum(MC_DATUM);
    char valueStr[8];
    if (PC::showShadedValue(q_.level) || roundComplete_) {
        snprintf(valueStr, sizeof(valueStr), "%u%%", currentPercent_);
    } else {
        snprintf(valueStr, sizeof(valueStr), "?");
    }
    tft.drawString(valueStr, static_cast<int16_t>(box.x + box.w / 2), static_cast<int16_t>(box.y + box.h / 2),
                   l.valueFont);
    Ui::drawPagerButton(tft, minusRect(w, h), "-", currentPercent_ > 0 && !roundComplete_);
    Ui::drawPagerButton(tft, plusRect(w, h), "+", currentPercent_ < 100 && !roundComplete_);
    /* OK looks the same whatever the circle shows: it changes only once
     * pressed, green or red. */
    uint16_t okFill = Ui::accent();
    if (roundComplete_) okFill = currentPercent_ == q_.answer ? Ui::success() : Ui::error();
    Ui::drawButton(tft, okRect(w, h), tr("OK"), okFill, Ui::outline(), Ui::onFill(okFill), false, Ui::Type::Text);
    tft.setTextDatum(TL_DATUM);
}

void PercentCircleGame::update(AppContext& host, const TouchPoint& touch) {
    if (!touch.justPressed) {
        return;
    }
    if (roundComplete_) {
        /* A new round of another kind paints other regions, so it clears
         * the screen; one of the same kind is content in the same places. */
        const PC::Mode before = q_.mode;
        newRound();
        if (q_.mode != before) {
            markFullDirty();
        } else {
            markDirty();
        }
        return;
    }
    Ui::Renderer& tft = host.display();
    const int16_t w = tft.width(), h = tft.height();
    if (q_.mode == PC::Mode::Shade) {
        const uint8_t step = PC::shadeStep(q_.level);
        if (minusRect(w, h).contains(touch.x, touch.y, TOUCH_HIT_SLOP)) {
            if (currentPercent_ >= step) {
                currentPercent_ = static_cast<uint8_t>(currentPercent_ - step);
                markDirty();
            }
            return;
        }
        if (plusRect(w, h).contains(touch.x, touch.y, TOUCH_HIT_SLOP)) {
            if (currentPercent_ + step <= 100) {
                currentPercent_ = static_cast<uint8_t>(currentPercent_ + step);
                markDirty();
            }
            return;
        }
        if (okRect(w, h).contains(touch.x, touch.y, TOUCH_HIT_SLOP)) {
            answer(host, currentPercent_ == q_.answer, SUBMIT);
            markDirty();
        }
        return;
    }
    for (uint8_t i = 0; i < 4; ++i) {
        if (optionRect(i, w, h).contains(touch.x, touch.y, TOUCH_HIT_SLOP)) {
            answer(host, i == q_.correct, static_cast<int8_t>(i));
            markDirty();
            return;
        }
    }
}

void PercentCircleGame::renderStatic(AppContext& host) {
    Ui::Renderer& tft = host.display();
    Ui::clear(tft);
    host.drawTopBar(title());
}

void PercentCircleGame::renderDynamic(AppContext& host) {
    Ui::Renderer& tft = host.display();
    const int16_t w = tft.width(), h = tft.height();
    const Layout l = layoutFor(w, h);
    /* Room for a translation: a letter may be two bytes. */
    char buf[144];
    char fit[sizeof(buf)];

    /* The question, in font 4 where it fits beside nothing. */
    PC::prompt(q_, buf, sizeof(buf), Lang::tr);
    tft.fillRect(0, l.promptY, w, l.promptH, Ui::bg());
    tft.setTextColor(Ui::muted(), Ui::bg());
    tft.setTextDatum(MC_DATUM);
    const uint8_t promptFont = tft.textWidth(buf, Ui::Type::Display) <= w - 20 ? 4 : 2;
    Ui::fitInto(tft, buf, fit, sizeof(fit), static_cast<int16_t>(w - 20), promptFont);
    tft.drawString(fit, static_cast<int16_t>(w / 2), l.promptCy, promptFont);

    /* The circle: what was asked about -- and for a fraction or "what
     * percent", nothing until answered, then the answer. While shading, what
     * the player has shaded. */
    uint8_t shaded = q_.percent;
    if (q_.mode == PC::Mode::Shade) {
        shaded = currentPercent_;
    } else if (q_.mode == PC::Mode::Fraction || q_.mode == PC::Mode::WhatPercent) {
        shaded = roundComplete_ ? PC::shownPercent(q_) : 0;
    }
    drawCircle(tft, shaded, false);

    if (q_.mode == PC::Mode::Shade) {
        drawShadeControls(tft);
    } else {
        drawOptions(tft);
    }

    const Rect& note = l.note;
    tft.fillRect(note.x, note.y, note.w, note.h, Ui::bg());
    tft.setTextDatum(MC_DATUM);
    const int16_t cx = static_cast<int16_t>(note.x + note.w / 2);
    if (roundComplete_) {
        const bool right = q_.mode == PC::Mode::Shade ? currentPercent_ == q_.answer
                                                       : selected_ == static_cast<int8_t>(q_.correct);
        tft.setTextColor(Ui::readOn(right ? Ui::success() : Ui::error(), Ui::bg()), Ui::bg());
        if (right) {
            Ui::fitInto(tft, tr("Correct!"), fit, sizeof(fit), note.w, Ui::Type::Text);
            tft.drawString(fit, cx, note.y + 8, Ui::Type::Text);
        } else {
            char answerText[12];
            PC::optionText(q_, q_.answer, answerText, sizeof(answerText));
            if (q_.mode == PC::Mode::Shade) snprintf(answerText, sizeof(answerText), "%u%%", q_.answer);
            snprintf(buf, sizeof(buf), tr("It is %s"), answerText);
            Ui::fitInto(tft, buf, fit, sizeof(fit), note.w, Ui::Type::Text);
            tft.drawString(fit, cx, note.y + 8, Ui::Type::Text);
        }
        tft.setTextColor(Ui::muted(), Ui::bg());
        Ui::fitInto(tft, tr("Tap for the next"), fit, sizeof(fit), note.w, Ui::Type::Caption);
        tft.drawString(fit, cx, note.y + 24, Ui::Type::Caption);
    } else if (banner_) {
        PC::levelLine(q_.level, buf, sizeof(buf), Lang::tr);
        Ui::fitInto(tft, buf, fit, sizeof(fit), note.w, Ui::Type::Caption);
        tft.setTextColor(Ui::readOn(YELLOW, Ui::bg()), Ui::bg());
        tft.drawString(fit, cx, note.y + 14, Ui::Type::Caption);
    } else {
        LevelGoal::line(tft, ladder_, note, Ui::Type::Text);
    }

    tft.setTextColor(Ui::text(), Ui::bg());
    tft.setTextDatum(TL_DATUM);
    tft.fillRect(0, l.statusY, w, l.statusH, Ui::bg());
    snprintf(buf, sizeof(buf), tr("Level %u  Score %u  Streak %u"), static_cast<unsigned>(q_.level),
             static_cast<unsigned>(score_), static_cast<unsigned>(streak_));
    const int16_t dots = static_cast<int16_t>(w - 10 - LevelGoal::ROW_W);
    if (tft.textWidth(buf, Ui::Type::Caption) > dots - 16) {
        /* No room for all three and the dots: the streak goes. */
        const int n = snprintf(buf, sizeof(buf), tr("Level %u"), static_cast<unsigned>(q_.level));
        snprintf(buf + n, sizeof(buf) - n, "  ");
        snprintf(buf + n + 2, sizeof(buf) - n - 2, tr("Score %u"), static_cast<unsigned>(score_));
    }
    tft.drawString(buf, 8, l.statusTextY, Ui::Type::Caption);
    goal_.forget();
    goal_.draw(tft, ladder_, announce_, Rect{dots, static_cast<int16_t>(l.statusTextY - 1),
                                             static_cast<int16_t>(LevelGoal::ROW_W + 4), 10});
}
