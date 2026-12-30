// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#include "ShapeColorGame.h"
#include "engine/AppRegistry.h"
#include "ui/Lang.h"

using Lang::tr;
using Lang::trc;

#include <math.h>

namespace {
constexpr uint16_t SELECTED = 0xFEC0;
constexpr uint16_t EMPTY_TARGET = 0xD6BA;

namespace SC = ShapesCourse;
using Shape = ShapeColorGame::Shape;

/* Two layouts, one per canvas (Game::playsInPortrait()): landscape is the one
 * this screen always had, number for number -- four wide rows of shapes on the
 * left and four of targets on the right, each row's picture beside its words.
 * Portrait keeps the two columns, because left-to-right is the whole idea of
 * the round, but at 108px a column cannot hold a picture beside its words
 * ("purple triangle", or a name and "concave"), so a portrait row is a tile:
 * the picture on top and the words under it. The instruction wraps to two
 * lines. Every draw and every hit test asks layoutFor() with the canvas it
 * has now, so a device pivoted mid-round redraws the same round, with the
 * same shape picked, the other way up. */
struct Layout {
    Rect instruction;      // the line, or two, above the rows
    bool wrapInstruction;
    Rect stats;            // right-aligned, cleared leftward from the margin
    int16_t choiceX, targetX, rowTop, rowW, rowH, rowStep;
    bool stacked;          // a row is a tile: picture over words
    /* The card over the rows when a round is matched. In portrait it covers
     * the middle two rows whole, so no half-hidden word shows round it. */
    Rect win;
};

constexpr Layout layoutFor(int16_t w, int16_t h) {
    return h > w
        ? Layout{Rect{10, 32, static_cast<int16_t>(w - 20), 32}, true,
                 Rect{static_cast<int16_t>(w - 8 - 220), 66, 220, 8},
                 8, static_cast<int16_t>(w / 2 + 4), 80,
                 static_cast<int16_t>(w / 2 - 12), 54, 58, true,
                 Rect{static_cast<int16_t>((w - 228) / 2), 134, 228, 120}}
        /* The stats start at 50, not 48: the instruction line above is
         * centred in Rect{10, 32, 300, 18} and a font 2 glyph there reaches
         * row 49. That line is STATIC -- nothing would ever have put back the
         * rows this clear took off it. */
        : Layout{Rect{10, 32, 300, 18}, false,
                 Rect{static_cast<int16_t>(w - 8 - 220), 50, 220, 8},
                 16, 168, 64, 136, 38, 43, false,
                 Rect{54, 100, 212, 52}};
}

constexpr Layout LAND = layoutFor(GAME_CANVAS_WIDTH, GAME_CANVAS_HEIGHT);
constexpr Layout PORT = layoutFor(GAME_CANVAS_HEIGHT, GAME_CANVAS_WIDTH);
constexpr bool stacks(const Layout& l, int16_t w, int16_t h) {
    return l.instruction.y + l.instruction.h <= l.stats.y &&
           /* The stats are in Caption: Hindi reaches this far under it. */
           l.stats.y + l.stats.h + Ui::Type::CAPTION_UNDER <= l.rowTop && l.stats.x >= 0 &&
           l.choiceX + l.rowW < l.targetX && l.targetX + l.rowW <= w - 8 &&
           l.rowH < l.rowStep && l.rowTop + 3 * l.rowStep + l.rowH <= h - 8 &&
           l.win.x >= 0 && l.win.x + l.win.w <= w &&
           l.win.y >= l.rowTop && l.win.y + l.win.h <= l.rowTop + 3 * l.rowStep + l.rowH;
}
static_assert(stacks(LAND, GAME_CANVAS_WIDTH, GAME_CANVAS_HEIGHT),
              "the landscape rows overlap or leave the canvas");
static_assert(stacks(PORT, GAME_CANVAS_HEIGHT, GAME_CANVAS_WIDTH),
              "the portrait rows overlap or leave the canvas");
/* The words, measured in TFT_eSPI's fonts: the widest row name, "purple
 * triangle", is 90px of font 1, and the widest target, "parallelogram", 82px
 * of font 2; a portrait tile holds each centred with 4px a side. The longest
 * instruction is 251px of font 2, which two 220px lines hold. "Great
 * matching!" is 182px of font 4 on the card. */
static_assert(PORT.rowW - 8 >= 90 && PORT.rowW - 8 >= 82, "a portrait tile is narrower than its words");
static_assert(PORT.instruction.w * 2 >= 251 + 40 && PORT.instruction.h >= 2 * 16,
              "the portrait instruction does not fit two lines");
static_assert(PORT.win.w - 16 >= 182 && LAND.win.w - 16 >= 182, "the card is narrower than its title");

/* A shape's name in the current language, asked for as a shape: "square",
 * "star", "cross" and "kite" are other words too. Spelled out beside its
 * context so the tools find each; ShapesCourse::FACTS keeps the English and
 * hands it here, and a shape added there and not here is drawn in English. */
const char* shapeWord(const char* english) {
    for (uint8_t i = 0; i < SC::SHAPE_COUNT; ++i) {
        if (SC::FACTS[i].name != english) continue;
        switch (static_cast<SC::Shape>(i)) {
            case SC::Shape::Circle: return trc("a shape", "circle");
            case SC::Shape::Square: return trc("a shape", "square");
            case SC::Shape::Triangle: return trc("a shape", "triangle");
            case SC::Shape::Star5: return trc("a shape", "star");
            case SC::Shape::Pentagon: return trc("a shape", "pentagon");
            case SC::Shape::Hexagon: return trc("a shape", "hexagon");
            case SC::Shape::Heptagon: return trc("a shape", "heptagon");
            case SC::Shape::Octagon: return trc("a shape", "octagon");
            case SC::Shape::Oval: return trc("a shape", "oval");
            case SC::Shape::Rectangle: return trc("a shape", "rectangle");
            case SC::Shape::Diamond: return trc("a shape", "diamond");
            case SC::Shape::Trapezium: return trc("a shape", "trapezium");
            case SC::Shape::Cross: return trc("a shape", "cross");
            case SC::Shape::Arrow: return trc("a shape", "arrow");
            case SC::Shape::Star4: return trc("a shape", "pinwheel");
            case SC::Shape::Parallelogram: return trc("a shape", "parallelogram");
            case SC::Shape::Kite: return trc("a shape", "kite");
            default: return english;
        }
    }
    return english;
}
static_assert(SC::SHAPE_COUNT == 17, "a new shape wants a line in shapeWord()");

/* The round colours, in ShapesCourse::COLOUR_PHRASES order: level 1 names the
 * colour, so the two must agree. */
uint16_t roundColour(uint8_t i) {
    static const uint16_t COLOURS[SC::COLOUR_COUNT] = {
        Ui::rgb(225, 60, 80), Ui::rgb(42, 117, 213), Ui::rgb(39, 157, 112),
        Ui::rgb(244, 188, 48), Ui::rgb(168, 96, 220), Ui::rgb(244, 130, 60),
    };
    return COLOURS[i % SC::COLOUR_COUNT];
}

/* Polygons, as hundredths of the radius, walked anticlockwise from twelve
 * o'clock. Every one of these is star-shaped about its own centre, which is
 * what lets a single triangle fan fill it -- including the concave ones. A
 * shape that is not (a spiral, a crescent) cannot be added to this table
 * without a different fill, and the fan would quietly paint outside it. */
struct PolyPoint { int8_t x; int8_t y; };

const PolyPoint STAR5[10] = {
    {0, -100}, {22, -31}, {95, -31}, {36, 12}, {59, 81},
    {0, 38},   {-59, 81}, {-36, 12}, {-95, -31}, {-22, -31},
};

const PolyPoint STAR4[8] = {
    {0, -100}, {26, -26}, {100, 0}, {26, 26},
    {0, 100},  {-26, 26}, {-100, 0}, {-26, -26},
};

const PolyPoint CROSS[12] = {
    {-33, -100}, {33, -100}, {33, -33}, {100, -33}, {100, 33}, {33, 33},
    {33, 100},   {-33, 100}, {-33, 33}, {-100, 33}, {-100, -33}, {-33, -33},
};

/* A block arrow pointing right. The kernel is the middle of the shaft, which
 * is also the centre the fan spreads from. */
const PolyPoint ARROW[7] = {
    {-90, -40}, {20, -40}, {20, -90}, {100, 0}, {20, 90}, {20, 40}, {-90, 40},
};

const PolyPoint TRAPEZIUM[4] = {
    {-55, -60}, {55, -60}, {100, 60}, {-100, 60},
};

/* Leaning right, so a half turn is the same shape -- which is why Shapes
 * never turns it half way (ShapesCourse::FACTS). */
const PolyPoint PARALLELOGRAM[4] = {
    {-55, -55}, {100, -55}, {55, 55}, {-100, 55},
};

/* Point up, the long point down. */
const PolyPoint KITE[4] = {
    {0, -100}, {62, -30}, {0, 100}, {-62, -30},
};

/* A quarter turn clockwise on the panel, where y grows downwards. */
PolyPoint turned(PolyPoint p, uint8_t turns) {
    for (uint8_t t = 0; t < (turns & 3); ++t) {
        const int8_t x = p.x;
        p.x = static_cast<int8_t>(-p.y);
        p.y = x;
    }
    return p;
}

void fillPoly(Ui::Renderer& tft, int16_t cx, int16_t cy, int16_t size,
              const PolyPoint* pts, uint8_t count, uint16_t color, bool filled,
              uint8_t turns = 0) {
    auto px = [&](uint8_t i) {
        return static_cast<int16_t>(cx + turned(pts[i], turns).x * size / 100);
    };
    auto py = [&](uint8_t i) {
        return static_cast<int16_t>(cy + turned(pts[i], turns).y * size / 100);
    };
    if (filled) {
        for (uint8_t i = 0; i < count; ++i) {
            const uint8_t j = static_cast<uint8_t>((i + 1) % count);
            tft.fillTriangle(cx, cy, px(i), py(i), px(j), py(j), color);
        }
        return;
    }
    /* Every edge three times, offset by a pixel in each axis. Scaling the
     * whole polygon down by one instead leaves the outline single-pixel
     * wherever a vertex sits near the centre line, because the scaling is
     * proportional and those coordinates are small -- and a one-pixel diagonal
     * on this panel breaks up and reads as an artefact. */
    static const int8_t OFFSET[3][2] = {{0, 0}, {1, 0}, {0, 1}};
    for (uint8_t o = 0; o < 3; ++o) {
        for (uint8_t i = 0; i < count; ++i) {
            const uint8_t j = static_cast<uint8_t>((i + 1) % count);
            tft.drawLine(static_cast<int16_t>(px(i) + OFFSET[o][0]),
                         static_cast<int16_t>(py(i) + OFFSET[o][1]),
                         static_cast<int16_t>(px(j) + OFFSET[o][0]),
                         static_cast<int16_t>(py(j) + OFFSET[o][1]), color);
        }
    }
}

/* A regular n-gon, and the oval, which is the same walk with the two axes
 * scaled differently. Flat side at the bottom for the polygons: an upright
 * hexagon is the one a young player has seen. */
void regularPoly(Ui::Renderer& tft, int16_t cx, int16_t cy, int16_t size,
                 uint8_t n, uint16_t color, bool filled,
                 int16_t xScale = 100, int16_t yScale = 100,
                 bool flatBottom = true, uint8_t turns = 0) {
    PolyPoint pts[20];
    if (n > 20) n = 20;
    const float turn = 2.0f * PI / n;
    /* An even-sided polygon gets a half-turn so it stands on a flat edge --
     * an upright hexagon is the one a young player has seen, and a square on a
     * corner is a diamond, not a square. Which is exactly why the diamond
     * asks for that offset NOT to be applied. */
    const float start = -PI / 2.0f + ((n % 2 == 0 && flatBottom) ? turn / 2.0f : 0.0f);
    for (uint8_t i = 0; i < n; ++i) {
        pts[i].x = static_cast<int8_t>(cosf(start + i * turn) * xScale);
        pts[i].y = static_cast<int8_t>(sinf(start + i * turn) * yScale);
    }
    fillPoly(tft, cx, cy, size, pts, n, color, filled, turns);
}
}

const char* ShapeColorGame::title() const {
    return shapeColorAppMetadata().screenTitle != nullptr
        ? shapeColorAppMetadata().screenTitle
        : shapeColorAppMetadata().title;
}

/* A new visit, or New game from the Carry on card: the level is the
 * player's, kept by the runtime. It used to be the rounds played this visit,
 * so every visit dealt the same three rounds in the same order. */
void ShapeColorGame::begin(AppContext& host) {
    bestTaps_ = static_cast<uint16_t>(host.getScore(shapeColorAppMetadata().score->bestKey, 0));
    rounds_ = 0;
    climbed_ = false;
    ladder_.start(SC::LEVEL_COUNT, host.courseLevel());
    deck_.reset(SC::poolSize(ladder_.level()));
    newRound();
    markDirty();
}

/* A round with a tap in it, or a round finished: the level is kept by the
 * runtime now, but the round on the panel and the tally are this screen's.
 * Nothing here runs on a clock, so there is nothing for resume() to do. */
Game::Keep ShapeColorGame::keepsGame() const {
    return (taps_ > 0 || rounds_ > 0) ? Keep::Ask : Keep::No;
}

void ShapeColorGame::newRound() {
    SC::deal(ladder_.level(), deck_, esp_random(), round_);
    for (uint8_t i = 0; i < 4; ++i) {
        matched_[i] = false;
    }
    selected_ = -1;
    taps_ = 0;
    wrongs_ = 0;

    /* Nothing on the panel survives a new round: four new shapes, four new
     * labels, a new level in the header and a win card that has to go. That is
     * a layout change by any reading, and it is the one place on this screen
     * where a full repaint is the honest answer. */
    for (uint8_t i = 0; i < 4; ++i) {
        drawnChoice_[i] = 0xFF;
        drawnTarget_[i] = 0xFF;
    }
    drawnTaps_ = 0xFFFF;
    drawnWin_ = false;
}

/* One verdict a round, when its last shape is matched: right with no wrong
 * match, wrong with two or more. A round is minutes of play rather than one
 * press, so it is the round the ladder hears about, not each tap. */
void ShapeColorGame::finishRound(AppContext& host) {
    climbed_ = false;
    const SC::Verdict verdict = SC::judge(wrongs_);
    if (verdict == SC::Verdict::Neither) {
        host.beepOk();
        return;
    }
    const Course::Ladder::Step step = ladder_.answer(verdict == SC::Verdict::Right);
    if (step != Course::Ladder::Step::Stay) {
        host.setCourseLevel(ladder_.level());
        deck_.reset(SC::poolSize(ladder_.level()));
    }
    if (step == Course::Ladder::Step::Up) {
        climbed_ = true;
        host.pulseRgb(0, 255, 40, 450);
        host.playSound(Sound::LevelUp);
    } else {
        host.beepOk();
    }
}

bool ShapeColorGame::allMatched() const {
    for (bool matched : matched_) {
        if (!matched) {
            return false;
        }
    }
    return true;
}

Rect ShapeColorGame::choiceRect(uint8_t index, int16_t w, int16_t h) const {
    const Layout l = layoutFor(w, h);
    return Rect{l.choiceX, static_cast<int16_t>(l.rowTop + index * l.rowStep), l.rowW, l.rowH};
}

Rect ShapeColorGame::targetRect(uint8_t index, int16_t w, int16_t h) const {
    const Layout l = layoutFor(w, h);
    return Rect{l.targetX, static_cast<int16_t>(l.rowTop + index * l.rowStep), l.rowW, l.rowH};
}

/* Right-aligned and it shrinks -- "Level 2  Taps 12  Best 8" down to
 * "Level 3  Taps 0" -- so it is cleared leftward from the margin rather than
 * relying on the glyph backgrounds. */
Rect ShapeColorGame::statsRect(int16_t w, int16_t h) const {
    return layoutFor(w, h).stats;
}

uint8_t ShapeColorGame::choiceState(uint8_t index) const {
    if (matched_[index]) return 2;
    return selected_ == static_cast<int8_t>(index) ? 1 : 0;
}

void ShapeColorGame::drawShape(Ui::Renderer& tft, Shape shape, int16_t cx, int16_t cy,
                               int16_t size, uint16_t color, bool filled, uint8_t turns) const {
    switch (shape) {
        case Shape::Circle:
            if (filled) {
                tft.fillCircle(cx, cy, size, color);
            } else {
                tft.drawCircle(cx, cy, size, color);
                tft.drawCircle(cx, cy, size - 1, color);
            }
            break;
        case Shape::Square:
            if (filled) {
                tft.fillRoundRect(cx - size, cy - size, size * 2, size * 2, 3, color);
            } else {
                tft.drawRoundRect(cx - size, cy - size, size * 2, size * 2, 3, color);
                tft.drawRoundRect(cx - size + 1, cy - size + 1, size * 2 - 2, size * 2 - 2, 3, color);
            }
            break;
        case Shape::Triangle:
            /* Upright, the triangle every round has drawn; turned, the
             * same three points walked as a polygon. */
            if (turns == 0) {
                Ui::drawTriangleShape(tft, cx, cy, size, color, filled);
            } else {
                regularPoly(tft, cx, cy, size, 3, color, filled, 100, 100, true, turns);
            }
            break;
        case Shape::Star5:
            fillPoly(tft, cx, cy, size, STAR5, 10, color, filled, turns);
            break;
        case Shape::Star4:
            fillPoly(tft, cx, cy, size, STAR4, 8, color, filled, turns);
            break;
        case Shape::Cross:
            fillPoly(tft, cx, cy, size, CROSS, 12, color, filled, turns);
            break;
        case Shape::Arrow:
            fillPoly(tft, cx, cy, size, ARROW, 7, color, filled, turns);
            break;
        case Shape::Trapezium:
            fillPoly(tft, cx, cy, size, TRAPEZIUM, 4, color, filled, turns);
            break;
        case Shape::Parallelogram:
            fillPoly(tft, cx, cy, size, PARALLELOGRAM, 4, color, filled, turns);
            break;
        case Shape::Kite:
            fillPoly(tft, cx, cy, size, KITE, 4, color, filled, turns);
            break;
        case Shape::Pentagon:
            regularPoly(tft, cx, cy, size, 5, color, filled, 100, 100, true, turns);
            break;
        case Shape::Hexagon:
            regularPoly(tft, cx, cy, size, 6, color, filled, 100, 100, true, turns);
            break;
        case Shape::Heptagon:
            regularPoly(tft, cx, cy, size, 7, color, filled, 100, 100, true, turns);
            break;
        case Shape::Octagon:
            regularPoly(tft, cx, cy, size, 8, color, filled);
            break;
        case Shape::Diamond:
            regularPoly(tft, cx, cy, size, 4, color, filled, 76, 100, false, turns);
            break;
        case Shape::Oval:
            /* Twenty sides is enough that the flats are invisible at this size,
             * and it keeps every shape on this screen going through one piece
             * of code. There is no ellipse primitive in Ui::Renderer. */
            regularPoly(tft, cx, cy, size, 20, color, filled, 100, 58, true, turns);
            break;
        case Shape::Rectangle: {
            /* A quarter turn stands it on its short side. */
            const bool upright = (turns & 1U) != 0;
            const int16_t hw = upright ? static_cast<int16_t>(size * 6 / 10) : size;
            const int16_t hh = upright ? size : static_cast<int16_t>(size * 6 / 10);
            if (filled) {
                tft.fillRoundRect(cx - hw, cy - hh, hw * 2, hh * 2, 3, color);
            } else {
                tft.drawRoundRect(cx - hw, cy - hh, hw * 2, hh * 2, 3, color);
                tft.drawRoundRect(cx - hw + 1, cy - hh + 1, hw * 2 - 2, hh * 2 - 2, 3, color);
            }
            break;
        }
        case Shape::Count:
            break;
    }
}

void ShapeColorGame::update(AppContext& host, const TouchPoint& touch) {
    if (!touch.justPressed) {
        return;
    }

    if (allMatched()) {
        if (rounds_ < 250) {
            ++rounds_;
        }
        newRound();
        markFullDirty();
        return;
    }

    const int16_t w = host.display().width(), h = host.display().height();
    for (uint8_t i = 0; i < 4; ++i) {
        if (!matched_[i] && choiceRect(i, w, h).contains(touch.x, touch.y, TOUCH_HIT_SLOP)) {
            ++taps_;
            selected_ = i;
            host.beepOk();
            markDirty();
            return;
        }
    }

    if (selected_ < 0) {
        return;
    }

    for (uint8_t target = 0; target < 4; ++target) {
        if (targetRect(target, w, h).contains(touch.x, touch.y, TOUCH_HIT_SLOP)) {
            ++taps_;
            if (round_.targetOrder[target] == selected_) {
                matched_[selected_] = true;
                selected_ = -1;
                if (allMatched()) {
                    if (host.saveBestScore(shapeColorAppMetadata().score->bestKey, taps_, true)) {
                        bestTaps_ = taps_;
                    }
                    finishRound(host);
                } else {
                    host.beepOk();
                }
            } else {
                /* The shape matched wrongly comes round again a few shapes
                 * later. The ladder hears about the round, not this tap. */
                if (wrongs_ < 250) ++wrongs_;
                deck_.missed(round_.items[selected_]);
                host.beepError();
            }
            markDirty();
            return;
        }
    }
}

void ShapeColorGame::renderStatic(AppContext& host) {
    Ui::Renderer& tft = host.display();
    Ui::clear(tft);
    host.drawTopBar(title());
    /* The only thing on this screen that is the same from the first frame to
     * the last. Everything else belongs to a round or to a tap. */
    const Layout l = layoutFor(tft.width(), tft.height());
    if (!l.wrapInstruction) {
        Ui::drawLabel(tft, l.instruction, SC::instruction(round_.level, Lang::tr),
                      Ui::text(), Ui::Type::Text, Align::Center);
    } else {
        char lines[2][Ui::WRAP_LINE_MAX];
        const uint8_t needed = Ui::wrapLines(tft, SC::instruction(round_.level, Lang::tr),
                                             l.instruction.w, Ui::Type::Text, lines, 2);
        const uint8_t shown = needed < 2 ? needed : 2;
        tft.setTextColor(Ui::text(), Ui::bg());
        tft.setTextDatum(TC_DATUM);
        for (uint8_t i = 0; i < shown; ++i) {
            tft.drawString(lines[i], static_cast<int16_t>(l.instruction.x + l.instruction.w / 2),
                           static_cast<int16_t>(l.instruction.y + (2 - shown) * 8 + i * max<int16_t>(16, Lang::lineHeight(Ui::Type::Text))), Ui::Type::Text);
        }
        tft.setTextDatum(TL_DATUM);
    }

    for (uint8_t i = 0; i < 4; ++i) {
        drawnChoice_[i] = 0xFF;
        drawnTarget_[i] = 0xFF;
    }
    drawnTaps_ = 0xFFFF;
    drawnWin_ = false;
}

void ShapeColorGame::drawStats(Ui::Renderer& tft) {
    const Rect r = statsRect(tft.width(), tft.height());
    const int16_t right = static_cast<int16_t>(r.x + r.w);
    /* The dots stand left of the level, so the row is cleared from the margin. */
    tft.fillRect(8, r.y, static_cast<int16_t>(right - 8), r.h, Ui::bg());
    const int16_t room = static_cast<int16_t>(right - 8 - LevelGoal::ROW_W - 7);
    char stats[144];
    if (bestTaps_ > 0) {
        snprintf(stats, sizeof(stats), tr("Level %u   Taps %u   Best %u"),
                 static_cast<unsigned>(round_.level), static_cast<unsigned>(taps_),
                 static_cast<unsigned>(bestTaps_));
    }
    /* Where all three and the dots do not fit, the best is what goes. */
    if (bestTaps_ == 0 || tft.textWidth(stats, Ui::Type::Caption) > room) {
        snprintf(stats, sizeof(stats), tr("Level %u   Taps %u"),
                 static_cast<unsigned>(round_.level), static_cast<unsigned>(taps_));
    }
    tft.setTextColor(Ui::text(), Ui::bg());
    tft.setTextDatum(TR_DATUM);
    tft.drawString(stats, right, r.y, Ui::Type::Caption);
    tft.setTextDatum(TL_DATUM);
    const int16_t x = static_cast<int16_t>(right - tft.textWidth(stats, Ui::Type::Caption) - 7 - LevelGoal::ROW_W);
    goal_.forget();
    if (x >= 8) {
        goal_.draw(tft, ladder_, climbed_ && allMatched(), Rect{x, r.y, LevelGoal::ROW_W, r.h});
    }
}

/* Each row paints its own rect opaquely, so a state change erases what was
 * there without a clear of its own -- the same property the answer buttons on
 * the quiz screens rely on. */
void ShapeColorGame::drawChoice(Ui::Renderer& tft, uint8_t index) {
    const Rect r = choiceRect(index, tft.width(), tft.height());
    const bool stacked = layoutFor(tft.width(), tft.height()).stacked;
    const SC::Level& level = SC::levelOf(round_.level);
    const uint16_t fill = selected_ == static_cast<int8_t>(index) ? SELECTED : Ui::panel();
    tft.fillRoundRect(r.x, r.y, r.w, r.h, 6, fill);
    tft.drawRoundRect(r.x, r.y, r.w, r.h, 6,
                      matched_[index] ? Ui::rgb(45, 154, 96) : TFT_DARKGREY);
    char name[SC::ROW_NAME_BYTES + 1];
    SC::rowName(round_, index, name, sizeof(name), Lang::tr, shapeWord);
    /* Concave or convex has to fit the word on the same row, so the shape
     * gives up two pixels of radius and the label starts four earlier.
     * Measured, not eyeballed: the longest name there is eight characters,
     * 48px of font 1, ending at x + 86; "concave" is 42px from x + 89. On
     * Shape names the row carries no name, so the shape stands in its
     * middle. */
    const bool tight = level.concaveConvex;
    const bool unnamed = name[0] == '\0';
    if (stacked) {
        drawChoiceTile(tft, r, index, fill, name, tight, unnamed);
        return;
    }
    if (!matched_[index]) {
        const int16_t cx = unnamed ? static_cast<int16_t>(r.x + r.w / 2)
                                   : static_cast<int16_t>(r.x + (tight ? 22 : 24));
        drawShape(tft, round_.shapes[index], cx, r.y + r.h / 2, tight ? 11 : 13,
                  roundColour(round_.colours[index]), true);
    }
    tft.setTextColor(selected_ == static_cast<int8_t>(index) ? TFT_BLACK : Ui::text(), fill);
    tft.setTextDatum(ML_DATUM);
    if (matched_[index]) {
        tft.drawString(tr("matched"), r.x + 42, r.y + r.h / 2, Ui::Type::Text);
    } else if (!unnamed) {
        /* A translated name may be wider than the English the row was
         * measured for: it is cut to what is left, before the concave or
         * convex word when there is one. */
        const int16_t left = static_cast<int16_t>(r.x + (tight ? 38 : 42));
        const int16_t word = tight ? static_cast<int16_t>(tft.textWidth(
            SC::fact(round_.shapes[index]).concave ? tr("concave") : tr("convex"), Ui::Type::Caption) + 9) : 4;
        char shown[sizeof(name)];
        Ui::fitInto(tft, name, shown, sizeof(shown), static_cast<int16_t>(r.x + r.w - word - left), Ui::Type::Caption);
        tft.drawString(shown, left, r.y + r.h / 2, Ui::Type::Caption);
    }
    /* Concave or convex: the word is the lesson, and it only earns room
     * when it tells two rows apart -- so it is drawn nowhere else. */
    if (tight && !matched_[index]) {
        tft.setTextColor(Ui::muted(), fill);
        tft.setTextDatum(MR_DATUM);
        tft.drawString(SC::fact(round_.shapes[index]).concave ? tr("concave") : tr("convex"),
                       static_cast<int16_t>(r.x + r.w - 5), r.y + r.h / 2, Ui::Type::Caption);
    }
    tft.setTextDatum(TL_DATUM);
}

/* A portrait row: a tile with the picture on top and the words under it --
 * the name, and on Concave or convex the word under that -- or the picture
 * alone in the middle when the row carries no name. Its outline and fill are
 * drawChoice()'s. */
void ShapeColorGame::drawChoiceTile(Ui::Renderer& tft, const Rect& r, uint8_t index,
                                    uint16_t fill, const char* name, bool tight,
                                    bool unnamed) {
    const int16_t cx = static_cast<int16_t>(r.x + r.w / 2);
    const bool picked = selected_ == static_cast<int8_t>(index);
    tft.setTextDatum(MC_DATUM);
    if (matched_[index]) {
        tft.setTextColor(Ui::text(), fill);
        tft.drawString(tr("matched"), cx, static_cast<int16_t>(r.y + r.h / 2), Ui::Type::Text);
        tft.setTextDatum(TL_DATUM);
        return;
    }
    const int16_t shapeY = static_cast<int16_t>(
        unnamed ? r.y + r.h / 2 : r.y + (tight ? 16 : 19));
    drawShape(tft, round_.shapes[index], cx, shapeY, unnamed ? 17 : (tight ? 11 : 13),
              roundColour(round_.colours[index]), true);
    if (!unnamed) {
        tft.setTextColor(picked ? TFT_BLACK : Ui::text(), fill);
        char shown[SC::ROW_NAME_BYTES + 1];
        Ui::fitInto(tft, name, shown, sizeof(shown), static_cast<int16_t>(r.w - 6), Ui::Type::Caption);
        tft.drawString(shown, cx, static_cast<int16_t>(r.y + (tight ? 35 : 42)), Ui::Type::Caption);
    }
    if (tight) {
        tft.setTextColor(Ui::muted(), fill);
        tft.drawString(SC::fact(round_.shapes[index]).concave ? tr("concave") : tr("convex"),
                       cx, static_cast<int16_t>(r.y + 46), Ui::Type::Caption);
    }
    tft.setTextDatum(TL_DATUM);
}

/* A target is the shape's outline -- turned, on Turned shapes -- or words:
 * how many sides it has, or its name. Once matched it shows the shape filled
 * in its colour beside the words, or in place of the outline. */
void ShapeColorGame::drawTarget(Ui::Renderer& tft, uint8_t index) {
    const uint8_t item = round_.targetOrder[index];
    const Rect r = targetRect(index, tft.width(), tft.height());
    const bool stacked = layoutFor(tft.width(), tft.height()).stacked;
    const SC::Level& level = SC::levelOf(round_.level);
    const bool matched = matched_[item];
    tft.fillRoundRect(r.x, r.y, r.w, r.h, 6, Ui::surface());
    tft.drawRoundRect(r.x, r.y, r.w, r.h, 6, EMPTY_TARGET);
    const int16_t cy = static_cast<int16_t>(r.y + r.h / 2);
    if (stacked) {
        /* A portrait tile: the outline over the word "target", or the words
         * alone -- under the filled shape once it is matched. */
        const int16_t cx = static_cast<int16_t>(r.x + r.w / 2);
        tft.setTextDatum(MC_DATUM);
        if (level.target == SC::Target::Outline) {
            drawShape(tft, round_.shapes[item], cx, static_cast<int16_t>(r.y + 19), 13,
                      matched ? roundColour(round_.colours[item]) : TFT_DARKGREY, matched,
                      round_.turns[item]);
            tft.setTextColor(Ui::muted(), Ui::surface());
            tft.drawString(tr("target"), cx, static_cast<int16_t>(r.y + 43), Ui::Type::Caption);
        } else {
            char text[72];
            SC::targetText(round_, item, text, sizeof(text), Lang::tr, shapeWord);
            int16_t textY = cy;
            if (matched) {
                drawShape(tft, round_.shapes[item], cx, static_cast<int16_t>(r.y + 17), 11,
                          roundColour(round_.colours[item]), true);
                textY = static_cast<int16_t>(r.y + 41);
            }
            const uint8_t font = tft.textWidth(text, 2) <= r.w - 8 ? 2 : 1;
            tft.setTextColor(Ui::text(), Ui::surface());
            tft.drawString(text, cx, textY, font);
        }
        tft.setTextDatum(TL_DATUM);
        return;
    }
    if (level.target == SC::Target::Outline) {
        drawShape(tft, round_.shapes[item], r.x + 28, cy, 13,
                  matched ? roundColour(round_.colours[item]) : TFT_DARKGREY, matched,
                  round_.turns[item]);
        tft.setTextColor(Ui::muted(), Ui::surface());
        tft.setTextDatum(ML_DATUM);
        tft.drawString(tr("target"), r.x + 54, cy, Ui::Type::Text);
    } else {
        char text[72];
        SC::targetText(round_, item, text, sizeof(text), Lang::tr, shapeWord);
        int16_t left = r.x;
        if (matched) {
            drawShape(tft, round_.shapes[item], r.x + 18, cy, 11,
                      roundColour(round_.colours[item]), true);
            left = static_cast<int16_t>(r.x + 32);
        }
        const int16_t width = static_cast<int16_t>(r.x + r.w - left);
        const uint8_t font = tft.textWidth(text, 2) <= width - 8 ? 2 : 1;
        tft.setTextColor(Ui::text(), Ui::surface());
        tft.setTextDatum(MC_DATUM);
        tft.drawString(text, static_cast<int16_t>(left + width / 2), cy, font);
    }
    tft.setTextDatum(TL_DATUM);
}

void ShapeColorGame::drawWin(Ui::Renderer& tft) {
    const Rect c = layoutFor(tft.width(), tft.height()).win;
    const int16_t cx = static_cast<int16_t>(c.x + c.w / 2);
    tft.fillRoundRect(c.x, c.y, c.w, c.h, 8, Ui::panel());
    tft.drawRoundRect(c.x, c.y, c.w, c.h, 8, Ui::success());
    tft.setTextColor(Ui::readOn(Ui::success(), Ui::panel()), Ui::panel());
    tft.setTextDatum(MC_DATUM);
    /* Centred in the card: 18 and 43 rows down the landscape card's 52. */
    const int16_t cy = static_cast<int16_t>(c.y + c.h / 2);
    tft.drawString(wrongs_ == 0 ? tr("Great matching!") : tr("All matched!"), cx,
                   static_cast<int16_t>(cy - 8), Ui::Type::Display);
    char line[SC::LEVEL_LINE_MAX + 1];
    if (climbed_) {
        SC::levelLine(ladder_.level(), line, sizeof(line), Lang::tr);
        tft.setTextColor(Ui::readOn(SELECTED, Ui::panel()), Ui::panel());
    } else {
        snprintf(line, sizeof(line), "%s", tr("Tap for the next round"));
    }
    tft.drawString(line, cx, static_cast<int16_t>(cy + 17), 2);
    tft.setTextDatum(TL_DATUM);
}

void ShapeColorGame::renderDynamic(AppContext& host) {
    Ui::Renderer& tft = host.display();

    if (taps_ != drawnTaps_) {
        drawStats(tft);
        drawnTaps_ = taps_;
    }

    /* A tap changes one left-hand row, or one of each. Repainting the pair
     * that moved is about an eighth of what this screen used to redraw for
     * every press. */
    for (uint8_t i = 0; i < 4; ++i) {
        const uint8_t state = choiceState(i);
        if (state != drawnChoice_[i]) {
            drawChoice(tft, i);
            drawnChoice_[i] = state;
        }
    }
    for (uint8_t i = 0; i < 4; ++i) {
        const uint8_t state = matched_[round_.targetOrder[i]] ? 1 : 0;
        if (state != drawnTarget_[i]) {
            drawTarget(tft, i);
            drawnTarget_[i] = state;
        }
    }

    /* The card goes on TOP of the rows, so it is drawn after them and needs no
     * erase: the only thing that takes it away is a new round, which repaints
     * the screen whole. */
    if (allMatched() && !drawnWin_) {
        drawWin(tft);
        drawnWin_ = true;
    }
}
