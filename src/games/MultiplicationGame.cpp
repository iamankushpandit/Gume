// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#include "MultiplicationGame.h"
#include "engine/AppRegistry.h"
#include "ui/Lang.h"

#include <esp_system.h>   // esp_random(), for dealing and for the options

using Lang::tr;

namespace MC = MultiplicationCourse;

namespace {
constexpr uint16_t BLUE = 0x24BD;
constexpr uint16_t GREEN = 0x05D1;
constexpr uint16_t RED = 0xE8E4;
constexpr uint16_t YELLOW = 0xFEC0;

constexpr int16_t HEADER_Y = 33;
constexpr int16_t HEADER_H = 36;

/* Two layouts, one per canvas (Game::playsInPortrait()): landscape is the one
 * this screen always had, number for number, and portrait stacks the same
 * pieces on the turned canvas -- the counters, a taller full-width question
 * panel, the prompt, and the answers as a taller two-by-two -- the shape
 * MathGame has. Every draw and every hit test asks layoutFor() with the
 * canvas it has now, so a device pivoted mid-question redraws the same
 * question the other way up. */
struct Layout {
    int16_t panelX, panelY, panelW, panelH;   // the question panel
    int16_t opX;                              // where the operator stands
    int16_t buttonX, buttonTop;               // the first answer's corner
    int16_t buttonW, buttonH;
    int16_t colStep, rowStep;                 // to the next answer across, and down
    int16_t promptX, promptW;                 // the line between panel and buttons
    int16_t leftW, rightW;                    // the two halves of the counters
    constexpr int16_t promptY() const { return static_cast<int16_t>(panelY + panelH + 1); }
    constexpr int16_t promptH() const { return static_cast<int16_t>(buttonTop - promptY() - 1); }
    constexpr int16_t leftRoom() const {
        return static_cast<int16_t>(opX - MC::Screen::OP_GAP - (panelX + MC::Screen::PANEL_PAD));
    }
    constexpr int16_t rightRoom() const {
        return static_cast<int16_t>(panelX + panelW - MC::Screen::PANEL_PAD - (opX + MC::Screen::OP_GAP));
    }
};

/* Portrait's operator stands as far left of the middle as landscape's does
 * (142 on 320), so "7 x 8 = ?" is centred on both. */
constexpr Layout layoutFor(int16_t w, int16_t h) {
    return h > w
        ? Layout{12, 70, static_cast<int16_t>(w - 24), 80,
                 static_cast<int16_t>(w / 2 - 18),
                 12, 178, static_cast<int16_t>((w - 24 - 12) / 2), 60,
                 static_cast<int16_t>((w - 24 - 12) / 2 + 12), 68,
                 12, static_cast<int16_t>(w - 24),
                 static_cast<int16_t>(w / 2 - 10), static_cast<int16_t>(w / 2 - 10)}
        : Layout{26, 70, 268, 56,
                 142,
                 18, 144, 132, 38,
                 152, 46,
                 20, static_cast<int16_t>(w - 40),
                 150, 160};
}

/* The vertical stack is derived, not typed in twice -- the same fix MathGame
 * records -- and held here for both canvases. The panel used to be drawn on
 * rows 76..129 and the prompt strip cleared from row 125, after it, so the
 * bottom five rows of the panel and its rounded border were erased on every
 * paint and every answer.
 *
 * And the room each layout gives the text, against the budgets the course's
 * host test measures every question against (MC::Screen). */
constexpr Layout LAND = layoutFor(GAME_CANVAS_WIDTH, GAME_CANVAS_HEIGHT);
constexpr Layout PORT = layoutFor(GAME_CANVAS_HEIGHT, GAME_CANVAS_WIDTH);
static_assert(HEADER_Y + HEADER_H <= LAND.panelY && HEADER_Y + HEADER_H <= PORT.panelY,
              "the header clear would erase the panel's top");
static_assert(LAND.promptH() >= 16 && PORT.promptH() >= 16,
              "the prompt strip is too short for a font 2 line");
static_assert(LAND.leftRoom() >= MC::Screen::LEFT_MAX_W && PORT.leftRoom() >= MC::Screen::LEFT_MAX_W,
              "left of the operator is narrower than the course allows for");
static_assert(LAND.rightRoom() >= MC::Screen::RIGHT_MAX_W && PORT.rightRoom() >= MC::Screen::RIGHT_MAX_W,
              "right of the operator is narrower than the course allows for");
static_assert(LAND.buttonW >= MC::Screen::BUTTON_W && PORT.buttonW >= MC::Screen::BUTTON_W,
              "an answer button is narrower than the course allows for");
static_assert(LAND.promptW >= MC::Screen::PROMPT_W && PORT.promptW >= MC::Screen::PROMPT_W,
              "the prompt strip is narrower than the course allows for");
static_assert(LAND.buttonTop + LAND.rowStep + LAND.buttonH + Ui::BUTTON_SHADOW_DY <= GAME_CANVAS_HEIGHT,
              "the landscape answers would leave the canvas");
static_assert(PORT.buttonTop + PORT.rowStep + PORT.buttonH + Ui::BUTTON_SHADOW_DY <= GAME_CANVAS_WIDTH,
              "the portrait answers would leave the canvas");

/* Font 4's figures are all 14px wide, its space 5 and its "=" 14. The host
 * test measures every real question with the whole width table; these say
 * the widest possible ones fit, beside the code that draws them. */
constexpr int16_t FONT4_FIGURE = 14;
constexpr int16_t FONT4_SPACE = 5;
constexpr int16_t FONT4_EQUALS = 14;
static_assert(MC::MAX_SHOWN <= 999, "the labels and the sides are sized for three figures");
static_assert(3 * FONT4_FIGURE <= MC::Screen::LEFT_MAX_W, "144 does not fit left of the sign");
static_assert(5 * FONT4_FIGURE + 2 * FONT4_SPACE + FONT4_EQUALS <= MC::Screen::RIGHT_MAX_W,
              "\"12 = 144\" does not fit right of the sign");
static_assert(3 * FONT4_FIGURE <= MC::Screen::BUTTON_W - 16, "three figures do not fit on a button");
/* How far apart the division sign's three bars are drawn. The whole sign must
 * stay inside the gap the two sides leave it. */
constexpr int16_t DIVIDE_BAR_STEP = 3;
constexpr int16_t FONT4_MINUS = 8;           // font 4's advance for '-'
static_assert(2 * DIVIDE_BAR_STEP + FONT4_MINUS < 2 * MC::Screen::OP_GAP,
              "the division sign would run into the numbers either side");

/* The course checks every pool against MAX_POOL; this ties that to the deck. */
static_assert(MC::MAX_POOL <= Course::QuestionDeck::MAX_ITEMS,
              "the course numbers more questions than the deck can deal");

}

const char* MultiplicationGame::title() const {
    return multiplicationAppMetadata().screenTitle != nullptr
        ? multiplicationAppMetadata().screenTitle
        : multiplicationAppMetadata().title;
}

/* A new visit, or New game from the Carry on card: the score and the streak
 * start over, the level does not. It is the player's, kept by the runtime,
 * and it used to be worked out of this visit's score -- so every visit began
 * with the twos, however well the player knew their nines. */
void MultiplicationGame::begin(AppContext& host) {
    score_ = 0;
    streak_ = 0;
    bestStreak_ = static_cast<uint16_t>(host.getScore(multiplicationAppMetadata().score->bestKey, 0));
    ladder_.start(MC::LEVEL_COUNT, host.courseLevel());
    deck_.reset(MC::poolSize(ladder_.level()));
    announce_ = false;
    newQuestion();
    markDirty();
}

Game::Keep MultiplicationGame::keepsGame() const {
    return score_ > 0 ? Keep::Ask : Keep::No;
}

Rect MultiplicationGame::answerRect(uint8_t index, int16_t w, int16_t h) const {
    const Layout l = layoutFor(w, h);
    const int16_t col = index % 2;
    const int16_t row = index / 2;
    return Rect{static_cast<int16_t>(l.buttonX + col * l.colStep),
                static_cast<int16_t>(l.buttonTop + row * l.rowStep), l.buttonW, l.buttonH};
}

void MultiplicationGame::updateBest(AppContext& host) {
    if (streak_ > bestStreak_) {
        bestStreak_ = streak_;
        host.setScore(multiplicationAppMetadata().score->bestKey, bestStreak_);
    }
}

void MultiplicationGame::newQuestion() {
    selected_ = -1;
    answered_ = false;
    questionLevel_ = ladder_.level();
    /* Every level is small enough to number, so the deck deals all of it
     * before anything comes back; nothing here needs RecentQuestions. */
    item_ = deck_.next(esp_random());
    question_ = MC::makeQuestion(questionLevel_, item_, esp_random());
    banner_ = announce_;
    announce_ = false;
    /* Everything a new question changes, together. The buttons are not
     * optional: the loop below repaints one only when its state changed, and
     * the two that were never highlighted go 0 -> 0, so without this they keep
     * the previous question's numbers. The header carries the level and is
     * cheap. */
    drawnQuestion_ = false;
    drawnHeader_ = false;
    drawnPrompt_ = false;
    for (uint8_t i = 0; i < 4; ++i) {
        drawnButton_[i] = 0xFF;
    }
}

void MultiplicationGame::update(AppContext& host, const TouchPoint& touch) {
    if (!touch.justPressed) {
        return;
    }

    if (answered_) {
        newQuestion();
        /* A new question, four new options and the prompt back to its first
         * wording. All of it is content in fixed places, drawn over itself
         * opaquely -- nothing about the layout changes -- so this is
         * markDirty(). It used to wipe and repaint the whole panel, top bar
         * and battery read included, between every question. */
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
            updateBest(host);
        } else {
            streak_ = 0;
            /* Before the ladder moves: a step down resets the deck, and the
             * item number belongs to the level it was dealt from. */
            deck_.missed(item_);
        }
        /* One answer, one move. There is no second try on this screen, so
         * the first press is the only one the ladder ever hears about. */
        const Course::Ladder::Step step = ladder_.answer(right);
        if (step != Course::Ladder::Step::Stay) {
            host.setCourseLevel(ladder_.level());
            deck_.reset(MC::poolSize(ladder_.level()));
        }
        if (step == Course::Ladder::Step::Up) {
            /* The level flourish in place of the plain tick, and the colour
             * by hand, since playSound() does not pulse the LED. A step down
             * says nothing at all: the questions get easier, and that is the
             * whole of it. */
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

void MultiplicationGame::renderStatic(AppContext& host) {
    Ui::Renderer& tft = host.display();
    Ui::clear(tft);
    host.drawTopBar(title());

    for (uint8_t i = 0; i < 4; ++i) {
        drawnButton_[i] = 0xFF;
    }
    drawnScore_ = 0xFFFF;
    drawnStreak_ = 0xFFFF;
    drawnLevel_ = 0;
    drawnPrompt_ = false;
    drawnHeader_ = false;
    drawnQuestion_ = false;
}

/* The equation, hung off a fixed operator (see MC::Screen). Font 4 has no
 * division sign, but it has a colon and a minus, and the minus already sits
 * between the colon's two dots: drawn one over the other, without a
 * background so the second does not wipe the first, they are one. */
void MultiplicationGame::drawEquation(Ui::Renderer& tft) const {
    char left[MC::LEFT_SIZE];
    char right[MC::RIGHT_SIZE];
    question_.sides(left, sizeof(left), right, sizeof(right));
    const Layout l = layoutFor(tft.width(), tft.height());
    const int16_t cy = static_cast<int16_t>(l.panelY + l.panelH / 2);

    tft.fillRoundRect(l.panelX, l.panelY, l.panelW, l.panelH, 8, Ui::panel());
    tft.drawRoundRect(l.panelX, l.panelY, l.panelW, l.panelH, 8, Ui::outline());
    tft.setTextColor(Ui::text(), Ui::panel());
    tft.setTextDatum(MR_DATUM);
    tft.drawString(left, static_cast<int16_t>(l.opX - MC::Screen::OP_GAP), cy, 4);
    tft.setTextDatum(ML_DATUM);
    tft.drawString(right, static_cast<int16_t>(l.opX + MC::Screen::OP_GAP), cy, 4);
    tft.setTextDatum(MC_DATUM);
    if (question_.op == MC::Op::Times) {
        tft.drawString("x", l.opX, cy, 4);
    } else {
        /* The bar three times, a few pixels apart: font 4's minus alone is
         * barely wider than the colon's dots, and on the panel the sign
         * read as a colon with a smudge in it. */
        tft.setTextColor(Ui::text());
        tft.drawString(":", l.opX, cy, 4);
        for (int16_t dx = -DIVIDE_BAR_STEP; dx <= DIVIDE_BAR_STEP; dx += DIVIDE_BAR_STEP) {
            tft.drawString("-", static_cast<int16_t>(l.opX + dx), cy, 4);
        }
    }
    tft.setTextDatum(TL_DATUM);
}

void MultiplicationGame::renderDynamic(AppContext& host) {
    Ui::Renderer& tft = host.display();
    const int16_t w = tft.width(), h = tft.height();
    const Layout l = layoutFor(w, h);

    /* The question. Gated because it changes only with a new question, but
     * dynamic rather than static because a new question must not cost a full
     * repaint. The panel is filled opaquely before the text goes down, so a
     * shorter question cannot leave a tail. */
    if (!drawnQuestion_) {
        drawEquation(tft);
        drawnQuestion_ = true;
    }

    /* Score and Streak move on an answer, and Streak resets to zero; the
     * level moves with the question after a climb. The right-hand pair is
     * TR_DATUM, so a shrinking string leaves its stale characters at the
     * LEFT end -- that rect is measured leftward from the margin rather than
     * sized around where the text starts. */
    if (!drawnHeader_ || score_ != drawnScore_ || streak_ != drawnStreak_ ||
        questionLevel_ != drawnLevel_) {
        tft.fillRect(10, HEADER_Y, l.leftW, HEADER_H, Ui::bg());
        tft.fillRect(static_cast<int16_t>(w - 10 - l.rightW), HEADER_Y, l.rightW, HEADER_H, Ui::bg());
        char buf[84];
        tft.setTextColor(Ui::text(), Ui::bg());
        tft.setTextDatum(TL_DATUM);
        snprintf(buf, sizeof(buf), tr("Level %u"), static_cast<unsigned>(questionLevel_));
        tft.drawString(buf, 10, 35, 2);
        snprintf(buf, sizeof(buf), tr("Score %u"), static_cast<unsigned>(score_));
        tft.drawString(buf, 10, 52, 1);
        tft.setTextDatum(TR_DATUM);
        snprintf(buf, sizeof(buf), tr("Streak %u"), static_cast<unsigned>(streak_));
        tft.drawString(buf, static_cast<int16_t>(w - 10), 35, 2);
        if (bestStreak_ > 0) {
            snprintf(buf, sizeof(buf), tr("Best %u"), static_cast<unsigned>(bestStreak_));
        } else {
            snprintf(buf, sizeof(buf), "%s", tr("Best --"));
        }
        tft.drawString(buf, static_cast<int16_t>(w - 10), 52, 1);
        tft.setTextDatum(TL_DATUM);
        drawnScore_ = score_;
        drawnStreak_ = streak_;
        drawnLevel_ = questionLevel_;
        drawnHeader_ = true;
        goal_.forget();
    }

    /* The dots move with every answer: a miss with no streak to lose changes
     * nothing else up here. */
    {
        char streak[48];
        snprintf(streak, sizeof(streak), tr("Streak %u"), static_cast<unsigned>(streak_));
        goal_.beside(tft, ladder_, announce_, 10, questionLevel_, static_cast<int16_t>(w - 10), streak, 35);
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
        char label[12];
        snprintf(label, sizeof(label), "%u", static_cast<unsigned>(question_.options[i]));
        Ui::drawButton(tft, answerRect(i, w, h), label, fill, TFT_DARKGREY, text, false, 4);
        drawnButton_[i] = state;
    }

    /* The strip between the panel and the buttons, derived from both, so it
     * can reach neither. Before an answer it says what to tap -- or, on the
     * first question after a climb, which level this is now. */
    if (!drawnPrompt_ || answered_ != drawnAnswered_) {
        tft.fillRect(l.promptX, l.promptY(), l.promptW, l.promptH(), Ui::bg());
        const int16_t cy = static_cast<int16_t>(l.promptY() + l.promptH() / 2);
        tft.setTextDatum(MC_DATUM);
        if (answered_) {
            tft.setTextColor(Ui::readOn(selected_ == question_.correct ? GREEN : RED, Ui::bg()), Ui::bg());
            tft.drawString(selected_ == question_.correct ? tr("Correct - tap for next")
                                                          : tr("Green is correct - tap next"),
                           static_cast<int16_t>(w / 2), cy, 2);
        } else if (banner_) {
            char banner[MC::BANNER_SIZE];
            MC::levelBanner(banner, sizeof(banner), questionLevel_, Lang::tr);
            tft.setTextColor(Ui::readOn(YELLOW, Ui::bg()), Ui::bg());
            tft.drawString(banner, static_cast<int16_t>(w / 2), cy, 2);
        } else {
            tft.setTextColor(Ui::readOn(YELLOW, Ui::bg()), Ui::bg());
            /* How far the next level is, where the line would only say what
             * the buttons do; a missing number is still asked for in words. */
            char line[96];
            if (question_.hidden != 2 && question_.op != MC::Op::Divide) {
                snprintf(line, sizeof(line), "%s", tr(question_.prompt()));
            } else if (!LevelGoal::words(tft, ladder_, static_cast<int16_t>(w - 8), line, sizeof(line))) {
                snprintf(line, sizeof(line), "%s", tr(question_.prompt()));
            }
            tft.drawString(line, static_cast<int16_t>(w / 2), cy, Ui::Type::Text);
        }
        tft.setTextDatum(TL_DATUM);
        drawnAnswered_ = answered_;
        drawnPrompt_ = true;
    }
}
