// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#include "ObjectAddGame.h"
#include "ShapeArithQuiz.h"
#include <esp_system.h>   // esp_random(), for the deck and the options
#include "engine/AppRegistry.h"
#include "ui/Lang.h"

using Lang::tr;

namespace {
using ShapeArithQuiz::COL_FIRST;
using ShapeArithQuiz::COL_REMOVED;
using ShapeArithQuiz::COL_SECOND;
constexpr uint16_t OBJ_BTN     = 0x24BD;
constexpr uint16_t OBJ_CORRECT = 0x37F0;
constexpr uint16_t OBJ_WRONG   = 0xF9EA;

}

const char* ObjectAddGame::title() const {
    return objectAddAppMetadata().screenTitle != nullptr
        ? objectAddAppMetadata().screenTitle
        : objectAddAppMetadata().title;
}

namespace {
using ShapeArithCourse::Op;

/* The two panels, the sign between them and the button row. Everything
 * repainted on its own is cleared from a box derived from these.
 *
 * Two layouts, one per canvas (Game::playsInPortrait()). Landscape is the one
 * this screen always had, number for number: the panels side by side with
 * the sign between. Portrait stacks them -- what there was over what comes
 * or goes, the sign between, an arrow pointing down for take away -- which
 * lets each panel run the canvas's width, so the shapes are larger and
 * further apart; past ten the shapes stand as two ten-frames side by side.
 * The problem line and the tally take a row each there. Every draw and hit
 * test asks layoutFor() with the canvas it has now, so a device pivoted
 * mid-question redraws the same question the other way up. */
constexpr int16_t HEADER_Y = TOP_BAR_HEIGHT;
/* A panel's label is written at LABEL_Y in Caption; its foot in any language. */
constexpr int16_t LABEL_Y = 7;
constexpr int16_t LABEL_BOTTOM = LABEL_Y + Ui::Type::height(Ui::Type::Caption) + Ui::Type::CAPTION_UNDER;

struct Layout {
    bool stacked;                   // the panels one over the other
    Rect left, right;               // what there was; what comes or goes
    Rect problemClear, tallyClear;  // the problem line, and the level and tally
    int16_t problemY, tallyY;
    Rect sign;                      // between the panels: cleared, centred on
    int16_t signY;
    int16_t buttonX, buttonStep, buttonY, buttonW, buttonH;
    int16_t equalsY;                // "= ?" while the question shows itself
    Rect equalsClear;               // and what is cleared of it for the answers
    /* Rows of five, as on a ten-frame. Up to ten in two rows; past ten (the
     * start of "Back past ten") smaller shapes: four rows, or two ten-frames
     * side by side. */
    int16_t pitchX, smallR, smallRow0, smallPitchY;
    int16_t bigR, bigRow0, bigPitchY, bigPitchX;
    int16_t bigBlockStep;           // 0: four rows; else the second ten, across
    int16_t gridX0, bigX0;          // the first column, from the panel's left

    constexpr int16_t stripY() const { return static_cast<int16_t>(right.y + right.h + 1); }
    constexpr int16_t stripH() const { return static_cast<int16_t>(buttonY - stripY()); }
};

constexpr Layout layoutFor(int16_t w, int16_t h) {
    return h > w
        ? Layout{true,
                 {8, 68, static_cast<int16_t>(w - 16), 82},
                 {8, 176, static_cast<int16_t>(w - 16), 82},
                 {0, HEADER_Y, w, 18}, {0, 48, w, 18}, 32, 50,
                 {12, 150, static_cast<int16_t>(w - 24), 26}, 163,
                 12, 56, 276, 48, 38,
                 293, {0, 272, w, 44},
                 34, 13, 35, 30,
                 9, 38, 24, 21, 108,
                 static_cast<int16_t>((w - 16) / 2 - 2 * 34),
                 static_cast<int16_t>((w - 16 - 108 - 4 * 21) / 2)}
        : Layout{false,
                 {8, 50, 132, 110},
                 {180, 50, 132, 110},
                 {0, HEADER_Y, 196, 50 - HEADER_Y}, {196, HEADER_Y, static_cast<int16_t>(w - 196), 50 - HEADER_Y}, 34, 34,
                 {141, 90, 38, 32}, 106,
                 15, 76, 178, 62, 42,
                 162, {141, 148, 38, 28},
                 24, 10, 50, 26,
                 9, 32, 21, 24, 0,
                 66 - 2 * 24, 66 - 2 * 24};
}

/* Both layouts, against the canvas and the most shapes a panel holds.
 * GAME_CANVAS_* appear here and nowhere else in this file. */
constexpr Layout LAND = layoutFor(GAME_CANVAS_WIDTH, GAME_CANVAS_HEIGHT);
constexpr Layout PORT = layoutFor(GAME_CANVAS_HEIGHT, GAME_CANVAS_WIDTH);
/* The landscape tally, between the panels and above the sign. It, the sign and
 * "= ?" are cleared a pixel short of the panels: side by side is not enough on
 * a stretched canvas, where the clear took the panel's edge off. */
constexpr Rect TALLY_LAND{static_cast<int16_t>(LAND.left.x + LAND.left.w + 1), 58,
                          static_cast<int16_t>(LAND.right.x - LAND.left.x - LAND.left.w - 2), 18};
/* What the tally may be wide: the whole gap. Its last column is blank, so
 * "10/12", 39 wide in the boards' font, is Text like "9/10" before it. */
constexpr int16_t TALLY_ROOM = static_cast<int16_t>(LAND.right.x - LAND.left.x - LAND.left.w);
static_assert(TALLY_ROOM >= 4 * 8 + 7, "the tally would shrink at the tenth right answer");
static_assert(TALLY_LAND.y + TALLY_LAND.h <= LAND.sign.y, "the tally would touch the sign");
constexpr bool fits(const Layout& l, int16_t w, int16_t h) {
    const Rect& p = l.left;
    const bool bigAcross = l.bigBlockStep == 0
        ? l.bigX0 - l.bigR - 1 >= 0 && l.bigX0 + 4 * l.bigPitchX + l.bigR + 1 <= p.w
        : l.bigX0 - l.bigR - 1 >= 0 &&
              l.bigX0 + l.bigBlockStep + 4 * l.bigPitchX + l.bigR + 1 <= p.w &&
              l.bigBlockStep >= 4 * l.bigPitchX + 2 * l.bigR + 3;
    const int16_t bigRows = l.bigBlockStep == 0 ? 3 : 1;
    return l.left.w == l.right.w && l.left.h == l.right.h &&
           l.left.y >= l.problemClear.y + l.problemClear.h &&
           l.left.y >= l.tallyClear.y + l.tallyClear.h &&
           /* A font 2 problem line ends above the tally's clear when they stack. */
           (!l.stacked || l.problemY + 16 <= l.tallyClear.y) &&
           l.right.x + l.right.w <= w && l.left.x >= 0 &&
           l.gridX0 - l.smallR - 1 >= 0 && l.gridX0 + 4 * l.pitchX + l.smallR + 1 <= p.w &&
           l.smallRow0 - l.smallR - 1 > LABEL_BOTTOM &&
           l.smallRow0 + l.smallPitchY + l.smallR + 1 < p.h &&
           bigAcross && l.bigRow0 - l.bigR - 1 > LABEL_BOTTOM &&
           l.bigRow0 + bigRows * l.bigPitchY + l.bigR + 1 < p.h &&
           /* A shape's erase box is 2r+3 square; neighbours must not share a pixel. */
           2 * l.smallR + 3 <= l.pitchX && 2 * l.smallR + 3 <= l.smallPitchY &&
           2 * l.bigR + 3 <= l.bigPitchX && 2 * l.bigR + 3 <= l.bigPitchY &&
           /* The line of words between, in Caption, in every language. */
           l.stripH() >= Ui::Type::CAPTION_OVER + Ui::Type::height(Ui::Type::Caption) +
                             Ui::Type::CAPTION_UNDER &&
           l.buttonX + 3 * l.buttonStep + l.buttonW <= w &&
           l.buttonY + l.buttonH + Ui::BUTTON_SHADOW_DY <= h &&
           /* The sign's clear touches neither panel's border. */
           (l.stacked ? l.sign.y >= l.left.y + l.left.h && l.sign.y + l.sign.h <= l.right.y
                      : l.sign.x > l.left.x + l.left.w && l.sign.x + l.sign.w < l.right.x);
}
static_assert(fits(LAND, GAME_CANVAS_WIDTH, GAME_CANVAS_HEIGHT), "the landscape layout does not fit");
static_assert(fits(PORT, GAME_CANVAS_HEIGHT, GAME_CANVAS_WIDTH), "the portrait layout does not fit");
static_assert(ShapeArithCourse::PER_ROW == 5, "the grid is five across");
static_assert(ShapeArithCourse::PANEL_MAX <= 20 && ShapeArithCourse::SMALL_GRID == 10,
              "the grids hold ten and twenty");

void cell(const Layout& l, const Rect& p, uint8_t count, uint8_t idx, int16_t& cx, int16_t& cy,
          int16_t& r) {
    if (count <= ShapeArithCourse::SMALL_GRID) {
        r = l.smallR;
        cx = static_cast<int16_t>(p.x + l.gridX0 + (idx % 5) * l.pitchX);
        cy = static_cast<int16_t>(p.y + l.smallRow0 + (idx / 5) * l.smallPitchY);
        return;
    }
    r = l.bigR;
    if (l.bigBlockStep == 0) {
        cx = static_cast<int16_t>(p.x + l.bigX0 + (idx % 5) * l.bigPitchX);
        cy = static_cast<int16_t>(p.y + l.bigRow0 + (idx / 5) * l.bigPitchY);
        return;
    }
    const uint8_t inTen = idx % 10;
    cx = static_cast<int16_t>(p.x + l.bigX0 + (idx / 10) * l.bigBlockStep + (inTen % 5) * l.bigPitchX);
    cy = static_cast<int16_t>(p.y + l.bigRow0 + (inTen / 5) * l.bigPitchY);
}

/* What the left panel shows, as one number, so a change is one comparison. */
constexpr uint8_t LEFT_ALL = 0;        // every shape, in the first colour
constexpr uint8_t LEFT_FLASH_ON = 1;   // the ones going, red
constexpr uint8_t LEFT_FLASH_OFF = 2;  // the ones going, faded
constexpr uint8_t LEFT_GONE = 3;       // the ones going, gone
constexpr uint8_t LEFT_EMPTY = 4;      // a frame with empty places
constexpr uint8_t LEFT_FILLED = 5;     // the empty places filled in, the answer

/* The problem line, one whole format for each sum and each shape, so that a
 * translation writes the shapes' word in the form its language uses there
 * rather than being handed a plural to fit in. [op][shape]. */
constexpr const char* PROBLEM[3][4] = {
    {Lang::key("%u + %u circles"), Lang::key("%u + %u squares"),
     Lang::key("%u + %u triangles"), Lang::key("%u + %u stars")},
    {Lang::key("%u take away %u circles"), Lang::key("%u take away %u squares"),
     Lang::key("%u take away %u triangles"), Lang::key("%u take away %u stars")},
    {Lang::key("%u + ? = %u circles"), Lang::key("%u + ? = %u squares"),
     Lang::key("%u + ? = %u triangles"), Lang::key("%u + ? = %u stars")},
};

bool reached(uint32_t now, uint32_t at) {
    return static_cast<int32_t>(now - at) >= 0;
}
}   // namespace

Rect ObjectAddGame::answerRect(uint8_t i, int16_t w, int16_t h) const {
    const Layout l = layoutFor(w, h);
    return Rect{static_cast<int16_t>(l.buttonX + i * l.buttonStep), l.buttonY, l.buttonW,
                l.buttonH};
}

void ObjectAddGame::drawShape(Ui::Renderer& tft, const Rect& panel, uint8_t count, uint8_t idx,
                              uint16_t color, bool filled) const {
    int16_t cx, cy, r;
    cell(layoutFor(tft.width(), tft.height()), panel, count, idx, cx, cy, r);
    ShapeArithQuiz::drawShape(tft, shape_, cx, cy, r, color, filled);
}

void ObjectAddGame::eraseShape(Ui::Renderer& tft, const Rect& panel, uint8_t count,
                               uint8_t idx) const {
    int16_t cx, cy, r;
    cell(layoutFor(tft.width(), tft.height()), panel, count, idx, cx, cy, r);
    ShapeArithQuiz::eraseShape(tft, cx, cy, r, Ui::panel());
}

/* A new game is a new score, not a new start: the level is the player's,
 * kept between visits, and Carry on's New game comes through here too. */
void ObjectAddGame::begin(AppContext& host) {
    score_ = 0;
    rounds_ = 0;
    ladder_.start(ShapeArithCourse::LEVEL_COUNT, host.courseLevel());
    deck_.reset(ShapeArithCourse::poolSize(ladder_.level()));
    announce_ = false;
    newQuestion();
    markDirty();
}

Game::Keep ObjectAddGame::keepsGame() const {
    return score_ > 0 ? Keep::Ask : Keep::No;
}

/* The same question at the same level. A demonstration cut off part way is
 * played again from the start, because the animation IS the question. An
 * answer being shown waits for a tap, so it needs nothing. */
void ObjectAddGame::resume(AppContext&, uint32_t) {
    if (phase_ == Phase::Showing || phase_ == Phase::AnimIn || phase_ == Phase::Flashing) {
        phase_ = Phase::Showing;
        animCount_ = 0;
        flashOn_ = false;
        animNextAt_ = millis() + 900UL;
    }
}

void ObjectAddGame::newQuestion() {
    item_ = deck_.next(esp_random());
    ShapeArithCourse::make(ladder_.level(), item_, esp_random(), q_);
    shape_ = static_cast<uint8_t>(esp_random() % 4);
    showLevel_ = announce_;
    announce_ = false;
    phase_ = Phase::Showing;
    animCount_ = 0;
    flashOn_ = false;
    animNextAt_ = millis() + 900UL;
    selected_ = -1;
    /* A new question is new panels; the buttons are not optional, since one
     * repaints only when its state changed. */
    drawnQuestion_ = false;
}

uint8_t ObjectAddGame::leftState() const {
    switch (q_.op) {
        case Op::Add: return LEFT_ALL;
        case Op::MakeUp: return phase_ == Phase::Feedback ? LEFT_FILLED : LEFT_EMPTY;
        case Op::TakeAway: break;
    }
    if (phase_ == Phase::Flashing) return flashOn_ ? LEFT_FLASH_ON : LEFT_FLASH_OFF;
    if (phase_ == Phase::Question || phase_ == Phase::Feedback) return LEFT_GONE;
    return LEFT_ALL;
}

/* Shapes of the second group on the panel so far. */
uint8_t ObjectAddGame::arrived() const {
    if (q_.op != Op::Add) return 0;
    if (phase_ == Phase::Showing) return 0;
    if (phase_ == Phase::AnimIn) return animCount_;
    return q_.b;
}

/* 0 the question's hint, 1 the level's name, 2 right, 3 wrong. */
uint8_t ObjectAddGame::stripState() const {
    if (phase_ == Phase::Feedback) return selected_ == static_cast<int8_t>(q_.correct) ? 2 : 3;
    return showLevel_ ? 1 : 0;
}

void ObjectAddGame::update(AppContext& host, const TouchPoint& touch) {
    const uint32_t now = millis();

    if (phase_ == Phase::Showing && reached(now, animNextAt_)) {
        if (q_.op == Op::Add) {
            phase_ = Phase::AnimIn;
            animNextAt_ = now + 450UL;
        } else if (q_.op == Op::TakeAway && q_.b > 0) {
            phase_ = Phase::Flashing;
            animNextAt_ = now + 300UL;
        } else {
            phase_ = Phase::Question;   // a frame to fill, or nothing taken
        }
        markDirty();
        return;
    }
    if (phase_ == Phase::AnimIn && reached(now, animNextAt_)) {
        ++animCount_;
        if (animCount_ >= q_.b) {
            phase_ = Phase::Question;
        } else {
            animNextAt_ = now + 450UL;
        }
        markDirty();
        return;
    }
    /* The group taken away blinks three times and goes. Afterwards it stays
     * on the right-hand panel, so what went is never off the screen. */
    if (phase_ == Phase::Flashing && reached(now, animNextAt_)) {
        flashOn_ = !flashOn_;
        ++animCount_;
        if (animCount_ >= 6) {
            phase_ = Phase::Question;
            flashOn_ = false;
        } else {
            animNextAt_ = now + 300UL;
        }
        markDirty();
        return;
    }

    if (!touch.justPressed) return;

    if (phase_ == Phase::Feedback) {
        newQuestion();
        markDirty();
        return;
    }
    if (phase_ != Phase::Question) return;
    Ui::Renderer& tft = host.display();
    const int16_t w = tft.width(), h = tft.height();
    for (uint8_t i = 0; i < 4; ++i) {
        if (!answerRect(i, w, h).contains(touch.x, touch.y, TOUCH_HIT_SLOP)) continue;
        selected_ = static_cast<int8_t>(i);
        ++rounds_;
        const bool right = i == q_.correct;
        if (right) {
            ++score_;
        } else {
            /* Back after three others. Before the ladder moves: a level change
             * resets the deck, and an item means something only on its level. */
            deck_.missed(item_);
        }
        /* One try a question, so every answer is a first try. */
        const Course::Ladder::Step step = ladder_.answer(right);
        if (step != Course::Ladder::Step::Stay) {
            host.setCourseLevel(ladder_.level());
            deck_.reset(ShapeArithCourse::poolSize(ladder_.level()));
        }
        if (step == Course::Ladder::Step::Up) {
            host.pulseRgb(0, 255, 40, 450);
            host.playSound(Sound::LevelUp);
            announce_ = true;
        } else if (right) {
            host.beepOk();
        } else {
            host.beepError();
        }
        phase_ = Phase::Feedback;
        markDirty();
        return;
    }
}

void ObjectAddGame::renderStatic(AppContext& host) {
    Ui::Renderer& tft = host.display();
    Ui::clear(tft);
    host.drawTopBar(title());
    drawnQuestion_ = false;
    drawnScore_ = 0xFFFF;
    drawnRounds_ = 0xFFFF;
    drawnLevel_ = 0xFF;
}

void ObjectAddGame::drawLeftLabel(Ui::Renderer& tft, uint8_t state) const {
    const Rect lp = layoutFor(tft.width(), tft.height()).left;
    tft.fillRect(lp.x + 6, lp.y + LABEL_Y - Ui::Type::CAPTION_OVER, lp.w - 12,
                 LABEL_BOTTOM - LABEL_Y + Ui::Type::CAPTION_OVER, Ui::panel());
    char label[48];
    if (q_.op == Op::MakeUp) {
        snprintf(label, sizeof(label), tr("fill to %u"), static_cast<unsigned>(q_.whole));
    } else {
        snprintf(label, sizeof(label), "%s", state == LEFT_GONE ? Lang::trc("shapes still there", "left") : tr("start"));
    }
    tft.setTextColor(Ui::muted(), Ui::panel());
    tft.setTextDatum(TC_DATUM);
    tft.drawString(label, lp.x + lp.w / 2, lp.y + LABEL_Y, 1);
}

/* The left panel whole, in `state`. Idempotent: the same state paints the
 * same pixels, which is what lets a change repaint only the shapes in it. */
void ObjectAddGame::drawLeftPanel(Ui::Renderer& tft, uint8_t state) const {
    const Rect lp = layoutFor(tft.width(), tft.height()).left;
    tft.fillRoundRect(lp.x, lp.y, lp.w, lp.h, 6, Ui::panel());
    tft.drawRoundRect(lp.x, lp.y, lp.w, lp.h, 6, Ui::outline());
    drawLeftLabel(tft, state);
    const uint8_t count = q_.leftCount();
    for (uint8_t i = 0; i < count; ++i) {
        if (q_.op == Op::MakeUp && i >= q_.a) {
            if (state == LEFT_FILLED) drawShape(tft, lp, count, i, COL_SECOND, true);
            else drawShape(tft, lp, count, i, Ui::muted(), false);
            continue;
        }
        const bool going = q_.op == Op::TakeAway && i >= q_.a - q_.b;
        if (!going || state == LEFT_ALL) drawShape(tft, lp, count, i, COL_FIRST, true);
        else if (state == LEFT_FLASH_ON) drawShape(tft, lp, count, i, COL_REMOVED, true);
        else if (state == LEFT_FLASH_OFF) drawShape(tft, lp, count, i, Ui::surface(), true);
    }
}

/* Everything a new question changes: the problem line, both panels, the
 * sign, and the row under them. */
void ObjectAddGame::drawQuestion(Ui::Renderer& tft) {
    const int16_t w = tft.width();
    const Layout l = layoutFor(w, tft.height());
    const Rect& pc = l.problemClear;
    tft.fillRect(pc.x, pc.y, pc.w, pc.h, Ui::bg());
    char problem[120];
    const uint8_t shape = static_cast<uint8_t>(shape_ % 4);
    if (q_.op == Op::Add) {
        snprintf(problem, sizeof(problem), tr(PROBLEM[0][shape]), static_cast<unsigned>(q_.a),
                 static_cast<unsigned>(q_.b));
    } else if (q_.op == Op::TakeAway) {
        snprintf(problem, sizeof(problem), tr(PROBLEM[1][shape]), static_cast<unsigned>(q_.a),
                 static_cast<unsigned>(q_.b));
    } else {
        snprintf(problem, sizeof(problem), tr(PROBLEM[2][shape]), static_cast<unsigned>(q_.a),
                 static_cast<unsigned>(q_.whole));
    }
    tft.setTextColor(Ui::text(), Ui::bg());
    tft.setTextDatum(l.stacked ? TC_DATUM : TL_DATUM);
    tft.drawString(problem, l.stacked ? static_cast<int16_t>(w / 2) : 8, l.problemY, 2);
    tft.setTextDatum(TL_DATUM);

    drawnLeft_ = leftState();
    drawLeftPanel(tft, drawnLeft_);

    const Rect& rp = l.right;
    tft.fillRoundRect(rp.x, rp.y, rp.w, rp.h, 6, Ui::panel());
    tft.drawRoundRect(rp.x, rp.y, rp.w, rp.h, 6, Ui::outline());
    tft.setTextColor(Ui::muted(), Ui::panel());
    tft.setTextDatum(TC_DATUM);
    tft.drawString(q_.op == Op::Add ? tr("add") : (q_.op == Op::TakeAway ? tr("take away") : tr("how many more")),
                   rp.x + rp.w / 2, rp.y + LABEL_Y, 1);
    if (q_.op == Op::TakeAway) {
        for (uint8_t i = 0; i < q_.b; ++i) drawShape(tft, rp, q_.b, i, COL_REMOVED, true);
    } else if (q_.op == Op::MakeUp) {
        tft.setTextColor(Ui::text(), Ui::panel());
        tft.setTextDatum(MC_DATUM);
        tft.drawString("?", rp.x + rp.w / 2, rp.y + rp.h / 2 + 6, 4);
    }
    drawnArrived_ = 0;

    const Rect& sg = l.sign;
    tft.fillRect(sg.x, sg.y, sg.w, sg.h, Ui::bg());
    tft.setTextDatum(MC_DATUM);
    tft.setTextColor(Ui::text(), Ui::bg());
    const int16_t sx = static_cast<int16_t>(sg.x + sg.w / 2);
    const int16_t sy = l.signY;
    /* What is taken away goes from the first panel to the second: across in
     * landscape, down in portrait. */
    if (q_.op == Op::TakeAway && l.stacked) {
        tft.drawLine(sx, static_cast<int16_t>(sy - 9), sx, static_cast<int16_t>(sy + 7), COL_REMOVED);
        tft.fillTriangle(sx, static_cast<int16_t>(sy + 9), static_cast<int16_t>(sx - 5),
                         static_cast<int16_t>(sy + 1), static_cast<int16_t>(sx + 5),
                         static_cast<int16_t>(sy + 1), COL_REMOVED);
    } else if (q_.op == Op::TakeAway) {
        tft.drawLine(static_cast<int16_t>(sx - 12), sy, static_cast<int16_t>(sx + 12), sy, COL_REMOVED);
        tft.fillTriangle(static_cast<int16_t>(sx + 12), sy, static_cast<int16_t>(sx + 4),
                         static_cast<int16_t>(sy - 5), static_cast<int16_t>(sx + 4),
                         static_cast<int16_t>(sy + 5), COL_REMOVED);
    } else {
        tft.drawString("+", sx, sy, 4);
    }
    tft.setTextDatum(TL_DATUM);

    drawnBottom_ = 0xFF;
    drawnStrip_ = 0xFF;
    for (uint8_t i = 0; i < 4; ++i) drawnButton_[i] = 0xFF;
    drawnQuestion_ = true;
}

void ObjectAddGame::renderDynamic(AppContext& host) {
    Ui::Renderer& tft = host.display();
    const int16_t w = tft.width(), h = tft.height();
    const Layout l = layoutFor(w, h);

    if (!drawnQuestion_) drawQuestion(tft);

    /* The level and the tally, right-aligned, in their own part of the
     * header row so the problem line is not touched. */
    if (score_ != drawnScore_ || rounds_ != drawnRounds_ || ladder_.level() != drawnLevel_ ||
        LevelGoal::full(ladder_, announce_) != drawnGoal_) {
        drawnGoal_ = LevelGoal::full(ladder_, announce_);
        const Rect& tc = l.tallyClear;
        tft.fillRect(tc.x, tc.y, tc.w, tc.h, Ui::bg());
        char tally[84];
        tft.setTextColor(Ui::text(), Ui::bg());
        goal_.forget();
        if (l.stacked) {
            /* A row of its own: the level, the tally and the dots, centred. */
            snprintf(tally, sizeof(tally), tr("Level %u  %u/%u"), static_cast<unsigned>(ladder_.level()),
                     static_cast<unsigned>(score_), static_cast<unsigned>(rounds_));
            const int16_t wide = static_cast<int16_t>(tft.textWidth(tally, Ui::Type::Text));
            const int16_t x = static_cast<int16_t>((w - wide - 7 - LevelGoal::ROW_W) / 2);
            tft.drawString(tally, x, l.tallyY, Ui::Type::Text);
            goal_.between(tft, ladder_, announce_, static_cast<int16_t>(x + wide + 7),
                          static_cast<int16_t>(tc.x + tc.w), l.tallyY);
        } else {
            /* The problem keeps the left of the row, so the level and the
             * dots share the rest and the tally goes between the panels. */
            snprintf(tally, sizeof(tally), tr("Level %u"), static_cast<unsigned>(ladder_.level()));
            const int16_t dots = static_cast<int16_t>(w - 8 - LevelGoal::ROW_W);
            const bool whole = tft.textWidth(tally, Ui::Type::Text) <= dots - 7 - tc.x;
            tft.setTextDatum(TR_DATUM);
            tft.drawString(tally, static_cast<int16_t>(dots - 7), static_cast<int16_t>(l.tallyY + (whole ? 0 : 4)),
                           whole ? Ui::Type::Text : Ui::Type::Caption);
            goal_.between(tft, ladder_, announce_, dots, w, l.tallyY);
            tft.setTextDatum(MC_DATUM);     // after it: "Top level" leaves another
            const Rect& sum = TALLY_LAND;
            tft.fillRect(sum.x, sum.y, sum.w, sum.h, Ui::bg());
            snprintf(tally, sizeof(tally), "%u/%u", static_cast<unsigned>(score_), static_cast<unsigned>(rounds_));
            tft.drawString(tally, static_cast<int16_t>(sum.x + sum.w / 2), static_cast<int16_t>(sum.y + sum.h / 2),
                           tft.textWidth(tally, Ui::Type::Text) <= TALLY_ROOM ? Ui::Type::Text : Ui::Type::Caption);
        }
        tft.setTextDatum(TL_DATUM);
        drawnScore_ = score_;
        drawnRounds_ = rounds_;
        drawnLevel_ = ladder_.level();
    }

    /* The shapes that change colour or go: only those, over their own box. */
    const uint8_t left = leftState();
    if (left != drawnLeft_) {
        const uint8_t count = q_.leftCount();
        for (uint8_t i = 0; i < count; ++i) {
            if (q_.op == Op::MakeUp && i >= q_.a) {
                drawShape(tft, l.left, count, i, COL_SECOND, true);
            } else if (q_.op == Op::TakeAway && i >= q_.a - q_.b) {
                if (left == LEFT_GONE) eraseShape(tft, l.left, count, i);
                else drawShape(tft, l.left, count, i,
                               left == LEFT_FLASH_ON ? COL_REMOVED : Ui::surface(), true);
            }
        }
        drawLeftLabel(tft, left);
        drawnLeft_ = left;
    }

    /* The second group arriving: each shape drawn once, nothing erased. */
    const uint8_t in = arrived();
    for (; drawnArrived_ < in; ++drawnArrived_) {
        drawShape(tft, l.right, q_.b, drawnArrived_, COL_SECOND, true);
    }

    /* The row under the panels: "= ?" while the question shows itself, then
     * a line of words and the four answers. */
    const uint8_t bottom = (phase_ == Phase::Question || phase_ == Phase::Feedback) ? 1 : 0;
    if (bottom != drawnBottom_) {
        if (bottom == 0) {
            tft.fillRect(0, l.stripY(), w, l.stripH(), Ui::bg());
            tft.fillRect(0, l.buttonY, w,       // the buttons and their shadows
                         static_cast<int16_t>(l.buttonH + Ui::BUTTON_SHADOW_DY + 1), Ui::bg());
            tft.setTextColor(Ui::text(), Ui::bg());
            tft.setTextDatum(MC_DATUM);
            tft.drawString("= ?", static_cast<int16_t>(w / 2), l.equalsY, 4);
            tft.setTextDatum(TL_DATUM);
            drawnStrip_ = 0xFF;
        } else {
            /* Font 4 reaches a few rows into the button row; the buttons
             * are drawn after this, so they paint over the rest. In portrait
             * it sits in the button row, so between the buttons too. */
            const Rect& ec = l.equalsClear;
            tft.fillRect(ec.x, ec.y, ec.w, ec.h, Ui::bg());
            for (uint8_t i = 0; i < 4; ++i) drawnButton_[i] = 0xFF;
        }
        drawnBottom_ = bottom;
    }
    if (bottom == 0) return;

    const uint8_t strip = stripState();
    if (strip != drawnStrip_) {
        tft.fillRect(0, l.stripY(), w, l.stripH(), Ui::bg());
        char line[ShapeArithCourse::LEVEL_LINE_MAX + 1];
        const char* text;
        uint16_t colour = Ui::muted();
        if (strip == 1) {
            ShapeArithCourse::levelLine(ladder_.level(), line, sizeof(line), Lang::tr);
            text = line;
            colour = Ui::accent();
        } else if (strip == 2) {
            text = tr("Correct - tap for next");
            colour = OBJ_CORRECT;
        } else if (strip == 3) {
            text = tr("Green is the answer - tap for next");
            colour = OBJ_WRONG;
        } else if (q_.op == Op::Add) {
            text = tr("How many in all?");
        } else if (q_.op == Op::TakeAway) {
            text = tr("How many are left?");
        } else {
            snprintf(line, sizeof(line), tr("How many more make %u?"), static_cast<unsigned>(q_.whole));
            text = line;
        }
        tft.setTextColor(Ui::readOn(colour, Ui::bg()), Ui::bg());
        tft.setTextDatum(MC_DATUM);
        tft.drawString(text, static_cast<int16_t>(w / 2),
                       static_cast<int16_t>(l.stripY() + l.stripH() / 2), 1);
        tft.setTextDatum(TL_DATUM);
        drawnStrip_ = strip;
    }

    for (uint8_t i = 0; i < 4; ++i) {
        uint8_t state = 0;
        if (phase_ == Phase::Feedback) {
            if (i == q_.correct) state = 1;
            else if (i == static_cast<uint8_t>(selected_)) state = 2;
        }
        if (state == drawnButton_[i]) continue;
        const uint16_t fill = state == 1 ? OBJ_CORRECT : (state == 2 ? OBJ_WRONG : OBJ_BTN);
        const uint16_t tc = state == 0 ? TFT_WHITE : TFT_BLACK;
        char label[4];
        snprintf(label, sizeof(label), "%u", static_cast<unsigned>(q_.options[i]));
        Ui::drawButton(tft, answerRect(i, w, h), label, fill, TFT_DARKGREY, tc, false, 4);
        drawnButton_[i] = state;
    }
}
