// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#include "TimeGame.h"
#include "engine/AppRegistry.h"
#include "ui/Lang.h"

using Lang::tr;

namespace {
constexpr uint16_t BLUE = 0x24BD;
constexpr uint16_t GREEN = 0x05D1;
constexpr uint16_t RED = 0xE8E4;
constexpr uint16_t CLOCK_FACE = 0xF7BE;
constexpr uint16_t HAND = 0x0843;
constexpr uint16_t MINUTE_HAND = 0xE8E4;
constexpr uint16_t YELLOW = 0xFEC0;

/* Two layouts, one per canvas (Game::playsInPortrait()). Landscape has the
 * dial between the two halves of the score header, the question under it, the
 * answers below and the feedback line on the last rows. Portrait stacks it: the
 * header, then a dial a quarter bigger again, the question -- on two lines
 * where one will not hold it -- a feedback line of its own, and the answers
 * as a two-by-two. Every draw and every hit test asks layoutFor() with the
 * canvas it has now, so a device pivoted mid-question redraws the same
 * question the other way up. */
struct Layout {
    int16_t clockCx, clockCy, clockR;
    int16_t headerH;            // the score header's clear, from HEADER_Y
    int16_t headerW;            // each half of it
    uint8_t secondFont;         // Score and Best's font
    Rect prompt;                // the question
    uint8_t promptLines;        // lines of font 2 it may wrap to
    Rect feedback;              // "Correct - tap for next", or a level's name
    int16_t buttonX, buttonTop, buttonW, buttonH, colStep, rowStep;
    /* The answers' font: portrait's is font 4 for a time in figures, where
     * all four fit, so a question's answers are never in two sizes. */
    uint8_t labelFont;
    /* drawClock() fills one ring wider than the face, to cover the previous
     * hands. That ring is what everything else has to stay clear of. */
    constexpr int16_t clockOuter() const { return static_cast<int16_t>(clockR + 4); }
};

constexpr int16_t HEADER_MARGIN = 10;
constexpr int16_t HEADER_Y = 33;
constexpr int16_t GOAL_Y = 71;            // landscape: the dots, under the score
constexpr int16_t GOAL_H = 10;
/* A few pixels of daylight rather than exact adjacency. The two are scaled
 * independently on a panel that is not the canvas size -- positions by the
 * axis scale, the dial's radius by the smaller of the two -- and each rounds
 * on its own. Touching exactly would be correct arithmetic that one rounding
 * change turns back into the bug described below. */
constexpr int16_t HEADER_GAP = 3;

/* The score header's width is derived, and in landscape this is the whole
 * bug. Both strips were a hand-typed 140px wide -- far wider than the text
 * needs -- so they reached x=150 and x=170 while the dial spans 113..207.
 * Every time the score changed, 37px was erased off each shoulder of the
 * clock, leaving the face as a narrow vertical strip with two square bites
 * out of it. renderDynamic() draws the clock first and the header second, so
 * this happened on the very first frame and on every board; the 4-inch panel
 * made it 48px a side and unmissable.
 *
 * Deriving the width from the dial means the two cannot drift apart again. If
 * a longer score ever needs more room, the dial has to give it up explicitly
 * rather than by being quietly painted over. In portrait the dial is below
 * the header instead, and the header is shortened to clear it.
 *
 * The vertical budget in landscape is tight and was overdrawn: at cy=91 with
 * radius 49 the outer fill reached y=144 and printed the top of "Which time is
 * shown?" out of existence. cy=86 with radius 43 puts the outer fill at
 * 39..133, clear of the question at 136 with three rows to spare. */
constexpr Layout layoutFor(int16_t w, int16_t h) {
    return h > w
        ? Layout{static_cast<int16_t>(w / 2), 122, 54,
                 28, static_cast<int16_t>(w / 2 - HEADER_MARGIN), 1,
                 Rect{8, 182, static_cast<int16_t>(w - 16), 34}, 2,
                 Rect{8, 218, static_cast<int16_t>(w - 16), 18},
                 6, 238, static_cast<int16_t>((w - 18) / 2), 36, static_cast<int16_t>((w - 18) / 2 + 6), 42,
                 4}
        : Layout{static_cast<int16_t>(w / 2), 86, 43,
                 36, static_cast<int16_t>(w / 2 - (43 + 4) - HEADER_MARGIN - HEADER_GAP), 2,
                 Rect{8, 136, 304, 16}, 1,
                 Rect{20, 221, static_cast<int16_t>(w - 40), 17},
                 18, 152, 132, 30, 152, 34,
                 2};
}

constexpr Layout LAND = layoutFor(GAME_CANVAS_WIDTH, GAME_CANVAS_HEIGHT);
constexpr Layout PORT = layoutFor(GAME_CANVAS_HEIGHT, GAME_CANVAS_WIDTH);
static_assert(LAND.headerW > 90 && PORT.headerW > 90,
              "The score header needs room for 'Streak 0' at font 2. If the "
              "dial has grown enough to squeeze it, move the dial down or "
              "shrink it -- do not let the header clear over it again.");
static_assert(LAND.clockCx - LAND.clockOuter() >= HEADER_MARGIN + LAND.headerW + HEADER_GAP,
              "the landscape header clear would erase the dial's shoulders");
static_assert(HEADER_Y + LAND.headerH <= GOAL_Y && GOAL_Y + GOAL_H <= LAND.prompt.y,
              "the landscape dots touch the score or the question");
static_assert(HEADER_Y + PORT.headerH + HEADER_GAP <= PORT.clockCy - PORT.clockOuter(),
              "the portrait header clear would erase the top of the dial");
static_assert(LAND.clockCy + LAND.clockOuter() < LAND.prompt.y && PORT.clockCy + PORT.clockOuter() < PORT.prompt.y,
              "the question line must clear the dial");
static_assert(PORT.prompt.y + PORT.prompt.h <= PORT.feedback.y &&
                  PORT.feedback.y + PORT.feedback.h <= PORT.buttonTop,
              "the portrait question, feedback and answers overlap");
static_assert(LAND.prompt.y + LAND.prompt.h <= LAND.buttonTop &&
                  LAND.buttonTop + LAND.rowStep + LAND.buttonH + Ui::BUTTON_SHADOW_DY <= LAND.feedback.y &&
                  LAND.feedback.y + LAND.feedback.h <= GAME_CANVAS_HEIGHT,
              "the landscape question, answers and feedback overlap");
static_assert(PORT.buttonTop + PORT.rowStep + PORT.buttonH + Ui::BUTTON_SHADOW_DY <= GAME_CANVAS_WIDTH &&
                  PORT.buttonX + PORT.colStep + PORT.buttonW + Ui::BUTTON_SHADOW_DX <= GAME_CANVAS_HEIGHT,
              "the portrait answers would leave the canvas");
static_assert(2 * PORT.clockOuter() <= GAME_CANVAS_HEIGHT - 16, "the portrait dial is wider than the canvas");
/* The widest answer is "quarter past 12", 99px of font 2 (TimeCourse's
 * LABEL_MAX is in characters); drawButton() leaves a label 12px less than
 * its button. The longest questions, "What time will it be 45 minutes
 * later?" at 235px of font 2, wrap to two lines in portrait. */
static_assert(99 <= PORT.buttonW - 12 && 99 <= LAND.buttonW - 12, "\"quarter past 12\" would not fit a button");
static_assert(PORT.promptLines * 16 <= PORT.prompt.h, "the portrait question has no room for its lines");

}

const char* TimeGame::title() const {
    return timeGameAppMetadata().title;
}

/* A new visit, or New game from the Carry on card: the score and the streak
 * start over, the level does not. It is the player's, kept by the runtime;
 * it used to be worked out of this visit's score, so every visit began at
 * o'clock however well the player read a clock. */
void TimeGame::begin(AppContext& host) {
    score_ = 0;
    streak_ = 0;
    bestStreak_ = static_cast<uint16_t>(host.getScore(timeGameAppMetadata().score->bestKey, 0));
    ladder_.start(TimeCourse::LEVEL_COUNT, host.courseLevel());
    startLevel();
    announce_ = false;
    newQuestion();
    markDirty();
}

/* One right answer is a score worth coming back to. Nothing here runs on
 * the clock, and the full repaint on the way back resets every record
 * of what is drawn in renderStatic(), so there is no resume() to write. */
Game::Keep TimeGame::keepsGame() const {
    return score_ > 0 ? Keep::Ask : Keep::No;
}

Rect TimeGame::answerRect(uint8_t index, int16_t w, int16_t h) const {
    const Layout l = layoutFor(w, h);
    const int16_t col = index % 2;
    const int16_t row = index / 2;
    return Rect{static_cast<int16_t>(l.buttonX + col * l.colStep),
                static_cast<int16_t>(l.buttonTop + row * l.rowStep), l.buttonW, l.buttonH};
}

/* A new level is a new deck, and a new history for the drawn ones. */
void TimeGame::startLevel() {
    deck_.reset(TimeCourse::poolSize(ladder_.level()));
    recent_.reset();
}

void TimeGame::newQuestion() {
    /* New hands on the clock. drawClock() opens with a fillCircle covering the
     * whole face, so the old hands cannot survive it -- which is what lets the
     * clock be dynamic and a new question cost a repaint of the face rather
     * than of the screen.
     *
     * The buttons are not optional here: the loop repaints one only when its
     * state changed, and the two that were never highlighted go 0 -> 0, so
     * without this they would keep the previous question's times on them. */
    markDirty();
    drawnClock_ = false;
    drawnHeader_ = false;
    drawnPrompt_ = false;
    for (uint8_t i = 0; i < 4; ++i) {
        drawnButton_[i] = 0xFF;
    }
    selected_ = -1;
    answered_ = false;
    banner_ = announce_;
    announce_ = false;

    questionLevel_ = ladder_.level();
    if (TimeCourse::numbered(questionLevel_)) {
        item_ = deck_.next(esp_random());
        TimeCourse::makeNumbered(questionLevel_, item_, esp_random(), question_);
    } else {
        for (uint8_t tries = 0; tries < 20; ++tries) {
            TimeCourse::makeDrawn(questionLevel_, esp_random(), question_);
            if (!recent_.recentlyUsed(TimeCourse::token(question_))) break;
        }
        recent_.remember(TimeCourse::token(question_));
    }
}

void TimeGame::update(AppContext& host, const TouchPoint& touch) {
    if (!touch.justPressed) {
        return;
    }

    if (answered_) {
        newQuestion();
        markDirty();
        return;
    }

    Ui::Renderer& tft = host.display();
    const int16_t w = tft.width(), h = tft.height();
    for (uint8_t i = 0; i < 4; ++i) {
        if (!answerRect(i, w, h).contains(touch.x, touch.y, TOUCH_HIT_SLOP)) {
            continue;
        }
        selected_ = static_cast<int8_t>(i);
        answered_ = true;
        const bool right = i == question_.correct;
        if (right) {
            ++score_;
            ++streak_;
            if (host.saveBestScore(timeGameAppMetadata().score->bestKey, streak_, false)) {
                bestStreak_ = streak_;
            }
        } else {
            streak_ = 0;
            /* Before the ladder moves: a step resets the deck, and the item
             * number belongs to the level that dealt it. */
            if (TimeCourse::numbered(questionLevel_)) deck_.missed(item_);
        }
        /* One try, so the first press is the only one the ladder hears. */
        const Course::Ladder::Step step = ladder_.answer(right);
        if (step != Course::Ladder::Step::Stay) {
            host.setCourseLevel(ladder_.level());
            startLevel();
        }
        if (step == Course::Ladder::Step::Up) {
            /* The flourish in place of the tick, and the colour by hand,
             * since playSound() does not pulse the LED. A step down says
             * nothing: the questions get easier, and that is the whole of it. */
            announce_ = true;
            host.pulseRgb(0, 255, 40, 450);
            host.playSound(Sound::LevelUp);
        } else if (right) {
            host.beepOk();
        } else {
            host.beepError();
        }
        markDirty();
        return;
    }
}

void TimeGame::drawClock(Ui::Renderer& tft) const {
    /* Everything drawn against the face -- numerals, tick lengths, hands -- is
     * proportional to the radius and moves with it (32 and 22 at radius 43);
     * if you change one, change them all, or the hands leave the dial. See
     * layoutFor() for why landscape's dial is the size it is. */
    const Layout l = layoutFor(tft.width(), tft.height());
    const int16_t cx = l.clockCx;
    const int16_t cy = l.clockCy;
    const int16_t radius = l.clockR;
    const int16_t numeralInset = static_cast<int16_t>(radius * 32 / 43);
    const int16_t hourHand = static_cast<int16_t>(radius * 22 / 43);
    const int16_t minuteHand = static_cast<int16_t>(radius * 32 / 43);

    tft.fillCircle(cx, cy, l.clockOuter(), Ui::surface());
    tft.fillCircle(cx, cy, radius, CLOCK_FACE);
    tft.drawCircle(cx, cy, radius, Ui::outline());

    tft.setTextColor(HAND, CLOCK_FACE);
    tft.setTextDatum(MC_DATUM);
    tft.drawString("12", cx, cy - numeralInset, 2);
    tft.drawString("3", cx + numeralInset, cy, 2);
    tft.drawString("6", cx, cy + numeralInset, 2);
    tft.drawString("9", cx - numeralInset, cy, 2);

    for (uint8_t i = 0; i < 12; ++i) {
        const float angle = -PI / 2.0f + i * PI / 6.0f;
        const int16_t x1 = cx + static_cast<int16_t>(cosf(angle) * (radius - 8));
        const int16_t y1 = cy + static_cast<int16_t>(sinf(angle) * (radius - 8));
        const int16_t x2 = cx + static_cast<int16_t>(cosf(angle) * (radius - 3));
        const int16_t y2 = cy + static_cast<int16_t>(sinf(angle) * (radius - 3));
        tft.drawLine(x1, y1, x2, y2, HAND);
    }
    /* From "Any minute" on, the sixty minutes are marked round the rim:
     * counting on from a numeral needs something to count. Short, and
     * outside the numerals, so the face still reads at a glance. */
    if (question_.minuteMarks) {
        for (uint8_t i = 0; i < 60; ++i) {
            if (i % 5 == 0) continue;
            const float angle = -PI / 2.0f + i * PI / 30.0f;
            tft.drawLine(cx + static_cast<int16_t>(cosf(angle) * (radius - 5)),
                         cy + static_cast<int16_t>(sinf(angle) * (radius - 5)),
                         cx + static_cast<int16_t>(cosf(angle) * (radius - 2)),
                         cy + static_cast<int16_t>(sinf(angle) * (radius - 2)), HAND);
        }
    }

    const uint8_t hour = question_.shown / 60;
    const uint8_t minute = question_.shown % 60;
    const float hourAngle = -PI / 2.0f + (hour + minute / 60.0f) * PI / 6.0f;
    const float minuteAngle = -PI / 2.0f + minute * PI / 30.0f;
    const int16_t hx = cx + static_cast<int16_t>(cosf(hourAngle) * hourHand);
    const int16_t hy = cy + static_cast<int16_t>(sinf(hourAngle) * hourHand);
    const int16_t mx = cx + static_cast<int16_t>(cosf(minuteAngle) * minuteHand);
    const int16_t my = cy + static_cast<int16_t>(sinf(minuteAngle) * minuteHand);
    /* The hour hand is two lines a pixel apart, which at 1:1 are one hand two
     * pixels wide. On a stretched canvas -- a tablet, the 4-inch board -- a
     * line stays one panel pixel thick while the pixel between the two grows,
     * so the hand was two thin lines with a gap down the middle. So it is
     * offered first as one round-ended stroke down the middle of those two
     * lines, which a stretched canvas draws in the panel's own pixels; at 1:1
     * nobody takes it and the lines are drawn as they always were. The
     * minute hand is one line, offered the same way so that it is as thin
     * beside the hour hand on a tablet as it is on a board. */
    const float hand[5] = {cx + 1.0f, cy + 0.5f, hx + 1.0f, hy + 0.5f, 1.0f};
    if (!tft.drawCapsulesArt(hand, 1, HAND)) {
        tft.drawLine(cx, cy, hx, hy, HAND);
        tft.drawLine(cx + 1, cy, hx + 1, hy, HAND);
    }
    const float minuteStroke[5] = {cx + 0.5f, cy + 0.5f, mx + 0.5f, my + 0.5f, 0.5f};
    if (!tft.drawCapsulesArt(minuteStroke, 1, MINUTE_HAND)) {
        tft.drawLine(cx, cy, mx, my, MINUTE_HAND);
    }
    tft.fillCircle(cx, cy, 4, HAND);
    tft.setTextDatum(TL_DATUM);
}

void TimeGame::renderStatic(AppContext& host) {
    Ui::Renderer& tft = host.display();
    Ui::clear(tft);
    host.drawTopBar(title());

    for (uint8_t i = 0; i < 4; ++i) {
        drawnButton_[i] = 0xFF;
    }
    drawnScore_ = 0xFFFF;
    drawnStreak_ = 0xFFFF;
    drawnAnswered_ = !answered_;
    drawnHeader_ = false;
    drawnLevel_ = 0;
    drawnPrompt_ = false;
    drawnClock_ = false;
}

/* The question, between the clock and the buttons. It changes with the
 * level, so it is drawn with the question rather than once with the screen;
 * the strip is filled first, so a shorter question leaves no tail. */
void TimeGame::drawPrompt(Ui::Renderer& tft) const {
    const Layout l = layoutFor(tft.width(), tft.height());
    const Rect& r = l.prompt;
    char line[TimeCourse::PROMPT_MAX + 8];
    TimeCourse::prompt(question_, line, sizeof(line), Lang::tr);
    tft.fillRect(r.x, r.y, r.w, r.h, Ui::bg());
    tft.setTextColor(Ui::text(), Ui::bg());
    tft.setTextDatum(MC_DATUM);
    const int16_t cx = static_cast<int16_t>(r.x + r.w / 2);
    const int16_t cy = static_cast<int16_t>(r.y + r.h / 2);
    /* Font 2 where it fits -- "What time will it be 45 minutes later?" is
     * measured, not trusted. Where it does not: two lines of font 2 if the
     * strip has room for them (portrait), font 1 if not (landscape). */
    if (tft.textWidth(line, 2) <= r.w) {
        tft.drawString(line, cx, cy, 2);
    } else if (l.promptLines >= 2) {
        char lines[2][Ui::WRAP_LINE_MAX];
        const uint8_t shown = min<uint8_t>(Ui::wrapLines(tft, line, r.w, 2, lines, 2), 2);
        const int16_t step = max<int16_t>(16, Lang::lineHeight(Ui::Type::Text));
        for (uint8_t i = 0; i < shown; ++i) {
            tft.drawString(lines[i], cx, static_cast<int16_t>(cy - (shown - 1) * step / 2 + i * step), Ui::Type::Text);
        }
    } else {
        tft.drawString(line, cx, cy, 1);
    }
    tft.setTextDatum(TL_DATUM);
}

void TimeGame::renderDynamic(AppContext& host) {
    Ui::Renderer& tft = host.display();
    const int16_t w = tft.width(), h = tft.height();
    const Layout l = layoutFor(w, h);

    /* The clock face is the question: a circle, twelve ticks and two hands.
     * None of it moves while the player is choosing, so it is gated -- but a
     * new question moves the hands, and that must not cost a full repaint.
     * drawClock() fills the whole face before drawing anything on it, so the
     * previous hands are covered rather than left behind. */
    if (!drawnClock_) {
        drawClock(tft);
        drawnClock_ = true;
    }
    if (!drawnPrompt_) {
        drawPrompt(tft);
        drawnPrompt_ = true;
    }

    /* The strip also names a new level over its first question, until that
     * question is answered. */
    const bool answerChanged = (answered_ != drawnAnswered_);
    if (answerChanged) {
        tft.fillRect(l.feedback.x, l.feedback.y, l.feedback.w, l.feedback.h, Ui::bg());
    }

    if (!drawnHeader_ || score_ != drawnScore_ || streak_ != drawnStreak_ ||
        questionLevel_ != drawnLevel_) {
        tft.fillRect(HEADER_MARGIN, HEADER_Y, l.headerW, l.headerH, Ui::bg());
        tft.fillRect(static_cast<int16_t>(w - HEADER_MARGIN - l.headerW), HEADER_Y, l.headerW, l.headerH,
                     Ui::bg());
        char buf[60];
        char fit[60];
        /* A translation may be wider than the English the header was sized
         * for; it is cut to the header's own width rather than drawn over
         * the dial's shoulders. */
        tft.setTextColor(Ui::text(), Ui::bg());
        tft.setTextDatum(TL_DATUM);
        snprintf(buf, sizeof(buf), tr("Level %u"), static_cast<unsigned>(questionLevel_));
        Ui::fitInto(tft, buf, fit, sizeof(fit), l.headerW, Ui::Type::Text);
        tft.drawString(fit, 10, 35, Ui::Type::Text);
        snprintf(buf, sizeof(buf), tr("Score %u"), score_);
        Ui::fitInto(tft, buf, fit, sizeof(fit), l.headerW, l.secondFont);
        tft.drawString(fit, 10, 52, l.secondFont);
        tft.setTextDatum(TR_DATUM);
        snprintf(buf, sizeof(buf), tr("Streak %u"), streak_);
        Ui::fitInto(tft, buf, fit, sizeof(fit), l.headerW, Ui::Type::Text);
        tft.drawString(fit, static_cast<int16_t>(w - 10), 35, Ui::Type::Text);
        snprintf(buf, sizeof(buf), tr("Best %u"), bestStreak_);
        Ui::fitInto(tft, buf, fit, sizeof(fit), l.headerW, l.secondFont);
        tft.drawString(fit, static_cast<int16_t>(w - 10), 52, l.secondFont);
        tft.setTextDatum(TL_DATUM);
        drawnScore_ = score_;
        drawnStreak_ = streak_;
        drawnLevel_ = questionLevel_;
        drawnHeader_ = true;
        goal_.forget();
    }

    /* Upright the dots stand between Level and Streak; the other way up the
     * dial is there, so they stand under the score, left of it. */
    if (h > w) {
        char streak[48];
        snprintf(streak, sizeof(streak), tr("Streak %u"), static_cast<unsigned>(streak_));
        goal_.beside(tft, ladder_, announce_, 10, questionLevel_, static_cast<int16_t>(w - 10), streak, 35);
    } else {
        goal_.draw(tft, ladder_, announce_, Rect{10, GOAL_Y, l.headerW, GOAL_H});
    }

    /* Times in words stay in font 2 everywhere: at font 4 "10 past 1" fills
     * its button edge to edge and the next question's "quarter past 12" does
     * not fit at all, so the size would jump from one question to the next. */
    uint8_t labelFont = question_.label == TimeCourse::Label::Words ? 2 : l.labelFont;
    for (uint8_t i = 0; i < 4 && labelFont != 2; ++i) {
        char label[TimeCourse::LABEL_MAX];
        TimeCourse::format(question_.label, question_.options[i], label, sizeof(label), Lang::tr);
        if (tft.textWidth(label, labelFont) > l.buttonW - 12) labelFont = 2;
    }
    for (uint8_t i = 0; i < 4; ++i) {
        uint8_t state = 0;
        if (answered_) {
            if (i == question_.correct) state = 1;
            else if (i == selected_) state = 2;
        }
        if (state == drawnButton_[i]) {
            continue;
        }
        const uint16_t fill = state == 1 ? GREEN : (state == 2 ? RED : BLUE);
        const uint16_t text = state == 0 ? TFT_WHITE : TFT_BLACK;
        char label[TimeCourse::LABEL_MAX];
        TimeCourse::format(question_.label, question_.options[i], label, sizeof(label), Lang::tr);
        Ui::drawButton(tft, answerRect(i, w, h), label, fill, Ui::outline(), text, false, labelFont);
        drawnButton_[i] = state;
    }

    if (answerChanged) {
        const int16_t fy = static_cast<int16_t>(l.feedback.y + l.feedback.h / 2);
        tft.setTextDatum(MC_DATUM);
        if (answered_) {
            tft.setTextColor(Ui::readOn(selected_ == question_.correct ? GREEN : RED, Ui::bg()), Ui::bg());
            tft.drawString(selected_ == question_.correct ? tr("Correct - tap for next")
                                                          : tr("Green is correct - tap next"),
                           static_cast<int16_t>(w / 2), fy, Ui::Type::Text);
        } else if (banner_) {
            char banner[TimeCourse::LEVEL_LINE_MAX + 1];
            TimeCourse::levelLine(questionLevel_, banner, sizeof(banner), Lang::tr);
            tft.setTextColor(Ui::readOn(YELLOW, Ui::bg()), Ui::bg());
            tft.drawString(banner, static_cast<int16_t>(w / 2), fy, 2);
        } else {
            LevelGoal::line(tft, ladder_, l.feedback, Ui::Type::Text);
        }
        tft.setTextDatum(TL_DATUM);
        drawnAnswered_ = answered_;
    }
}
