// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#include "CountingGame.h"
#include <esp_system.h>   // esp_random(), for the deck and the arrangement
#include "engine/AppRegistry.h"
#include "games/PracticeGames.h"
#include "ui/Lang.h"

using CountingCourse::Picture;
using Lang::tr;

namespace {
constexpr uint16_t BLUE = 0x24BD;
constexpr uint16_t GREEN = 0x05D1;
constexpr uint16_t RED = 0xE8E4;
constexpr uint16_t DOT_COLORS[5] = {0xE8E4, 0x24BD, 0x05D1, 0xFEC0, 0xAA9F};

/* THE SCREEN, top to bottom. Written once per canvas, and every clear
 * rectangle below is derived from it: the strip under the panel used to be
 * typed in at y=168 while the panel ran to 174, so every answer erased the
 * panel's bottom edge and the bottom of the third row of objects with it.
 *
 * Two layouts, one per canvas (Game::playsInPortrait()). Landscape is the one
 * this screen always had, number for number. Portrait is the same pieces on
 * the turned canvas with what a small finger and a small eye need made
 * bigger: the answers a two-by-two of wide buttons, the panel taller, and the
 * objects larger -- the twenty becomes two ten-frames stacked, and pairs stand
 * five to a row, as the fives always have. Every draw and every hit test asks
 * layoutFor() with the canvas it has now, so a device pivoted mid-question
 * redraws the same question the other way up. */
constexpr int16_t PROMPT_Y = 32;
constexpr int16_t PROMPT_H = 26;            // font 4
constexpr int16_t STATS_Y = 61;            // clear of the tails of the question's y and j
constexpr int16_t STATS_H = 12;
constexpr int16_t GOAL_X = 6;               // the dots, left on the stats line
constexpr int16_t STATS_X = GOAL_X + LevelGoal::ROW_W + 8;
constexpr int16_t GAP = 2;
constexpr int16_t STRIP_H = 18;             // font 2, with a row either side
/* Room inside the panel's rounded border for anything drawn in it. */
constexpr int16_t INSET = 6;

struct Layout {
    int16_t panelX, panelY, panelW;
    int16_t buttonX, buttonY, buttonW, buttonH;
    int16_t colStep, rowStep;               // to the next answer across, and down
    uint8_t perRow;                         // answers a row
    int16_t lineX;                          // the stats line and the strip, inset
    /* Single dots: a row, a ten-frame and the scatter grid. */
    int16_t rowR, rowPitch;
    int16_t frameR, framePitch, framePitchY;
    int16_t scatterR, scatterPitch, scatterPitchY, scatterStagger;
    /* To twenty: rows of ten with a gap after the fifth, or each ten wrapped
     * as a five-by-two frame with a gap between the tens. */
    int16_t tenR, tenPitch, tenFiveGap, tenPitchY;
    uint8_t tenWrap;
    int16_t tenBlockGap;
    /* Rods: ten small dots in an outline, then the loose ones three to a row. */
    int16_t rodDotR, rodDotPitch, rodW, rodPitch;
    int16_t onesR, onesPitch, onesGap;
    /* Equal groups: pairs, and fives as dice faces, five a row. */
    int16_t pairW, pairH, pairPitch, pairDotR, pairDotDY, pairPitchY;
    uint8_t pairsARow;
    int16_t fiveBox, fivePitchX, fivePitchY, fiveDotR, fiveDotD;

    constexpr int16_t stripY() const { return static_cast<int16_t>(buttonY - GAP - STRIP_H); }
    constexpr int16_t panelH() const { return static_cast<int16_t>(stripY() - GAP - panelY); }
    constexpr int16_t cx() const { return static_cast<int16_t>(panelX + panelW / 2); }
    constexpr int16_t cy() const { return static_cast<int16_t>(panelY + panelH() / 2); }
    constexpr int16_t innerW() const { return static_cast<int16_t>(panelW - 2 * INSET); }
    constexpr int16_t innerH() const { return static_cast<int16_t>(panelH() - 2 * INSET); }
    constexpr int16_t rodH() const { return static_cast<int16_t>(10 * rodDotPitch + 4); }
};

constexpr Layout layoutFor(int16_t w, int16_t h) {
    return h > w
        ? Layout{12, 76, static_cast<int16_t>(w - 24),
                 12, 216, static_cast<int16_t>((w - 24 - 12) / 2), 44,
                 static_cast<int16_t>((w - 24 - 12) / 2 + 12), 52, 2,
                 10,
                 14, 43,
                 14, 40, 40,
                 11, 29, 38, 8,
                 11, 36, 0, 24, 5, 10,
                 4, 9, 12, 16,
                 6, 16, 16,
                 28, 46, 40, 8, 11, 54, 5,
                 36, 41, 44, 6, 10}
        : Layout{18, 76, 284,
                 15, 188, 62, 40,
                 76, 0, 4,
                 20,
                 10, 39,
                 10, 39, 30,
                 10, 39, 26, 8,
                 9, 24, 10, 26, 10, 0,
                 3, 7, 12, 16,
                 5, 14, 18,
                 20, 36, 26, 6, 9, 0, 10,
                 34, 44, 38, 5, 9};
}

/* Both layouts, held to the canvas and to the largest picture each must
 * hold. GAME_CANVAS_* appear here and nowhere else in this file. */
constexpr Layout LAND = layoutFor(GAME_CANVAS_WIDTH, GAME_CANVAS_HEIGHT);
constexpr Layout PORT = layoutFor(GAME_CANVAS_HEIGHT, GAME_CANVAS_WIDTH);

constexpr bool fits(const Layout& l, int16_t w, int16_t h) {
    namespace C = CountingCourse;
    const uint8_t answerRows = static_cast<uint8_t>((4 + l.perRow - 1) / l.perRow);
    const uint8_t tenRows = static_cast<uint8_t>(C::TENS_ROWS * (C::TENS_PER_ROW / l.tenWrap));
    const uint8_t pairCols = C::GROUPS_MAX < l.pairsARow ? C::GROUPS_MAX : l.pairsARow;
    const uint8_t pairRows = static_cast<uint8_t>((C::GROUPS_MAX + l.pairsARow - 1) / l.pairsARow);
    return PROMPT_Y >= TOP_BAR_HEIGHT && PROMPT_Y + PROMPT_H <= STATS_Y &&
           STATS_Y + STATS_H <= l.panelY && l.panelH() >= 80 &&
           l.panelX >= 0 && l.panelX + l.panelW <= w &&
           (l.perRow - 1) * l.colStep + l.buttonX + l.buttonW <= w &&
           l.buttonY + (answerRows - 1) * l.rowStep + l.buttonH + Ui::BUTTON_SHADOW_DY <= h &&
           (answerRows == 1 || l.rowStep >= l.buttonH + 6) &&
           (C::ROW_MAX - 1) * l.rowPitch + 2 * l.rowR <= l.innerW() &&
           (C::FIVES_PER_ROW - 1) * l.framePitch + 2 * l.frameR <= l.innerW() &&
           (C::FIVES_ROWS - 1) * l.framePitchY + 2 * l.frameR <= l.innerH() &&
           (C::SCATTER_COLS - 1) * l.scatterPitch + l.scatterStagger + 2 * l.scatterR <= l.innerW() &&
           (C::SCATTER_ROWS - 1) * l.scatterPitchY + 2 * l.scatterR <= l.innerH() &&
           C::TENS_PER_ROW % l.tenWrap == 0 &&
           (l.tenWrap - 1) * l.tenPitch + (l.tenWrap > 5 ? l.tenFiveGap : 0) + 2 * l.tenR <= l.innerW() &&
           (tenRows - 1) * l.tenPitchY + (C::TENS_ROWS - 1) * l.tenBlockGap + 2 * l.tenR <= l.innerH() &&
           l.rodH() <= l.innerH() &&
           (C::RODS_MAX - 1) * l.rodPitch + l.rodW + l.onesGap + 2 * l.onesPitch + 2 * l.onesR <= l.innerW() &&
           (C::ONES_MAX + 2) / 3 * l.onesPitch <= l.innerH() &&
           (pairCols - 1) * l.pairPitch + l.pairW <= l.innerW() &&
           (pairRows - 1) * l.pairPitchY + l.pairH <= l.innerH() &&
           (pairRows == 1 || l.pairPitchY > l.pairH) &&
           l.pairDotDY + l.pairDotR < l.pairH / 2 &&
           4 * l.fivePitchX + l.fiveBox <= l.innerW() &&
           l.fivePitchY + l.fiveBox <= l.innerH() &&
           l.fiveDotD + l.fiveDotR < l.fiveBox / 2;
}
static_assert(fits(LAND, GAME_CANVAS_WIDTH, GAME_CANVAS_HEIGHT),
              "the landscape layout leaves the canvas or squeezes a picture");
static_assert(fits(PORT, GAME_CANVAS_HEIGHT, GAME_CANVAS_WIDTH),
              "the portrait layout leaves the canvas or squeezes a picture");
static_assert((CountingCourse::GROUPS_MAX + 4) / 5 == 2, "two rows of fives");

/* The buttons print up to two digits at font 4. */
static_assert(CountingCourse::OPTION_MAX <= 99, "an option label is two digits");

void dot(Ui::Renderer& tft, int16_t x, int16_t y, int16_t r, uint16_t colour) {
    tft.fillCircle(x, y, r, colour);
    tft.drawCircle(x, y, r, TFT_DARKGREY);
}

/* A frame of `cols` x `rows` slots: the first `filled` are dots, the rest
 * empty rings, so seven on a ten-frame is also three short of ten. Each five
 * is one colour. A row of `cols` may be wrapped every `wrap` slots into a
 * block of its own, with `blockGap` more below it before the next row. */
void drawFrame(Ui::Renderer& tft, const Layout& l, uint8_t filled, uint8_t cols, uint8_t rows,
               uint8_t wrap, int16_t pitch, int16_t fiveGap, int16_t pitchY, int16_t blockGap,
               int16_t r) {
    const uint8_t lines = static_cast<uint8_t>(cols / wrap);
    const int16_t width = (wrap - 1) * pitch + (wrap > 5 ? fiveGap : 0);
    const int16_t height = (rows * lines - 1) * pitchY + (rows - 1) * blockGap;
    const int16_t x0 = l.cx() - width / 2;
    const int16_t y0 = l.cy() - height / 2;
    for (uint8_t i = 0; i < cols * rows; ++i) {
        const uint8_t row = i / cols;
        const uint8_t col = (i % cols) % wrap;
        const uint8_t line = static_cast<uint8_t>(row * lines + (i % cols) / wrap);
        const int16_t x = x0 + col * pitch + (col >= 5 ? fiveGap : 0);
        const int16_t y = y0 + line * pitchY + row * blockGap;
        if (i < filled) {
            dot(tft, x, y, r, DOT_COLORS[(i / 5) % 5]);
        } else {
            tft.drawCircle(x, y, r, Ui::outline());
        }
    }
}

void drawRow(Ui::Renderer& tft, const Layout& l, uint8_t count) {
    const int16_t x0 = l.cx() - (count - 1) * l.rowPitch / 2;
    for (uint8_t i = 0; i < count; ++i) {
        dot(tft, x0 + i * l.rowPitch, l.cy(), l.rowR, DOT_COLORS[i % 5]);
    }
}

void drawScatter(Ui::Renderer& tft, const Layout& l, uint32_t places) {
    constexpr uint8_t COLS = CountingCourse::SCATTER_COLS;
    constexpr uint8_t ROWS = CountingCourse::SCATTER_ROWS;
    const int16_t x0 = l.cx() - ((COLS - 1) * l.scatterPitch + l.scatterStagger) / 2;
    const int16_t y0 = l.cy() - (ROWS - 1) * l.scatterPitchY / 2;
    uint8_t drawn = 0;
    for (uint8_t cell = 0; cell < CountingCourse::SCATTER_CELLS; ++cell) {
        if ((places & (1UL << cell)) == 0) continue;
        const uint8_t row = cell / COLS;
        const int16_t x = x0 + (cell % COLS) * l.scatterPitch + (row % 2) * l.scatterStagger;
        dot(tft, x, y0 + row * l.scatterPitchY, l.scatterR, DOT_COLORS[drawn % 5]);
        ++drawn;
    }
}

void drawRods(Ui::Renderer& tft, const Layout& l, uint8_t number) {
    constexpr int16_t ONES_COLS = 3;
    const uint8_t tens = number / 10;
    const uint8_t ones = number % 10;
    const uint8_t onesCols = ones < ONES_COLS ? ones : ONES_COLS;
    const int16_t rodH = l.rodH();
    int16_t width = (tens - 1) * l.rodPitch + l.rodW;
    if (ones > 0) width += l.onesGap + (onesCols - 1) * l.onesPitch + 2 * l.onesR;
    const int16_t x0 = l.cx() - width / 2;
    const int16_t top = l.cy() - rodH / 2;
    for (uint8_t t = 0; t < tens; ++t) {
        const int16_t x = x0 + t * l.rodPitch;
        /* An outline alone, never a fill and an outline of one rectangle:
         * that pair is what the d-pad selector takes for a control. */
        tft.drawRoundRect(x, top, l.rodW, rodH, 3, Ui::outline());
        for (uint8_t d = 0; d < 10; ++d) {
            tft.fillCircle(x + l.rodW / 2, top + 2 + l.rodDotPitch / 2 + d * l.rodDotPitch,
                           l.rodDotR, DOT_COLORS[1]);
        }
    }
    if (ones == 0) return;
    const uint8_t rows = (ones + ONES_COLS - 1) / ONES_COLS;
    const int16_t ox = x0 + (tens - 1) * l.rodPitch + l.rodW + l.onesGap + l.onesR;
    const int16_t oy = l.cy() - (rows - 1) * l.onesPitch / 2;
    for (uint8_t i = 0; i < ones; ++i) {
        dot(tft, ox + (i % ONES_COLS) * l.onesPitch, oy + (i / ONES_COLS) * l.onesPitch, l.onesR,
            DOT_COLORS[0]);
    }
}

void drawGroups(Ui::Renderer& tft, const Layout& l, uint8_t groups, uint8_t size) {
    if (size == 2) {
        /* Left-aligned in rows, as the fives are, where a row cannot hold ten. */
        const uint8_t cols = groups < l.pairsARow ? groups : l.pairsARow;
        const uint8_t rows = (groups + l.pairsARow - 1) / l.pairsARow;
        const int16_t x0 = l.cx() - ((cols - 1) * l.pairPitch + l.pairW) / 2;
        const int16_t y0 = l.cy() - ((rows - 1) * l.pairPitchY + l.pairH) / 2;
        for (uint8_t g = 0; g < groups; ++g) {
            const int16_t x = x0 + (g % l.pairsARow) * l.pairPitch;
            const int16_t y = y0 + (g / l.pairsARow) * l.pairPitchY;
            const int16_t mid = y + l.pairH / 2;
            tft.drawRoundRect(x, y, l.pairW, l.pairH, 4, Ui::outline());
            dot(tft, x + l.pairW / 2, mid - l.pairDotDY, l.pairDotR, DOT_COLORS[g % 5]);
            dot(tft, x + l.pairW / 2, mid + l.pairDotDY, l.pairDotR, DOT_COLORS[g % 5]);
        }
        return;
    }
    /* Fives, left-aligned in rows so seven fives read as five and two. */
    constexpr uint8_t FIVES_A_ROW = 5;
    static constexpr int8_t FACE[5][2] = {{-1, -1}, {1, -1}, {0, 0}, {-1, 1}, {1, 1}};
    const uint8_t cols = groups < FIVES_A_ROW ? groups : FIVES_A_ROW;
    const uint8_t rows = (groups + FIVES_A_ROW - 1) / FIVES_A_ROW;
    const int16_t x0 = l.cx() - ((cols - 1) * l.fivePitchX + l.fiveBox) / 2;
    const int16_t y0 = l.cy() - ((rows - 1) * l.fivePitchY + l.fiveBox) / 2;
    for (uint8_t g = 0; g < groups; ++g) {
        const int16_t x = x0 + (g % FIVES_A_ROW) * l.fivePitchX;
        const int16_t y = y0 + (g / FIVES_A_ROW) * l.fivePitchY;
        tft.drawRoundRect(x, y, l.fiveBox, l.fiveBox, 4, Ui::outline());
        for (uint8_t d = 0; d < 5; ++d) {
            dot(tft, x + l.fiveBox / 2 + FACE[d][0] * l.fiveDotD,
                y + l.fiveBox / 2 + FACE[d][1] * l.fiveDotD, l.fiveDotR, DOT_COLORS[g % 5]);
        }
    }
}

void drawPicture(Ui::Renderer& tft, const Layout& l, const CountingCourse::Question& q) {
    switch (q.picture) {
        case Picture::Row:
            drawRow(tft, l, q.shown);
            break;
        case Picture::Fives:
            drawFrame(tft, l, q.shown, CountingCourse::FIVES_PER_ROW, CountingCourse::FIVES_ROWS,
                      CountingCourse::FIVES_PER_ROW, l.framePitch, 0, l.framePitchY, 0, l.frameR);
            break;
        case Picture::Scatter:
            drawScatter(tft, l, q.places);
            break;
        case Picture::Tens:
            drawFrame(tft, l, q.shown, CountingCourse::TENS_PER_ROW, CountingCourse::TENS_ROWS,
                      l.tenWrap, l.tenPitch, l.tenFiveGap, l.tenPitchY, l.tenBlockGap, l.tenR);
            break;
        case Picture::Rods:
            drawRods(tft, l, q.shown);
            break;
        case Picture::Groups:
            drawGroups(tft, l, q.shown / q.groupSize, q.groupSize);
            break;
    }
}
}   // namespace

const char* CountingGame::title() const {
    return countingAppMetadata().title;
}

/* A new game is a new score, not a new start: the level is the player's,
 * kept between visits, and Carry on's New game comes through here too. */
void CountingGame::begin(AppContext& host) {
    score_ = 0;
    rounds_ = 0;
    streak_ = 0;
    bestStreak_ = static_cast<uint16_t>(host.getScore(countingAppMetadata().score->bestKey, 0));
    ladder_.start(CountingCourse::LEVEL_COUNT, host.courseLevel());
    /* Play or Practice first. Nothing is dealt until the player chooses:
     * the card covers the whole canvas, and dealing once, in startRound(),
     * keeps Play's questions the ones it always drew. */
    front_.open(CountingCourse::LEVEL_COUNT, practiceGame(countingAppMetadata().id)->name,
                ladder_.level());
    announce_ = false;
    answered_ = false;
    markFullDirty();
}

void CountingGame::startRound() {
    score_ = 0;
    rounds_ = 0;
    streak_ = 0;
    deck_.reset(CountingCourse::poolSize(level()));
    announce_ = false;
    newQuestion();
    markFullDirty();
}

void CountingGame::end(AppContext& host) {
    front_.end(host);
}

Game::Keep CountingGame::keepsGame() const {
    return score_ > 0 ? Keep::Ask : Keep::No;
}

Rect CountingGame::answerRect(uint8_t index, int16_t w, int16_t h) const {
    const Layout l = layoutFor(w, h);
    const int16_t col = index % l.perRow;
    const int16_t row = index / l.perRow;
    return Rect{static_cast<int16_t>(l.buttonX + col * l.colStep),
                static_cast<int16_t>(l.buttonY + row * l.rowStep), l.buttonW, l.buttonH};
}

void CountingGame::newQuestion() {
    item_ = deck_.next(esp_random());
    CountingCourse::make(level(), item_, esp_random(), q_);
    showLevel_ = announce_;
    announce_ = false;
    selected_ = -1;
    answered_ = false;
    questionAt_ = millis();
    /* Everything a new question changes. The buttons are not optional: the
     * loop repaints one only when its state changed, so the two that were
     * never highlighted would keep the previous question's numbers. */
    drawnObjects_ = false;
    drawnStats_ = false;
    drawnPrompt_ = false;
    drawnStrip_ = 0xFF;
    for (uint8_t i = 0; i < 4; ++i) {
        drawnButton_[i] = 0xFF;
    }
}

void CountingGame::update(AppContext& host, const TouchPoint& touch) {
    if (front_.choosing()) {
        if (front_.update(host, touch)) {
            if (front_.choosing()) markFullDirty();
            else startRound();
        }
        return;
    }
    if (!touch.justPressed) {
        return;
    }
    Ui::Renderer& tft = host.display();
    const int16_t w = tft.width(), h = tft.height();
    if (front_.practising() &&
        PracticeFront::levelsRect(w, h).contains(touch.x, touch.y, TOUCH_HIT_SLOP)) {
        front_.backToLevels();
        markFullDirty();
        return;
    }
    if (answered_) {
        newQuestion();
        /* A new question means a different picture, drawn into the same
         * fixed panel over an opaque fill -- content, not layout. */
        markDirty();
        return;
    }
    for (uint8_t i = 0; i < 4; ++i) {
        if (!answerRect(i, w, h).contains(touch.x, touch.y, TOUCH_HIT_SLOP)) {
            continue;
        }
        selected_ = i;
        answered_ = true;
        ++rounds_;
        const bool right = i == q_.correct;
        /* Practice stands still: the answer goes into the practice record,
         * and neither the ladder nor the best streak hears it. The deck
         * still brings a miss back, as it does in play. */
        if (front_.practising()) {
            host.practiceAnswer(level(), right, millis() - questionAt_);
            if (right) {
                ++score_;
                ++streak_;
                host.beepOk();
            } else {
                streak_ = 0;
                deck_.missed(item_);
                host.beepError();
            }
            markDirty();
            return;
        }
        if (right) {
            ++score_;
            ++streak_;
            if (streak_ > bestStreak_ &&
                host.saveBestScore(countingAppMetadata().score->bestKey, streak_, false)) {
                bestStreak_ = streak_;
            }
        } else {
            streak_ = 0;
            /* Back after three others, until it is answered right. Before
             * the ladder moves: a level change resets the deck, and a miss
             * from the old level must not be dealt on the new one. */
            deck_.missed(item_);
        }
        /* One try a question, so every answer is a first try. */
        const Course::Ladder::Step step = ladder_.answer(right);
        if (step != Course::Ladder::Step::Stay) {
            host.setCourseLevel(ladder_.level());
            deck_.reset(CountingCourse::poolSize(ladder_.level()));
        }
        /* Going up is worth a word and a sound: the flourish in place of the
         * plain tick, as Math and Multiply do -- the tick armed first would
         * be cut off by it -- and the colour by hand, since playSound() does
         * not pulse the LED. Going down is not worth either: the questions
         * get easier and that is all a player needs to notice. */
        if (step == Course::Ladder::Step::Up) {
            host.pulseRgb(0, 255, 40, 450);
            host.playSound(Sound::LevelUp);
            announce_ = true;
        } else if (right) {
            host.beepOk();
        } else {
            host.beepError();
        }
        markDirty();
        return;
    }
}

/* The question, or on the first question of a level just reached, the level's
 * name -- and then the question itself goes in the strip under the panel, so
 * it is never off the screen. Measured against the live panel: the longest
 * name does not fit font 4 across, and TFT_eSPI would cut it mid-word with no
 * mark. */
void CountingGame::drawPrompt(Ui::Renderer& tft) const {
    /* Practising, the Levels button holds the right-hand end of this line,
     * so the prompt is cleared and centred in what is left of it. */
    const int16_t w = tft.width();
    const int16_t span = front_.practising()
        ? static_cast<int16_t>(PracticeFront::levelsRect(w, tft.height()).x - 4)
        : w;
    tft.fillRect(0, PROMPT_Y, span, PROMPT_H, Ui::bg());
    char line[CountingCourse::LEVEL_LINE_SIZE];
    const char* text = tr(CountingCourse::askText(q_.ask));
    uint16_t colour = Ui::text();
    if (showLevel_) {
        CountingCourse::levelLine(level(), line, sizeof(line), Lang::tr);
        text = line;
        colour = Ui::accent();
    }
    /* Portrait lets font 4 run to 8px a side, so "How many objects?"
     * (220px) stays large on the narrow canvas; landscape keeps its 16. */
    const int16_t fit = static_cast<int16_t>(tft.height() > w ? span - 16 : span - 32);
    const uint8_t font = tft.textWidth(text, 4) <= fit ? 4 : 2;
    /* A translation too wide even at font 2 is cut between letters. */
    char cut[CountingCourse::LEVEL_LINE_SIZE > 96 ? CountingCourse::LEVEL_LINE_SIZE : 96];
    if (font == 2) {
        Ui::fitInto(tft, text, cut, sizeof(cut), fit, Ui::Type::Text);
        text = cut;
    }
    tft.setTextColor(Ui::readOn(colour, Ui::bg()), Ui::bg());
    tft.setTextDatum(MC_DATUM);
    tft.drawString(text, static_cast<int16_t>(span / 2), PROMPT_Y + PROMPT_H / 2, font);
    tft.setTextDatum(TL_DATUM);
}

void CountingGame::renderStatic(AppContext& host) {
    if (front_.choosing()) {
        front_.render(host, title());
        return;
    }
    Ui::Renderer& tft = host.display();
    Ui::clear(tft);
    host.drawTopBar(title());
    tft.setTextDatum(TL_DATUM);

    for (uint8_t i = 0; i < 4; ++i) {
        drawnButton_[i] = 0xFF;
    }
    drawnScore_ = 0xFFFF;
    drawnStreak_ = 0xFFFF;
    drawnRounds_ = 0xFFFF;
    drawnStrip_ = 0xFF;
    drawnStats_ = false;
    drawnPrompt_ = false;
    drawnObjects_ = false;
}

void CountingGame::renderDynamic(AppContext& host) {
    if (front_.choosing()) return;
    Ui::Renderer& tft = host.display();
    const int16_t w = tft.width(), h = tft.height();
    const Layout l = layoutFor(w, h);

    /* The prompt changes with the level, so it is drawn per question rather
     * than once as chrome. */
    if (!drawnPrompt_) {
        drawPrompt(tft);
        if (front_.practising()) PracticeFront::drawLevelsButton(tft, w, h);
        drawnPrompt_ = true;
    }

    /* The objects. None moves while the player is choosing -- so it is gated
     * -- but a new question changes them, so it is dynamic rather than
     * static. A new question must not cost a wipe of the whole screen.
     *
     * fillRoundRect covers the entire area before anything is drawn, so
     * going from nine rods to three dots leaves nothing behind. That opaque
     * fill is the reason this is safe; drawing onto whatever was there would
     * not be. */
    if (!drawnObjects_) {
        tft.fillRoundRect(l.panelX, l.panelY, l.panelW, l.panelH(), 8, Ui::panel());
        tft.drawRoundRect(l.panelX, l.panelY, l.panelW, l.panelH(), 8, Ui::outline());
        drawPicture(tft, l, q_);
        tft.setTextDatum(TL_DATUM);
        drawnObjects_ = true;
    }

    /* One centred line, so it grows both ways from the middle and a shorter
     * one leaves tails at BOTH ends. Cleared across its whole width first;
     * the static_asserts above keep it clear of the prompt and the panel.
     * Rounds is in the gate too: a miss with the streak already at 0 moves
     * nothing else, and the count of questions would sit one behind. */
    if (!drawnStats_ || score_ != drawnScore_ || streak_ != drawnStreak_ ||
        rounds_ != drawnRounds_) {
        /* Two spaces between the three on the narrow canvas: three-digit
         * counts in font 1 would otherwise run past its margins. */
        char stats[144];
        if (front_.practising()) {
            /* The level in place of the best, which practice does not touch.
             * The line starts below the Levels button's shadow, so its clear
             * leaves the button whole. */
            const Rect lv = PracticeFront::levelsRect(w, h);
            const int16_t top = static_cast<int16_t>(lv.y + lv.h + Ui::BUTTON_SHADOW_DY);
            tft.fillRect(l.lineX, top, static_cast<int16_t>(w - 2 * l.lineX),
                         static_cast<int16_t>(STATS_Y + STATS_H - top), Ui::bg());
            snprintf(stats, sizeof(stats), tr("Practice L%u  Score %u/%u  Streak %u"),
                     static_cast<unsigned>(level()), static_cast<unsigned>(score_),
                     static_cast<unsigned>(rounds_), static_cast<unsigned>(streak_));
            tft.setTextColor(Ui::muted(), Ui::bg());
            tft.setTextDatum(TC_DATUM);
            char cut[sizeof(stats)];
            Ui::fitInto(tft, stats, cut, sizeof(cut), static_cast<int16_t>(w - 4), Ui::Type::Caption);
            tft.drawString(cut, static_cast<int16_t>(w / 2), static_cast<int16_t>(top + 1), Ui::Type::Caption);
        } else {
            tft.fillRect(STATS_X, STATS_Y, static_cast<int16_t>(w - STATS_X), STATS_H, Ui::bg());
            /* Beside the dots, the narrow canvas has no room for the streak. */
            if (h > w) {
                snprintf(stats, sizeof(stats), tr("%u/%u  Best %u"), static_cast<unsigned>(score_),
                         static_cast<unsigned>(rounds_), static_cast<unsigned>(bestStreak_));
            } else {
                snprintf(stats, sizeof(stats), tr("Score %u/%u   Streak %u   Best %u"),
                         static_cast<unsigned>(score_), static_cast<unsigned>(rounds_),
                         static_cast<unsigned>(streak_), static_cast<unsigned>(bestStreak_));
            }
            tft.setTextColor(Ui::muted(), Ui::bg());
            tft.setTextDatum(TC_DATUM);
            char cut[sizeof(stats)];
            Ui::fitInto(tft, stats, cut, sizeof(cut), static_cast<int16_t>(w - 8 - STATS_X), Ui::Type::Caption);
            tft.setTextDatum(TR_DATUM);
            tft.drawString(cut, static_cast<int16_t>(w - 8), STATS_Y + 2, Ui::Type::Caption);
        }
        tft.setTextDatum(TL_DATUM);
        drawnScore_ = score_;
        drawnStreak_ = streak_;
        drawnRounds_ = rounds_;
        drawnStats_ = true;
        goal_.forget();
    }

    if (!front_.practising()) {
        goal_.draw(tft, ladder_, answered_ && announce_,
                   Rect{GOAL_X, STATS_Y + 1, STATS_X - GOAL_X - 4, STATS_H - 2});
    }

    for (uint8_t i = 0; i < 4; ++i) {
        uint8_t state = 0;
        if (answered_) {
            if (i == q_.correct) state = 1;
            else if (i == selected_) state = 2;
        }
        if (state == drawnButton_[i]) {
            continue;
        }
        const uint16_t fill = state == 1 ? GREEN : (state == 2 ? RED : BLUE);
        const uint16_t text = state == 0 ? TFT_WHITE : TFT_BLACK;
        char label[4];
        snprintf(label, sizeof(label), "%u", q_.options[i]);
        Ui::drawButton(tft, answerRect(i, w, h), label, fill, TFT_DARKGREY, text, false, 4);
        drawnButton_[i] = state;
    }

    /* The strip between the panel and the buttons: the question, while the
     * prompt line is naming a level; then whether the answer was right. Its
     * rows are derived from both neighbours, so clearing it touches neither.
     * The wordings differ in length, hence the clear. */
    uint8_t strip = 0;                      // empty
    if (answered_) {
        strip = selected_ == q_.correct ? 2 : 3;
    } else if (showLevel_) {
        strip = 1;
    } else if (!front_.practising() && !ladder_.atTop()) {
        strip = 4;                          // how far the next level is
    }
    if (strip != drawnStrip_) {
        tft.fillRect(l.lineX, l.stripY(), static_cast<int16_t>(w - 2 * l.lineX), STRIP_H, Ui::bg());
        if (strip != 0) {
            char goal[96] = "";
            if (strip == 4 && !LevelGoal::words(tft, ladder_, static_cast<int16_t>(w - 2 * l.lineX),
                                                goal, sizeof(goal))) {
                goal[0] = '\0';         // the dots say it alone
            }
            const char* text = strip == 1 ? tr(CountingCourse::askText(q_.ask))
                             : strip == 4 ? goal
                             : strip == 2 ? tr("Correct - tap for next")
                                          : tr("Green is the answer");
            char cut[96];
            Ui::fitInto(tft, text, cut, sizeof(cut), static_cast<int16_t>(w - 2 * l.lineX), Ui::Type::Text);
            const uint16_t colour = strip == 1 ? Ui::text() : strip == 4 ? Ui::muted() : (strip == 2 ? GREEN : RED);
            tft.setTextDatum(MC_DATUM);
            tft.setTextColor(Ui::readOn(colour, Ui::bg()), Ui::bg());
            tft.drawString(cut, static_cast<int16_t>(w / 2), l.stripY() + STRIP_H / 2, Ui::Type::Text);
            tft.setTextDatum(TL_DATUM);
        }
        drawnStrip_ = strip;
    }
}
