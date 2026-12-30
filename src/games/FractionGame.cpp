// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#include "FractionGame.h"
#include "PieArt.h"
#include "engine/AppRegistry.h"
#include "ui/Lang.h"
#include "ui/Stops.h"

using Lang::tr;

namespace {
constexpr uint16_t BLUE = 0x24BD;
constexpr uint16_t GREEN = 0x05D1;
constexpr uint16_t RED = 0xE8E4;
constexpr uint16_t YELLOW = 0xFEC0;
namespace FC = FractionsCourse;

/* Two layouts, one per canvas (Game::playsInPortrait()). Landscape is the
 * one this screen always had, number for number. Portrait spends the turned
 * canvas's height on the pies: the pie to name is half as big again, the
 * four pies to choose from are each twice the size and sit in a two-by-two
 * of their own, the two pies to compare are a third bigger, and the answers
 * are taller. Every draw and every hit test asks layoutFor() with the canvas
 * it has now, so a device pivoted mid-question redraws the same question the
 * other way up. */
/* The line has rows of its own. It is Caption, a cell of 8 about lineY, and
 * Hindi's letters reach 4 rows above that cell and 5 below it; a tablet grows
 * all of it with the canvas. The row above it, the score and the way to the
 * next level, is written at y 51 in the same letters. So whatever is drawn
 * under the line starts at LINE_FOOT or lower (issue 436). */
constexpr int16_t CAPTION_H = Ui::Type::height(Ui::Type::Caption), TALL_ABOVE = Ui::Type::CAPTION_OVER,
                  TALL_BELOW = Ui::Type::CAPTION_UNDER;
constexpr int16_t LINE_TOP = 51 + CAPTION_H + TALL_BELOW;
constexpr int16_t LINE_Y = LINE_TOP + TALL_ABOVE + CAPTION_H / 2;
constexpr int16_t LINE_FOOT = LINE_Y + CAPTION_H / 2 + TALL_BELOW + 1;

struct Layout {
    int16_t lineY;                                       // the prompt line's centre
    int16_t pieY, pieR;                                  // Name the pie: the pie
    int16_t optX, optTop, optW, optH, optCol, optRow;    // the written answers
    int16_t labelY;                                      // Find the pie: the fraction
    int16_t pOptX, pOptTop, pOptW, pOptH, pOptCol, pOptRow;  // ... its four pies' boxes
    int16_t pOptR;
    int16_t cmpLeftX, cmpRightX, cmpPieY, cmpR;          // Compare: the two pies
    int16_t cmpLabelY, cmpTextY;                         // ... their names, or the bare fractions
    int16_t cmpBtnLeftX, cmpBtnRightX, cmpBtnY, cmpBtnW, cmpBtnH;
    int16_t panelX, panelY, panelW, panelH;              // Written: the question panel
    uint8_t buttonFont;                                  // the answers' and Left/Right's
};

/* Portrait's pies to choose from sit in square boxes centred on each quarter
 * of the width, and the two to compare are centred over Left and Right. */
constexpr Layout layoutFor(int16_t w, int16_t h) {
    return h > w
        ? Layout{LINE_Y,
                 144, 56,
                 12, 214, static_cast<int16_t>((w - 36) / 2), 44,
                 static_cast<int16_t>((w - 36) / 2 + 12), 52,
                 LINE_FOOT + 2,
                 static_cast<int16_t>(w / 4 - 42), 124, 84, 84, static_cast<int16_t>(w / 2), 96,
                 38,
                 static_cast<int16_t>(w / 4 + 4), static_cast<int16_t>(w - w / 4 - 4), 148, 50,
                 216, 148,
                 static_cast<int16_t>(w / 4 + 4 - 50), static_cast<int16_t>(w - w / 4 - 4 - 50),
                 244, 100, 52,
                 12, 100, static_cast<int16_t>(w - 24), 84,
                 4}
        : Layout{LINE_Y,
                 126, 38,
                 18, 172, 132, 30, 152, 34,
                 LINE_FOOT + 1,
                 34, 120, 100, 42, 152, 48,
                 17,
                 92, 228, 126, 38,
                 176, 130,
                 34, 182, 188, 104, 34,
                 40, 94, 240, 56,
                 2};
}

/* How far a pie's drawn box stands out from its place, each way. */
constexpr int16_t PIE_BOX = 2;
constexpr Layout LAND = layoutFor(GAME_CANVAS_WIDTH, GAME_CANVAS_HEIGHT);
constexpr Layout PORT = layoutFor(GAME_CANVAS_HEIGHT, GAME_CANVAS_WIDTH);
/* The top of everything drawn under the line: the pies with their rims, the
 * fraction's box and the question's panel. */
constexpr bool lineIsClear(const Layout& l) {
    return l.lineY - CAPTION_H / 2 - TALL_ABOVE >= LINE_TOP && l.pieY - l.pieR - 3 >= LINE_FOOT &&
           l.labelY >= LINE_FOOT && l.cmpPieY - l.cmpR - 3 >= LINE_FOOT && l.panelY >= LINE_FOOT;
}
static_assert(lineIsClear(LAND) && lineIsClear(PORT),
              "the line would run under the pie, the fraction's box or the question");
static_assert(LAND.pieY + LAND.pieR + 3 < LAND.optTop && LAND.panelY + LAND.panelH < LAND.optTop &&
                  LAND.pOptTop + LAND.pOptRow + LAND.pOptH + PIE_BOX <= GAME_CANVAS_HEIGHT &&
                  LAND.cmpPieY + LAND.cmpR + 3 <= LAND.cmpLabelY - 8 && LAND.cmpLabelY + 8 < LAND.cmpBtnY &&
                  LAND.cmpBtnY + LAND.cmpBtnH + Ui::BUTTON_SHADOW_DY <= GAME_CANVAS_HEIGHT,
              "lying down, the question is stacked over its answers or leaves the canvas");
/* Nothing off either canvas, nothing stacked over its neighbour, and every
 * pie inside the box it is drawn in. Portrait's numbers are the ones being
 * designed; landscape's are the ones the screen always had. */
static_assert(PORT.optTop + PORT.optRow + PORT.optH + Ui::BUTTON_SHADOW_DY <= GAME_CANVAS_WIDTH &&
                  LAND.optTop + LAND.optRow + LAND.optH + Ui::BUTTON_SHADOW_DY <= GAME_CANVAS_HEIGHT,
              "the written answers would leave the canvas");
static_assert(PORT.pieY + PORT.pieR + 3 < PORT.optTop, "the portrait pie would reach the answers");
static_assert(PORT.pOptTop + PORT.pOptRow + PORT.pOptH + 4 <= GAME_CANVAS_WIDTH,
              "the portrait pies to choose from would leave the canvas");
static_assert(2 * (PORT.pOptR + 3) <= PORT.pOptW && 2 * (PORT.pOptR + 3) <= PORT.pOptH &&
                  2 * (LAND.pOptR + 3) <= LAND.pOptH,
              "a pie to choose from is bigger than its box");
static_assert(PORT.pOptX - PIE_BOX >= 0 &&
                  PORT.pOptX + PORT.pOptCol + PORT.pOptW + PIE_BOX <= GAME_CANVAS_HEIGHT,
              "the portrait pies' boxes would leave the canvas");
static_assert(LAND.pOptRow >= LAND.pOptH + 2 * PIE_BOX && PORT.pOptRow >= PORT.pOptH + 2 * PIE_BOX &&
                  LAND.labelY + 30 < LAND.pOptTop - PIE_BOX,
              "the pies' boxes would touch each other or the fraction");
static_assert(PORT.labelY + 30 < PORT.pOptTop - 4, "the fraction would touch the pies");
static_assert(PORT.cmpLeftX + PORT.cmpR + 3 < PORT.cmpRightX - PORT.cmpR - 3 &&
                  PORT.cmpLeftX - PORT.cmpR - 3 >= 0 &&
                  PORT.cmpRightX + PORT.cmpR + 3 <= GAME_CANVAS_HEIGHT,
              "the portrait pies to compare would touch, or leave the canvas");
static_assert(PORT.cmpPieY + PORT.cmpR + 3 < PORT.cmpLabelY - 8 && PORT.cmpLabelY + 8 < PORT.cmpBtnY,
              "the portrait comparison is stacked over itself");
static_assert(PORT.cmpBtnY + PORT.cmpBtnH + Ui::BUTTON_SHADOW_DY <= GAME_CANVAS_WIDTH,
              "the portrait Left and Right would leave the canvas");
static_assert(PORT.panelY + PORT.panelH < PORT.optTop,
              "the portrait question panel would reach the answers");
/* The prompt line is font 1, 6px a character. FractionsCourse's test holds
 * every prompt to 40 characters; the longest real one, "Pick the same amount,
 * cut smaller", is 33, as is the longest level line and the longest answer
 * line ("It is 1 11/12 - tap for the next"): 198px of the 240 the portrait
 * canvas has. A written answer is held to 7 characters, at most 56px of
 * font 2. */
static_assert(33 * 6 <= GAME_CANVAS_HEIGHT - 16, "the longest line does not fit the portrait canvas");
static_assert(7 * 8 <= PORT.optW - 12 && 7 * 8 <= LAND.optW - 12,
              "a written answer would not fit its button");
/* Portrait's taller answers carry font 4. Its widest answer is five figures,
 * a space and a slash -- "11 3/12" -- 83px; "Right" is 60. */
static_assert(5 * 14 + 5 + 8 <= PORT.optW - 12 && 60 <= PORT.cmpBtnW - 12,
              "a portrait answer would not fit its button at font 4");

}

const char* FractionGame::title() const {
    return fractionAppMetadata().screenTitle != nullptr
        ? fractionAppMetadata().screenTitle
        : fractionAppMetadata().title;
}

/* A new visit, or New game from the Carry on card: the tally starts over,
 * the level does not. It used to be the visit's score, and so did the kind of
 * question, so every visit began with halves in the same order. */
void FractionGame::begin(AppContext& host) {
    score_ = 0;
    rounds_ = 0;
    streak_ = 0;
    bestStreak_ = static_cast<uint16_t>(host.getScore(fractionAppMetadata().score->bestKey, 0));
    ladder_.start(FC::LEVEL_COUNT, host.courseLevel());
    startLevel();
    announce_ = false;
    newRound();
    markDirty();
}

/* One answered question is worth coming back to. Nothing here runs on a
 * clock, so there is no resume() to write. */
Game::Keep FractionGame::keepsGame() const {
    return rounds_ > 0 ? Keep::Ask : Keep::No;
}

void FractionGame::startLevel() {
    deck_.reset(FC::poolSize(ladder_.level()));
    recent_.reset();
}

void FractionGame::newRound() {
    const uint8_t level = ladder_.level();
    if (FC::numbered(level)) {
        item_ = deck_.next(esp_random());
        FC::make(level, item_, esp_random(), q_);
    } else {
        for (uint8_t tries = 0; tries < 20; ++tries) {
            FC::makeDrawn(level, esp_random(), q_);
            if (!recent_.recentlyUsed(FC::token(q_))) break;
        }
        recent_.remember(FC::token(q_));
    }
    banner_ = announce_;
    announce_ = false;
    selected_ = -1;
    roundComplete_ = false;
}

Rect FractionGame::optionRect(uint8_t index, int16_t w, int16_t h) const {
    const Layout l = layoutFor(w, h);
    const int16_t col = index % 2;
    const int16_t row = index / 2;
    return Rect{static_cast<int16_t>(l.optX + col * l.optCol),
                static_cast<int16_t>(l.optTop + row * l.optRow), l.optW, l.optH};
}

Rect FractionGame::pieOptionRect(uint8_t index, int16_t w, int16_t h) const {
    const Layout l = layoutFor(w, h);
    const int16_t col = index % 2;
    const int16_t row = index / 2;
    return Rect{static_cast<int16_t>(l.pOptX + col * l.pOptCol),
                static_cast<int16_t>(l.pOptTop + row * l.pOptRow), l.pOptW, l.pOptH};
}

Rect FractionGame::compareRect(uint8_t index, int16_t w, int16_t h) const {
    const Layout l = layoutFor(w, h);
    return Rect{index == 0 ? l.cmpBtnLeftX : l.cmpBtnRightX, l.cmpBtnY, l.cmpBtnW, l.cmpBtnH};
}

void FractionGame::update(AppContext& host, const TouchPoint& touch) {
    if (!touch.justPressed) {
        return;
    }
    if (roundComplete_) {
        newRound();
        markDirty();
        return;
    }
    const bool compare = q_.mode == FC::Mode::Compare;
    const uint8_t buttons = compare ? 2 : 4;
    Ui::Renderer& tft = host.display();
    const int16_t w = tft.width(), h = tft.height();
    for (uint8_t i = 0; i < buttons; ++i) {
        const Rect r = compare ? compareRect(i, w, h)
                               : (q_.mode == FC::Mode::FindThePie ? pieOptionRect(i, w, h)
                                                                   : optionRect(i, w, h));
        if (!r.contains(touch.x, touch.y, TOUCH_HIT_SLOP)) continue;
        /* One try: the right answer is shown either way. Tapping all four
         * used to score, and climb. */
        selected_ = static_cast<int8_t>(i);
        roundComplete_ = true;
        ++rounds_;
        const bool right = i == q_.correct;
        if (right) {
            ++score_;
            ++streak_;
            if (host.saveBestScore(fractionAppMetadata().score->bestKey, streak_, false)) {
                bestStreak_ = streak_;
            }
        } else {
            streak_ = 0;
            if (FC::numbered(q_.level)) deck_.missed(item_);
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
        markDirty();
        return;
    }
}

void FractionGame::drawPie(Ui::Renderer& tft, int16_t cx, int16_t cy, int16_t radius, const Frac& fraction, bool selected) const {
    PieArt::pie(tft, cx, cy, radius, fraction.n, fraction.d, selected ? Ui::warning() : Ui::surface());
}

void FractionGame::drawTextOptions(Ui::Renderer& tft) const {
    char label[12];
    for (uint8_t i = 0; i < 4; ++i) {
        uint16_t fill = BLUE;
        uint16_t text = TFT_WHITE;
        if (roundComplete_ && i == q_.correct) {
            fill = GREEN;
            text = TFT_BLACK;
        } else if (roundComplete_ && i == selected_) {
            fill = RED;
            text = TFT_BLACK;
        }
        FC::text(q_.options[i], label, sizeof(label));
        Ui::drawButton(tft, optionRect(i, tft.width(), tft.height()), label, fill, Ui::outline(), text,
                       false, layoutFor(tft.width(), tft.height()).buttonFont);
    }
}

void FractionGame::drawPieOptions(Ui::Renderer& tft) const {
    const int16_t w = tft.width(), h = tft.height();
    const Layout l = layoutFor(w, h);
    char label[12];
    FC::text(q_.a, label, sizeof(label));
    const int16_t labelX = static_cast<int16_t>(w / 2 - 64);
    tft.fillRoundRect(labelX, l.labelY, 128, 30, 6, Ui::panel());
    tft.drawRoundRect(labelX, l.labelY, 128, 30, 6, Ui::outline());
    tft.setTextColor(Ui::text(), Ui::panel());
    tft.setTextDatum(MC_DATUM);
    tft.drawString(label, static_cast<int16_t>(w / 2), static_cast<int16_t>(l.labelY + 15), 4);
    /* The fraction asked for is drawn as the pies' boxes are, and is nothing
     * to press: without this it was the d-pad's first stop. */
    Ui::setBoardStops(Rect{labelX, l.labelY, 128, 30}, false);
    for (uint8_t i = 0; i < 4; ++i) {
        const Rect r = pieOptionRect(i, w, h);
        /* Every pie stands in a box of its own, a fill and an outline of one
         * rectangle: that is what the d-pad's selector stops on. Bare circles
         * left a player with a remote nothing to answer with. */
        const bool wrong = roundComplete_ && i == selected_ && i != q_.correct;
        const Rect box{static_cast<int16_t>(r.x - PIE_BOX), static_cast<int16_t>(r.y - PIE_BOX),
                       static_cast<int16_t>(r.w + 2 * PIE_BOX), static_cast<int16_t>(r.h + 2 * PIE_BOX)};
        tft.fillRoundRect(box.x, box.y, box.w, box.h, 6, wrong ? RED : Ui::panel());
        tft.drawRoundRect(box.x, box.y, box.w, box.h, 6, Ui::outline());
        drawPie(tft, r.x + r.w / 2, r.y + r.h / 2, l.pOptR, q_.options[i], roundComplete_ && i == q_.correct);
    }
}

/* Two fractions, each with its pie -- or on Compare without pies, the
 * fractions alone in large type until answered, and then the pies, as the
 * explanation. */
void FractionGame::drawCompare(Ui::Renderer& tft) const {
    char left[12];
    char right[12];
    FC::text(q_.a, left, sizeof(left));
    FC::text(q_.b, right, sizeof(right));
    const int16_t w = tft.width(), h = tft.height();
    const Layout l = layoutFor(w, h);
    const bool pies = !q_.hidePies || roundComplete_;
    tft.setTextDatum(MC_DATUM);
    if (pies) {
        drawPie(tft, l.cmpLeftX, l.cmpPieY, l.cmpR, q_.a, roundComplete_ && q_.correct == 0);
        drawPie(tft, l.cmpRightX, l.cmpPieY, l.cmpR, q_.b, roundComplete_ && q_.correct == 1);
        tft.setTextColor(Ui::muted(), Ui::bg());
        tft.drawString(left, l.cmpLeftX, l.cmpLabelY, 2);
        tft.drawString(right, l.cmpRightX, l.cmpLabelY, 2);
    } else {
        tft.setTextColor(Ui::text(), Ui::bg());
        tft.drawString(left, l.cmpLeftX, l.cmpTextY, 4);
        tft.drawString(right, l.cmpRightX, l.cmpTextY, 4);
    }
    for (uint8_t i = 0; i < 2; ++i) {
        uint16_t fill = BLUE;
        uint16_t text = TFT_WHITE;
        if (roundComplete_ && i == q_.correct) {
            fill = GREEN;
            text = TFT_BLACK;
        } else if (roundComplete_ && i == selected_) {
            fill = RED;
            text = TFT_BLACK;
        }
        Ui::drawButton(tft, compareRect(i, w, h),
                       i == 0 ? Lang::trc("a side", "Left") : Lang::trc("a side", "Right"), fill, Ui::outline(),
                       text, false, l.buttonFont);
    }
}

/* A question written out -- "3/4 of 12", "3/8 + 2/8", "7/4 = ?" -- and four
 * written answers. */
void FractionGame::drawWritten(Ui::Renderer& tft) const {
    const int16_t w = tft.width();
    const Layout l = layoutFor(w, tft.height());
    char line[72];
    FC::questionText(q_, line, sizeof(line), Lang::tr);
    tft.fillRoundRect(l.panelX, l.panelY, l.panelW, l.panelH, 8, Ui::panel());
    tft.drawRoundRect(l.panelX, l.panelY, l.panelW, l.panelH, 8, Ui::outline());
    tft.setTextColor(Ui::text(), Ui::panel());
    tft.setTextDatum(MC_DATUM);
    const uint8_t font = tft.textWidth(line, 4) <= l.panelW - 20 ? 4 : 2;
    tft.drawString(line, static_cast<int16_t>(w / 2), static_cast<int16_t>(l.panelY + l.panelH / 2), font);
    if (q_.op >= 3) {
        tft.setTextColor(Ui::muted(), Ui::panel());
        tft.drawString(q_.op == 3 ? tr("as a mixed number") : tr("as a fraction"), static_cast<int16_t>(w / 2),
                       static_cast<int16_t>(l.panelY + l.panelH - 8), Ui::Type::Caption);
    }
    drawTextOptions(tft);
}

void FractionGame::renderStatic(AppContext& host) {
    Ui::Renderer& tft = host.display();
    Ui::clear(tft);
    host.drawTopBar(title());
}

void FractionGame::renderDynamic(AppContext& host) {
    Ui::Renderer& tft = host.display();
    const int16_t w = tft.width(), h = tft.height();
    const Layout l = layoutFor(w, h);
    /* The whole body on every change, as before: an answer recolours the
     * buttons and rewrites the line, and a new question changes the rest. */
    tft.fillRect(0, TOP_BAR_HEIGHT, w, static_cast<int16_t>(h - TOP_BAR_HEIGHT), Ui::bg());

    char buf[3 * (FC::LEVEL_LINE_MAX + 14)];
    tft.setTextColor(Ui::text(), Ui::bg());
    tft.setTextDatum(TL_DATUM);
    snprintf(buf, sizeof(buf), tr("Level %u"), static_cast<unsigned>(q_.level));
    tft.drawString(buf, 8, 35, 2);
    snprintf(buf, sizeof(buf), tr("Score %u"), static_cast<unsigned>(score_));
    tft.drawString(buf, 8, 51, 1);
    tft.setTextDatum(TR_DATUM);
    snprintf(buf, sizeof(buf), tr("Streak %u"), static_cast<unsigned>(streak_));
    tft.drawString(buf, static_cast<int16_t>(w - 8), 35, 2);
    snprintf(buf, sizeof(buf), tr("Best %u"), static_cast<unsigned>(bestStreak_));
    tft.drawString(buf, static_cast<int16_t>(w - 8), 51, 1);
    const int16_t bestW = static_cast<int16_t>(tft.textWidth(buf, Ui::Type::Caption));
    snprintf(buf, sizeof(buf), tr("Score %u"), static_cast<unsigned>(score_));
    const int16_t scoreW = static_cast<int16_t>(tft.textWidth(buf, Ui::Type::Caption));
    tft.setTextDatum(TL_DATUM);
    /* The way to the next level: the dots between the two above, and in
     * words between the two below while they have the room. */
    snprintf(buf, sizeof(buf), tr("Streak %u"), static_cast<unsigned>(streak_));
    goal_.forget();
    goal_.beside(tft, ladder_, announce_, 8, q_.level, static_cast<int16_t>(w - 8), buf, 35);
    if (!roundComplete_) {
        LevelGoal::line(tft, ladder_, Rect{static_cast<int16_t>(8 + scoreW + 8), 50,
                                             static_cast<int16_t>(w - 32 - scoreW - bestW), 10},
                        Ui::Type::Caption);
    }

    /* The line: what to do, a new level's name, or how the answer went --
     * where a panel used to be drawn over the answer it confirmed. */
    uint16_t colour = Ui::muted();
    const char* line = FC::prompt(q_, Lang::tr);
    if (roundComplete_) {
        const bool right = selected_ == static_cast<int8_t>(q_.correct);
        colour = right ? GREEN : RED;
        if (right) {
            line = tr("Correct - tap for the next");
        } else {
            char answer[12];
            FC::text(q_.answer, answer, sizeof(answer));
            snprintf(buf, sizeof(buf), tr("It is %s - tap for the next"), answer);
            line = buf;
        }
    } else if (banner_) {
        FC::levelLine(q_.level, buf, sizeof(buf), Lang::tr);
        line = buf;
        colour = YELLOW;
    }
    tft.setTextColor(Ui::readOn(colour, Ui::bg()), Ui::bg());
    tft.setTextDatum(MC_DATUM);
    /* English fits by the static_assert above; a translation may not. */
    char fit[sizeof(buf)];
    Ui::fitInto(tft, line, fit, sizeof(fit), static_cast<int16_t>(w - 16), Ui::Type::Caption);
    tft.drawString(fit, static_cast<int16_t>(w / 2), l.lineY, Ui::Type::Caption);

    Ui::clearBoardStops();
    switch (q_.mode) {
        case FC::Mode::NameThePie:
            drawPie(tft, static_cast<int16_t>(w / 2), l.pieY, l.pieR, q_.a);
            drawTextOptions(tft);
            break;
        case FC::Mode::FindThePie:
            drawPieOptions(tft);
            break;
        case FC::Mode::Compare:
            drawCompare(tft);
            break;
        case FC::Mode::Written:
        default:
            drawWritten(tft);
            break;
    }
    tft.setTextDatum(TL_DATUM);
}
