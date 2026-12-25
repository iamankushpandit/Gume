// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#include "ColorMixGame.h"
#include "engine/AppRegistry.h"
#include "ui/Lang.h"

using Lang::tr;
using Lang::trc;

namespace {
namespace CMC = ColorMixCourse;
constexpr uint16_t YELLOW = 0xFEC0;

/* The screen, top to bottom, each part cleared only inside its own strip.
 *
 * Two layouts, one per canvas (Game::playsInPortrait()): landscape is the one
 * this screen always had, number for number, and portrait stacks the same
 * strips on the turned canvas with larger swatches and the answers as a
 * taller two-by-two. Every draw and every hit test asks layoutFor() with the
 * canvas it has now, so a device pivoted mid-question redraws the same
 * question the other way up. */
constexpr int16_t HEADER_Y = 33;
constexpr int16_t HEADER_H = 17;
/* A ring round a button sits 2 and 3 px outside it. */
constexpr int16_t RING = 3;

struct Layout {
    Rect line;                          // the line under the header
    Rect leftSwatch, rightSwatch;
    /* The swatches, the sign between them and the names hung 12px under them
     * in font 1. */
    int16_t questionTop, questionH;
    int16_t buttonX, buttonTop, buttonW, buttonH;
    int16_t colStep, rowStep;           // to the next answer across, and down
};

constexpr Layout layoutFor(int16_t w, int16_t h) {
    return h > w
        ? Layout{Rect{10, 52, static_cast<int16_t>(w - 20), 18},
                 Rect{16, 84, 64, 56}, Rect{static_cast<int16_t>(w - 16 - 64), 84, 64, 56},
                 78, 82,
                 12, 172, static_cast<int16_t>((w - 24 - 12) / 2), 58,
                 static_cast<int16_t>((w - 24 - 12) / 2 + 12), 72}
        : Layout{Rect{10, 52, 300, 18},
                 Rect{56, 78, 60, 44}, Rect{204, 78, 60, 44},
                 74, 64,
                 26, 142, 120, 34,
                 148, 44};
}

constexpr Layout LAND = layoutFor(GAME_CANVAS_WIDTH, GAME_CANVAS_HEIGHT);
constexpr Layout PORT = layoutFor(GAME_CANVAS_HEIGHT, GAME_CANVAS_WIDTH);
constexpr bool stacks(const Layout& l, int16_t w, int16_t h) {
    return HEADER_Y + HEADER_H <= l.line.y &&                         // header and line
           l.line.y + l.line.h <= l.questionTop &&                    // line and question
           l.leftSwatch.y + l.leftSwatch.h + 12 + 4 <= l.questionTop + l.questionH &&
           l.questionTop + l.questionH <= l.buttonTop - RING &&       // question and rings
           l.buttonTop + l.rowStep + l.buttonH + RING <= h &&
           l.buttonX - RING >= 0 && l.buttonX + l.colStep + l.buttonW + RING <= w &&
           l.line.x + l.line.w <= w && l.rightSwatch.x + l.rightSwatch.w <= w &&
           l.buttonH + 2 * RING <= l.rowStep && l.buttonW + 2 * RING <= l.colStep;
}
static_assert(stacks(LAND, GAME_CANVAS_WIDTH, GAME_CANVAS_HEIGHT),
              "the landscape strips overlap or leave the canvas");
static_assert(stacks(PORT, GAME_CANVAS_HEIGHT, GAME_CANVAS_WIDTH),
              "the portrait strips overlap or leave the canvas");
/* The text, measured in TFT_eSPI's font 2: the longest line is "Level 5:
 * Opposites make brown" at 190px, the widest button name "yellow-orange" at
 * 86px; "+ ? =" in font 4 is 50px and stands between the swatches. */
static_assert(LAND.line.w >= 190 && PORT.line.w >= 190, "the line is narrower than its longest text");
static_assert(LAND.buttonW >= 86 + 8 && PORT.buttonW >= 86 + 8,
              "an answer is narrower than the longest colour name");
static_assert(PORT.rightSwatch.x - (PORT.leftSwatch.x + PORT.leftSwatch.w) >= 50 + 8,
              "the portrait sign does not fit between the swatches");

constexpr uint32_t RIGHT_HOLD_MS = 900;
constexpr uint32_t WRONG_HOLD_MS = 1800;

/* A swatch's name in the current language, asked for as a colour: "orange",
 * "peach", "olive" and "navy" are other words too. Spelled out beside its
 * context so the tools find each; CMC::SWATCHES keeps the English, and a
 * colour added there and not here is drawn in English rather than wrongly. */
const char* colourName(uint8_t c) {
    switch (c) {
        case CMC::RED: return trc("a colour", "red");
        case CMC::BLUE: return trc("a colour", "blue");
        case CMC::YELLOW: return trc("a colour", "yellow");
        case CMC::WHITE: return trc("a colour", "white");
        case CMC::BLACK: return trc("a colour", "black");
        case CMC::PURPLE: return trc("a colour", "purple");
        case CMC::GREEN: return trc("a colour", "green");
        case CMC::ORANGE: return trc("a colour", "orange");
        case CMC::PINK: return trc("a colour", "pink");
        case CMC::LIGHT_BLUE: return trc("a colour", "light blue");
        case CMC::GRAY: return trc("a colour", "gray");
        case CMC::BROWN: return trc("a colour", "brown");
        case CMC::LIGHT_GREEN: return trc("a colour", "light green");
        case CMC::LILAC: return trc("a colour", "lilac");
        case CMC::PEACH: return trc("a colour", "peach");
        case CMC::CREAM: return trc("a colour", "cream");
        case CMC::TAN: return trc("a colour", "tan");
        case CMC::MAROON: return trc("a colour", "maroon");
        case CMC::NAVY: return trc("a colour", "navy");
        case CMC::DARK_GREEN: return trc("a colour", "dark green");
        case CMC::OLIVE: return trc("a colour", "olive");
        case CMC::RED_ORANGE: return trc("a colour", "red-orange");
        case CMC::YELLOW_ORANGE: return trc("a colour", "yellow-orange");
        case CMC::YELLOW_GREEN: return trc("a colour", "yellow-green");
        case CMC::BLUE_GREEN: return trc("a colour", "blue-green");
        case CMC::BLUE_PURPLE: return trc("a colour", "blue-purple");
        case CMC::RED_PURPLE: return trc("a colour", "red-purple");
        case CMC::CYAN: return trc("a colour", "cyan");
        case CMC::MAGENTA: return trc("a colour", "magenta");
        default: return c < CMC::COLOUR_COUNT ? CMC::SWATCHES[c].name : "";
    }
}
static_assert(CMC::COLOUR_COUNT == 29, "a new colour wants a line in colourName()");
}

const char* ColorMixGame::title() const {
    return colorMixAppMetadata().screenTitle != nullptr
        ? colorMixAppMetadata().screenTitle
        : colorMixAppMetadata().title;
}

/* A new visit, or New game from the Carry on card: the score starts over,
 * the level does not. */
void ColorMixGame::begin(AppContext& host) {
    score_ = 0;
    attempts_ = 0;
    streak_ = 0;
    bestStreak_ = static_cast<uint16_t>(host.getScore(colorMixAppMetadata().score->bestKey, 0));
    ladder_.start(CMC::LEVEL_COUNT, host.courseLevel());
    startLevel();
    announce_ = false;
    newQuestion();
    markDirty();
}

/* Worth coming back to once an answer has been given: the score line is the
 * whole of what this visit has built. */
Game::Keep ColorMixGame::keepsGame() const {
    return attempts_ > 0 ? Keep::Ask : Keep::No;
}

/* The answer stays shown for the rest of its time, so the player sees how
 * the last one went before the next question arrives. */
void ColorMixGame::resume(AppContext& host, uint32_t awayMs) {
    (void)host;
    movedOn(feedbackUntil_, awayMs);
}

Rect ColorMixGame::answerRect(uint8_t index, int16_t w, int16_t h) const {
    const Layout l = layoutFor(w, h);
    const int16_t col = index % 2;
    const int16_t row = index / 2;
    return Rect{static_cast<int16_t>(l.buttonX + col * l.colStep),
                static_cast<int16_t>(l.buttonTop + row * l.rowStep), l.buttonW, l.buttonH};
}

void ColorMixGame::startLevel() {
    deck_.reset(CMC::poolSize(ladder_.level()));
}

void ColorMixGame::newQuestion() {
    questionLevel_ = ladder_.level();
    item_ = deck_.next(esp_random());
    CMC::make(questionLevel_, item_, esp_random(), q_);
    banner_ = announce_;
    announce_ = false;
    selected_ = -1;
    answered_ = false;
    feedbackUntil_ = 0;
    drawnQuestion_ = false;
    drawnLine_ = 0xFF;
}

int8_t ColorMixGame::touchedAnswer(int16_t x, int16_t y, int16_t w, int16_t h) const {
    for (uint8_t i = 0; i < 4; ++i) {
        if (answerRect(i, w, h).contains(x, y, TOUCH_HIT_SLOP)) {
            return i;
        }
    }
    return -1;
}

void ColorMixGame::update(AppContext& host, const TouchPoint& touch) {
    if (answered_) {
        if (millis() >= feedbackUntil_) {
            newQuestion();
            markDirty();
        }
        return;
    }
    if (!touch.justPressed) {
        return;
    }
    const int8_t answer = touchedAnswer(touch.x, touch.y, host.display().width(),
                                        host.display().height());
    if (answer < 0) {
        return;
    }
    /* One try: the answer is shown either way. Four taps used to find any
     * answer, and a wrong tap said nothing about what the pair makes. */
    ++attempts_;
    selected_ = answer;
    answered_ = true;
    const bool right = answer == q_.correct;
    if (right) {
        ++score_;
        ++streak_;
        if (host.saveBestScore(colorMixAppMetadata().score->bestKey, streak_, false)) {
            bestStreak_ = streak_;
        }
    } else {
        streak_ = 0;
        /* Before the ladder moves: a step resets the deck. */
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
    feedbackUntil_ = millis() + (right ? RIGHT_HOLD_MS : WRONG_HOLD_MS);
    markDirty();
}

void ColorMixGame::renderStatic(AppContext& host) {
    Ui::Renderer& tft = host.display();
    Ui::clear(tft);
    host.drawTopBar(title());
    drawnHeader_ = false;
    drawnQuestion_ = false;
    drawnLine_ = 0xFF;
}

void ColorMixGame::renderDynamic(AppContext& host) {
    Ui::Renderer& tft = host.display();
    const int16_t w = tft.width(), h = tft.height();
    const Layout l = layoutFor(w, h);
    char buf[128];

    if (!drawnHeader_ || score_ != drawnScore_ || attempts_ != drawnAttempts_ ||
        questionLevel_ != drawnLevel_) {
        tft.fillRect(0, HEADER_Y, w, HEADER_H, Ui::bg());
        tft.setTextColor(Ui::text(), Ui::bg());
        tft.setTextDatum(TL_DATUM);
        snprintf(buf, sizeof(buf), tr("Level %u"), static_cast<unsigned>(questionLevel_));
        tft.drawString(buf, 10, 35, 2);
        tft.setTextDatum(TR_DATUM);
        snprintf(buf, sizeof(buf), tr("%u/%u  Best %u"), static_cast<unsigned>(score_),
                 static_cast<unsigned>(attempts_), static_cast<unsigned>(bestStreak_));
        tft.drawString(buf, static_cast<int16_t>(w - 8), 35, 2);
        tft.setTextDatum(TL_DATUM);
        drawnHeader_ = true;
        drawnScore_ = score_;
        drawnAttempts_ = attempts_;
        drawnLevel_ = questionLevel_;
        goal_.forget();
    }

    snprintf(buf, sizeof(buf), tr("%u/%u  Best %u"), static_cast<unsigned>(score_),
             static_cast<unsigned>(attempts_), static_cast<unsigned>(bestStreak_));
    goal_.beside(tft, ladder_, announce_, 10, questionLevel_, static_cast<int16_t>(w - 8), buf, 35);

    /* The line under the header: the question, or the new level's name over
     * its first question, or once answered what the pair makes. */
    const uint8_t line = answered_ ? 1 : 0;
    if (line != drawnLine_) {
        const bool right = selected_ == static_cast<int8_t>(q_.correct);
        uint16_t colour = Ui::text();
        const char* text = q_.prompt(Lang::tr);
        if (answered_) {
            colour = right ? Ui::success() : Ui::error();
            if (right) {
                text = tr("Correct!");
            } else {
                snprintf(buf, sizeof(buf), q_.backwards ? tr("It was %s") : tr("It makes %s"),
                         colourName(q_.answer));
                text = buf;
            }
        } else if (banner_) {
            CMC::levelLine(questionLevel_, buf, sizeof(buf), Lang::tr);
            text = buf;
            colour = YELLOW;
        }
        const Rect& lr = l.line;
        tft.fillRect(lr.x, lr.y, lr.w, lr.h, Ui::bg());
        tft.setTextColor(Ui::readOn(colour, Ui::bg()), Ui::bg());
        tft.setTextDatum(MC_DATUM);
        tft.drawString(text, lr.x + lr.w / 2, lr.y + lr.h / 2, 2);
        tft.setTextDatum(TL_DATUM);
        drawnLine_ = line;
    }

    /* The two swatches: forwards the two colours and a plus, backwards the
     * colour, "+ ? =" and what it made. And the four buttons, unringed. */
    if (!drawnQuestion_) {
        tft.fillRect(0, l.questionTop, w, l.questionH, Ui::bg());
        const uint8_t shown[2] = {q_.left, q_.right};
        const Rect swatch[2] = {l.leftSwatch, l.rightSwatch};
        tft.setTextDatum(MC_DATUM);
        for (uint8_t k = 0; k < 2; ++k) {
            const Rect& r = swatch[k];
            tft.fillRoundRect(r.x, r.y, r.w, r.h, 6, CMC::SWATCHES[shown[k]].fill);
            tft.drawRoundRect(r.x, r.y, r.w, r.h, 6, Ui::outline());
            tft.setTextColor(Ui::text(), Ui::bg());
            tft.drawString(colourName(shown[k]), r.x + r.w / 2, r.y + r.h + 12, 1);
        }
        tft.setTextColor(Ui::text(), Ui::bg());
        tft.drawString(q_.backwards ? "+ ? =" : "+", static_cast<int16_t>(w / 2),
                       l.leftSwatch.y + l.leftSwatch.h / 2, 4);

        const Rect first = answerRect(0, w, h);
        const Rect last = answerRect(3, w, h);
        tft.fillRect(first.x - RING, first.y - RING, last.x + last.w - first.x + 2 * RING,
                     last.y + last.h - first.y + 2 * RING, Ui::bg());
        for (uint8_t i = 0; i < 4; ++i) {
            const Rect r = answerRect(i, w, h);
            const uint16_t fill = CMC::SWATCHES[q_.options[i]].fill;
            tft.fillRoundRect(r.x, r.y, r.w, r.h, 6, fill);
            tft.drawRoundRect(r.x, r.y, r.w, r.h, 6, Ui::outline());
            tft.setTextColor(Ui::onFill(fill), fill);
            tft.drawString(colourName(q_.options[i]), r.x + r.w / 2, r.y + r.h / 2, 2);
        }
        tft.setTextDatum(TL_DATUM);
        drawnQuestion_ = true;
        drawnRings_ = false;
    }

    /* Answered: the buttons are their own colours, so the answer is marked
     * with a ring round it rather than a fill -- green round the right one,
     * red round the one tapped if that was not it. */
    if (answered_ && !drawnRings_) {
        for (uint8_t i = 0; i < 4; ++i) {
            const bool isRight = i == q_.correct;
            const bool isTapped = i == static_cast<uint8_t>(selected_);
            if (!isRight && !isTapped) continue;
            const Rect r = answerRect(i, w, h);
            const uint16_t colour = isRight ? Ui::success() : Ui::error();
            for (int16_t k = 2; k <= RING; ++k) {
                tft.drawRoundRect(r.x - k, r.y - k, r.w + 2 * k, r.h + 2 * k, 6 + k, colour);
            }
        }
        drawnRings_ = true;
    }
}
