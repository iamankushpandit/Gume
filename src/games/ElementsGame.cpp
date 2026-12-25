// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#include "ElementsGame.h"
#include "ElementData.h"
#include "ui/Lang.h"
#include "engine/AppRegistry.h"

#include <cstdio>
#include <cstring>

using Lang::tr;

/*
 * Shell and chart. The quiz and the level tab live in ElementsQuiz.cpp, the
 * groups (the corner panel and the picker) in ElementsGroups.cpp, and the
 * element card with its atom in ElementsCard.cpp -- one class, four
 * translation units, because in one piece this runs past the ~600 line
 * ceiling CLAUDE.md sets.
 */

namespace {

/* NVS key for the pinned level. Plain name: Board::scopedKey() makes it
 * per-profile without this screen knowing about profiles at all. */
constexpr char TIER_KEY[] = "elemTier";

/* ---- chart geometry -------------------------------------------------------
 *
 * 18 columns have to fit 320px, which is 17px each: a 16px cell and a 1px
 * gutter, starting at x=7 so the 2px left over is split evenly.
 *
 * Vertically the chart is nine rows, not seven -- rows 8 and 9 are the
 * lanthanide and actinide strips every wall chart lifts out from under periods
 * 6 and 7. Nine rows at a 15px step plus the 6px break clears the bottom of
 * the screen with room for the score line, and 14px is still tall enough for
 * a font 1 symbol with a pixel of air above and below.
 *
 * A 16x14 cell is well under the 30px touch minimum, which is exactly why
 * neither tab commits on a single tap. See update().
 *
 * TWO LAYOUTS, ONE PER CANVAS (Game::playsInPortrait()). Landscape is the one
 * described above, number for number. Portrait (240x320) keeps the real
 * chart -- all 18 columns, because a chart with its columns cut or turned
 * teaches the wrong places, and where things live is what Explore is for.
 * At 240px that is a 13px pitch, a 12px cell: a font 1 symbol is two 6px
 * characters, so it still fits, with no air. What portrait gives back is
 * height: a 20px row and an 18px cell, so a cell is about the area of
 * landscape's (12x18 against 16x14), narrower and taller, and the same
 * two-tap select-then-open means a miss costs nothing. The rest uses the
 * height too: a two-line question strip, taller answer buttons, a taller
 * Level picker that says what each level means on a line of its own, and a
 * card stacked down the screen.
 *
 * Every draw and every hit test asks layoutFor() with the canvas it has now,
 * so a device turned mid-question redraws the same question, the same
 * selection and the same card the other way up. */
struct Layout {
    int16_t stripY, stripH;                       // the prompt / selection strip
    int16_t tableX0, colStep, cellW;              // chart columns
    int16_t tableY0, rowStep, cellH, fBlockGap;   // chart rows
    int16_t optionY, optionStep, optionH;         // quiz answers
    int16_t levelY, levelStep, levelH;            // Level picker
    int16_t cardButtonY;                          // Quiz me / Back
    int16_t scoreY;                               // score line, FindIt hint
    int16_t levelLineY;                           // the Level tab's last line
};

constexpr int16_t CARD_BUTTON_H = 34;

constexpr Layout layoutFor(int16_t w, int16_t h) {
    return h > w
        ? Layout{56, 40,
                 3, 13, 12,
                 104, 20, 18, 8,
                 104, 48, 40,
                 104, 50, 44,
                 276,
                 302,
                 304}
        : Layout{56, 26,
                 7, 17, 16,
                 84, 15, 14, 6,
                 90, 34, 30,
                 88, 34, 32,
                 198,
                 228,
                 230};
}

constexpr int16_t rowY(const Layout& l, uint8_t row) {
    return row <= 7 ? static_cast<int16_t>(l.tableY0 + (row - 1) * l.rowStep)
                    : static_cast<int16_t>(l.tableY0 + (row - 1) * l.rowStep + l.fBlockGap);
}

/* Held for both canvases: the chart's 18 columns inside the width, a font 1
 * symbol (two 6px characters) inside a cell, the strip clear of the ring a
 * selected cell draws in its gutter, the last row, the last answer and the
 * last level clear of the line below them, and the card's buttons on the
 * canvas. */
constexpr Layout LAND = layoutFor(GAME_CANVAS_WIDTH, GAME_CANVAS_HEIGHT);
constexpr Layout PORT = layoutFor(GAME_CANVAS_HEIGHT, GAME_CANVAS_WIDTH);
static_assert(LAND.tableX0 + 17 * LAND.colStep + LAND.cellW <= GAME_CANVAS_WIDTH &&
                  PORT.tableX0 + 17 * PORT.colStep + PORT.cellW <= GAME_CANVAS_HEIGHT,
              "the chart's 18 columns would leave the canvas");
static_assert(LAND.cellW >= 12 && PORT.cellW >= 12 && PORT.cellH >= 10,
              "a cell is too small for a two-letter symbol");
static_assert(LAND.stripY + LAND.stripH <= LAND.tableY0 - 2 && PORT.stripY + PORT.stripH <= PORT.tableY0 - 2,
              "the strip would run into the chart's selection ring");
static_assert(rowY(LAND, 9) + LAND.cellH < LAND.scoreY && rowY(PORT, 9) + PORT.cellH < PORT.scoreY,
              "the chart's last row would run into the line below it");
static_assert(LAND.optionY + 3 * LAND.optionStep + LAND.optionH < LAND.scoreY &&
                  PORT.optionY + 3 * PORT.optionStep + PORT.optionH < PORT.scoreY,
              "the fourth answer would run into the score line");
static_assert(LAND.stripY + LAND.stripH < LAND.optionY && PORT.stripY + PORT.stripH < PORT.optionY &&
                  LAND.stripY + LAND.stripH < LAND.levelY && PORT.stripY + PORT.stripH < PORT.levelY,
              "an answer or a level would run into the strip");
static_assert(LAND.levelY + 3 * LAND.levelStep + LAND.levelH < LAND.levelLineY &&
                  PORT.levelY + 3 * PORT.levelStep + PORT.levelH < PORT.levelLineY,
              "the last level would run into the level line");
static_assert(LAND.scoreY + 12 <= GAME_CANVAS_HEIGHT && PORT.levelLineY + 12 <= GAME_CANVAS_WIDTH &&
                  LAND.cardButtonY + CARD_BUTTON_H <= GAME_CANVAS_HEIGHT &&
                  PORT.cardButtonY + CARD_BUTTON_H <= GAME_CANVAS_WIDTH - 6,
              "a bottom line or the card's buttons would leave the canvas");

}  // namespace

const char* ElementsGame::title() const {
    return elementsAppMetadata().screenTitle != nullptr
        ? elementsAppMetadata().screenTitle
        : elementsAppMetadata().title;
}

uint16_t ElementsGame::categoryColor(uint8_t category) {
    /* Ten families, ten tints, from the one table the legend and its test
     * read (ElementGroups.h). Through Ui::rgb rather than RGB565 literals for
     * the reason LauncherIcons.cpp gives: a hand-packed literal in a comment
     * claiming to be a colour was, once, simply not that colour. */
    const ElementGroups::Rgb c = ElementGroups::familyTint(category);
    return Ui::rgb(c.r, c.g, c.b);
}

// ---- geometry --------------------------------------------------------------

Rect ElementsGame::tabRect(int16_t w, uint8_t index) {
    const int16_t third = static_cast<int16_t>(w / 3);
    const int16_t x = static_cast<int16_t>(index * third);
    const int16_t width = (index == 2) ? static_cast<int16_t>(w - 2 * third) : third;
    return Rect{x, 30, width, 22};
}

Rect ElementsGame::stripRect(int16_t w, int16_t h) {
    const Layout l = layoutFor(w, h);
    return Rect{6, l.stripY, static_cast<int16_t>(w - 12), l.stripH};
}

Rect ElementsGame::cellRect(int16_t w, int16_t h, uint8_t col, uint8_t row) {
    const Layout l = layoutFor(w, h);
    return Rect{static_cast<int16_t>(l.tableX0 + (col - 1) * l.colStep),
                rowY(l, row), l.cellW, l.cellH};
}

Rect ElementsGame::optionRect(int16_t w, int16_t h, uint8_t index, uint8_t count) {
    /* Three options get the same slots as four, minus the last one, so the
     * state question does not shuffle the buttons under a player's finger
     * relative to every other question. */
    (void)count;
    /* Four at a 34px pitch end at y=222, clear of the score line at 228;
     * at 36 the fourth reached 229 and the score's clear took its bottom. */
    const Layout l = layoutFor(w, h);
    return Rect{10, static_cast<int16_t>(l.optionY + index * l.optionStep),
                static_cast<int16_t>(w - 20), l.optionH};
}

Rect ElementsGame::levelRect(int16_t w, int16_t h, uint8_t index) {
    const Layout l = layoutFor(w, h);
    const int16_t x = h > w ? 10 : 14;
    return Rect{x, static_cast<int16_t>(l.levelY + index * l.levelStep),
                static_cast<int16_t>(w - 2 * x), l.levelH};
}

Rect ElementsGame::cardQuizRect(int16_t w, int16_t h) {
    return Rect{10, layoutFor(w, h).cardButtonY, static_cast<int16_t>((w - 30) / 2), CARD_BUTTON_H};
}

Rect ElementsGame::cardBackRect(int16_t w, int16_t h) {
    const int16_t half = static_cast<int16_t>((w - 30) / 2);
    return Rect{static_cast<int16_t>(w - 10 - half), layoutFor(w, h).cardButtonY, half, CARD_BUTTON_H};
}

int16_t ElementsGame::hintLineY(int16_t w, int16_t h) {
    return layoutFor(w, h).scoreY;
}

int16_t ElementsGame::levelLineY(int16_t w, int16_t h) {
    return layoutFor(w, h).levelLineY;
}

uint8_t ElementsGame::cellHit(int16_t w, int16_t h, int16_t x, int16_t y) {
    const Layout l = layoutFor(w, h);
    for (uint8_t row = 1; row <= 9; ++row) {
        const int16_t top = rowY(l, row);
        if (y < top - 3 || y >= top + l.cellH + 3) continue;
        if (x < l.tableX0 - 2) return 0xFF;
        const int16_t col = static_cast<int16_t>((x - l.tableX0) / l.colStep + 1);
        if (col < 1 || col > 18) return 0xFF;
        return elementAtCell(static_cast<uint8_t>(col), row);
    }
    return 0xFF;
}

// ---- level -----------------------------------------------------------------

uint8_t ElementsGame::quizLevel() const {
    if (tierPin_ >= 1 && tierPin_ <= 3) return static_cast<uint8_t>(tierPin_ * 3);
    return ladder_.level();
}

uint8_t ElementsGame::activeTier() const {
    return ElementsCourse::tierFor(quizLevel());
}

// ---- lifecycle -------------------------------------------------------------

void ElementsGame::begin(AppContext& host) {
    ladder_.start(ElementsCourse::LEVEL_COUNT, host.courseLevel());
    deckTier_ = 0;
    announce_ = false;
    const uint32_t pin = host.getScore(TIER_KEY, 0);
    tierPin_ = pin <= 3 ? static_cast<uint8_t>(pin) : 0;

    tab_       = Tab::Explore;
    score_     = 0;
    streak_    = 0;
    cardOpen_  = false;
    pickerOpen_ = false;
    group_     = ElementGroups::NONE;
    atomDrawn_ = false;
    selected_  = 0xFF;
    lastSelected_ = 0xFF;
    forcedElement_ = -1;
    nextQuestion();
    markFullDirty();
}

/* Points scored are a quiz under way. Without them it is a place -- a tab, a
 * square picked, a card being read -- and the tabs and Back leave any of it.
 * The bare chart with nothing picked is where begin() starts anyway. */
Game::Keep ElementsGame::keepsGame() const {
    if (score_ > 0) return Keep::Ask;
    if (tab_ != Tab::Explore || cardOpen_ || pickerOpen_ || selected_ < ELEMENT_COUNT ||
        group_ != ElementGroups::NONE) {
        return Keep::Quietly;
    }
    return Keep::No;
}

/* An answer being shown keeps the rest of its moment, after the repaint. */
void ElementsGame::resume(AppContext& host, uint32_t awayMs) {
    (void)host;
    movedOn(revealUntilMs_, awayMs);
}

// ---- update ----------------------------------------------------------------

void ElementsGame::update(AppContext& host, const TouchPoint& touch) {
    const int16_t w = host.display().width();
    const int16_t h = host.display().height();

    if (revealUntilMs_ != 0 && millis() > revealUntilMs_) {
        nextQuestion();
        return;
    }

    /* The atom's electrons move on their own clock: a partial repaint of the
     * ones whose turn it is, never the card (stepAtom()). */
    if (cardOpen_ && atomDrawn_ && millis() - atomFrameMs_ >= ATOM_FRAME_MS) {
        markDirty();
    }

    if (!touch.justPressed) return;

    if (pickerOpen_) {
        updatePicker(host, touch);
        return;
    }

    /* The card covers the tab strip, so it gets first refusal on every touch.
     * Otherwise a tap meant for "Back" could land on a tab underneath it. */
    if (cardOpen_) {
        if (cardQuizRect(w, h).contains(touch.x, touch.y, TOUCH_HIT_SLOP)) {
            forcedElement_ = static_cast<int16_t>(selected_);
            cardOpen_ = false;
            atomDrawn_ = false;
            tab_ = Tab::Quiz;
            nextQuestion();
            markFullDirty();
            return;
        }
        if (cardBackRect(w, h).contains(touch.x, touch.y, TOUCH_HIT_SLOP)) {
            cardOpen_ = false;
            atomDrawn_ = false;
            markFullDirty();
        }
        return;
    }

    for (uint8_t i = 0; i < 3; ++i) {
        if (!tabRect(w, i).contains(touch.x, touch.y, TOUCH_HIT_SLOP)) continue;
        const Tab wanted = static_cast<Tab>(i);
        if (wanted != tab_) {
            tab_ = wanted;
            markFullDirty();
        }
        return;
    }

    switch (tab_) {
        case Tab::Explore: {
            /* No slop: the panel sits among squares, and a press on the edge
             * of one beside it is that square's. */
            if (gapRect(w, h).contains(touch.x, touch.y)) {
                pickerOpen_ = true;
                markFullDirty();
                return;
            }
            if (stripRect(w, h).contains(touch.x, touch.y, TOUCH_HIT_SLOP)) {
                if (selected_ < ELEMENT_COUNT) {
                    cardOpen_ = true;
                    host.beepOk();
                    markFullDirty();
                }
                return;
            }
            const uint8_t hit = cellHit(w, h, touch.x, touch.y);
            if (hit == 0xFF || hit == selected_) return;
            /* Two-step: the first tap only moves the selection, because a
             * 16x14 square is smaller than a fingertip and an accidental open
             * would be a screen change the player did not ask for. */
            lastSelected_ = selected_;
            selected_ = hit;
            markDirty();
            return;
        }
        case Tab::Quiz:
            updateQuiz(host, touch);
            return;
        case Tab::Level:
            updateLevel(host, touch);
            return;
    }
}

// ---- chart -----------------------------------------------------------------

void ElementsGame::drawCell(Ui::Renderer& tft, uint8_t index, CellStyle style) {
    if (index >= ELEMENT_COUNT) return;
    const ElementFact& e = ELEMENTS[index];
    const Rect r = cellRect(tft.width(), tft.height(), e.col, e.row);

    uint16_t fill = categoryColor(e.category);
    switch (style) {
        case CellStyle::Dimmed:
            /* Out of the group lit up, or of the current quiz level: still
             * legible, still tappable, just visibly not what is being looked
             * at. The fill is the family's own colour most of the way to the
             * background -- so it still says which family, and it recedes on
             * a light theme as on a dark one, which a darker shade did not --
             * and the symbol the theme's muted ink. */
            fill = Ui::mix(fill, Ui::bg(), 72);
            break;
        case CellStyle::Correct: fill = Ui::success(); break;
        case CellStyle::Wrong:   fill = Ui::error(); break;
        default: break;
    }
    const uint16_t ink = style == CellStyle::Dimmed ? Ui::muted() : Ui::onFill(fill);

    tft.fillRect(r.x, r.y, r.w, r.h, fill);
    if (style == CellStyle::Selected || style == CellStyle::Pending) {
        // A ring in the gutter, so highlighting never eats the symbol.
        const uint16_t edge = (style == CellStyle::Pending) ? Ui::warning() : Ui::text();
        tft.drawRect(r.x - 1, r.y - 1, r.w + 2, r.h + 2, edge);
        tft.drawRect(r.x, r.y, r.w, r.h, edge);
        /* A third pixel where the symbol leaves it one, so the ring stands
         * out from the line round a family, which is one pixel in its colour. */
        if (r.w >= 16) tft.drawRect(r.x + 1, r.y + 1, r.w - 2, r.h - 2, edge);
    } else {
        /* An outline in the cell's own colour, so nothing on the panel
         * changes: a fill and an outline of one rectangle is what the d-pad's
         * selector stops at, and every square on the chart is pressed. */
        tft.drawRect(r.x, r.y, r.w, r.h, fill);
    }

    /* The ring of the square picked is where a mark would be, and wins. */
    const ElementMarks::Shape mark = style == CellStyle::Selected ? ElementMarks::Shape::None : markOf(e);
    drawCellText(tft, e, r, ink, fill, mark);
    /* After the letters, whose background would bite it. A dimmed square's
     * ink is the muted one. */
    drawMark(tft, r, mark, Ui::seenOn(ink, fill));
}

/* Lit on Explore is the group's to say; anywhere else, and on Explore with
 * no group, the quiz level's, as it always was. The quiz never dims by
 * group: "find Neon" with the noble gases lit would answer itself. */
ElementsGame::CellStyle ElementsGame::restingStyle(uint8_t index) const {
    if (tab_ == Tab::Explore && group_ != ElementGroups::NONE) {
        return lit(index) ? CellStyle::Normal : CellStyle::Dimmed;
    }
    return ELEMENTS[index].tier > activeTier() ? CellStyle::Dimmed : CellStyle::Normal;
}

void ElementsGame::drawCellResting(Ui::Renderer& tft, uint8_t index) {
    if (index >= ELEMENT_COUNT) return;
    drawCell(tft, index, restingStyle(index));
}

/* The ring of a square picked stands in the gutter round it, which the square
 * does not cover: without this a thin line of it stayed behind. Only for a
 * square whose ring goes away, before the next one is drawn, because the
 * gutter is a neighbour's too. */
void ElementsGame::drawCellUnringed(Ui::Renderer& tft, uint8_t index) {
    if (index >= ELEMENT_COUNT) return;
    drawGutter(tft, index);
    drawCellResting(tft, index);
}

/* The boundary between the families, as a printed chart has it, on Explore
 * alone. A square draws its share of every gap round it, corners included,
 * and its neighbours would draw the same, so any one of them brings the line
 * back whole. The two rows lifted out below the chart stand on their own. */
void ElementsGame::drawGutter(Ui::Renderer& tft, uint8_t index) const {
    const ElementFact& e = ELEMENTS[index];
    const Layout l = layoutFor(tft.width(), tft.height());
    const Rect r = cellRect(tft.width(), tft.height(), e.col, e.row);
    ElementMarks::Around a{};
    for (int8_t dy = -1; dy <= 1; ++dy) {
        for (int8_t dx = -1; dx <= 1; ++dx) {
            const uint8_t row = static_cast<uint8_t>(e.row + dy);
            const uint8_t near = (row > 7) == (e.row > 7)
                ? elementAtCell(static_cast<uint8_t>(e.col + dx), row) : 0xFF;
            a.at[dy + 1][dx + 1] = near < ELEMENT_COUNT ? ELEMENTS[near].category : ElementMarks::NOBODY;
        }
    }
    const bool lines = tab_ == Tab::Explore;
    const uint16_t line = Ui::text();
    const uint8_t edge = lines ? ElementMarks::edges(a) : 0;
    /* In the panel's own pixels, from square to square: stretched to a panel,
     * a gap of one is one pixel here and two there, and upright it is two
     * down the chart. So the line is the gap's first pixels, as many
     * everywhere, and what is over stays a gap; then it is one thickness and
     * every corner closes. */
    Ui::Renderer& out = *tft.physicalRenderer();
    int16_t x[3], y[3], w[3], h[3];
    for (int8_t i = 0; i < 3; ++i) {
        x[i] = static_cast<int16_t>(r.x + (i - 1) * l.colStep);
        y[i] = static_cast<int16_t>(r.y + (i - 1) * l.rowStep);
        w[i] = r.w;
        h[i] = r.h;
        tft.toPanel(x[i], y[i], w[i], h[i]);
    }
    const int16_t whole = static_cast<int16_t>(tft.imageScale());
    const int16_t thick = whole > 1 ? whole : 1;
    for (uint8_t far = 0; far < 2; ++far) {
        const int16_t gy = static_cast<int16_t>(y[far] + h[far]);
        const int16_t gh = static_cast<int16_t>(y[far + 1] - gy);
        const int16_t lh = gh < thick ? gh : thick;
        const int16_t gx = static_cast<int16_t>(x[far] + w[far]);
        const int16_t gw = static_cast<int16_t>(x[far + 1] - gx);
        out.fillRect(x[1], gy, w[1], gh, Ui::bg());
        out.fillRect(gx, y[1], gw, h[1], Ui::bg());
        if (edge & (far ? ElementMarks::BOTTOM : ElementMarks::TOP)) out.fillRect(x[1], gy, w[1], lh, line);
        if (edge & (far ? ElementMarks::RIGHT : ElementMarks::LEFT)) {
            out.fillRect(gx, y[1], gw < thick ? gw : thick, h[1], line);
        }
        for (uint8_t right = 0; right < 2; ++right) {
            const int16_t cx = static_cast<int16_t>(x[right] + w[right]);
            const int16_t cw = static_cast<int16_t>(x[right + 1] - cx);
            const int16_t lw = cw < thick ? cw : thick;
            out.fillRect(cx, gy, cw, gh, Ui::bg());
            if (!lines || !ElementMarks::corner(a, right, far)) continue;
            const bool down = a.at[far + 1][right] != a.at[far + 1][right + 1];
            const bool on = a.at[far][right + 1] != a.at[far + 1][right + 1];
            out.fillRect(cx, gy, lw, down ? gh : lh, line);
            if (on) out.fillRect(cx, gy, cw, lh, line);
        }
    }
}

/* The same lines for the whole chart, on a panel just cleared: the gaps are
 * already the background and each line is one rectangle, thirty in all where
 * drawGutter() for every square was 1,710, each a window of its
 * own over SPI. Same pixels, or a square picked would move the line. */
void ElementsGame::drawLines(Ui::Renderer& tft) {
    ElementMarks::Grid grid;
    memset(&grid, ElementMarks::NOBODY, sizeof(grid));
    for (uint8_t i = 0; i < ELEMENT_COUNT; ++i) {
        const ElementFact& e = ELEMENTS[i];
        grid.at[ElementMarks::gridRow(e.row)][e.col] = e.category;
    }
    const Layout l = layoutFor(tft.width(), tft.height());
    const int16_t whole = static_cast<int16_t>(tft.imageScale());
    const int16_t thick = whole > 1 ? whole : 1;
    /* The gap after a column, or after a row of the grid: where its line
     * starts and how thick it is, in the panel's own pixels. */
    struct Gap { int16_t at, thick; };
    const auto gapAfter = [&](bool down, uint8_t i) {
        const int16_t fromX = static_cast<int16_t>(l.tableX0 + (i - 1) * l.colStep);
        const int16_t fromY = static_cast<int16_t>(i <= 7 ? rowY(l, 1) + (i - 1) * l.rowStep
                                                          : rowY(l, 8) + (i - 9) * l.rowStep);
        int16_t x = fromX, y = fromY, w = l.cellW, h = l.cellH;
        tft.toPanel(x, y, w, h);
        const int16_t at = static_cast<int16_t>(down ? x + w : y + h);
        x = static_cast<int16_t>(fromX + l.colStep);
        y = static_cast<int16_t>(fromY + l.rowStep);
        w = l.cellW;
        h = l.cellH;
        tft.toPanel(x, y, w, h);
        const int16_t room = static_cast<int16_t>((down ? x : y) - at);
        return Gap{at, room < thick ? room : thick};
    };
    Ui::Renderer& out = *tft.physicalRenderer();
    const uint16_t line = Ui::text();
    ElementMarks::lines(grid, [&](bool down, uint8_t gap, uint8_t first, uint8_t last) {
        const Gap across = gapAfter(down, gap);
        const int16_t from = gapAfter(!down, static_cast<uint8_t>(first - 1)).at;
        const Gap end = gapAfter(!down, last);
        const int16_t length = static_cast<int16_t>(end.at + end.thick - from);
        if (down) out.fillRect(across.at, from, across.thick, length, line);
        else out.fillRect(from, across.at, length, across.thick, line);
    });
}

void ElementsGame::drawTable(Ui::Renderer& tft, bool full) {
    if (!full) return;
    if (tab_ == Tab::Explore) drawLines(tft);
    for (uint8_t i = 0; i < ELEMENT_COUNT; ++i) {
        drawCell(tft, i, restingStyle(i));
    }
    /* The two dashes that stand for the strips lifted out of periods 6 and 7.
     * Without them the f-block rows look like a separate table. */
    tft.setTextDatum(MC_DATUM);
    tft.setTextColor(Ui::muted(), Ui::bg());
    for (uint8_t row = 6; row <= 7; ++row) {
        const Rect r = cellRect(tft.width(), tft.height(), 3, row);
        tft.drawString("*", r.x + r.w / 2, r.y + r.h / 2, 1);
    }
    tft.setTextDatum(TL_DATUM);
}

void ElementsGame::drawStrip(Ui::Renderer& tft, const char* text, uint16_t ink) {
    const Rect r = stripRect(tft.width(), tft.height());
    tft.fillRoundRect(r.x, r.y, r.w, r.h, 5, Ui::surface());
    tft.drawRoundRect(r.x, r.y, r.w, r.h, 5, Ui::outline());
    tft.setTextColor(Ui::readOn(ink, Ui::surface()), Ui::surface());
    tft.setTextDatum(MC_DATUM);
    /* Font 2 where it fits, font 1 where it does not. The fact prompts are the
     * long ones and they are the reason this is measured rather than assumed. */
    const bool fits2 = tft.textWidth(text, 2) <= r.w - 12;
    if (fits2 || r.h < 36) {
        tft.drawString(text, r.x + r.w / 2, r.y + r.h / 2, fits2 ? 2 : 1);
        tft.setTextDatum(TL_DATUM);
        return;
    }
    /* Portrait's strip is narrower and two lines tall: a prompt of up to 49
     * characters (the course's own cap, tested) is 294px at font 1, which no
     * single line of it holds. Two lines of font 2 where they hold it, two of
     * font 1 where they do not -- 2 x 36 characters, past any prompt. */
    char lines[2][Ui::WRAP_LINE_MAX];
    const int16_t textW = static_cast<int16_t>(r.w - 12);
    uint8_t font = 2;
    uint8_t needed = Ui::wrapLines(tft, text, textW, font, lines, 2);
    if (needed > 2) {
        font = 1;
        needed = Ui::wrapLines(tft, text, textW, font, lines, 2);
    }
    const uint8_t shown = needed < 2 ? needed : 2;
    const int16_t lineH = max<int16_t>(font == 2 ? 17 : 11, Lang::lineHeight(font));
    int16_t y = static_cast<int16_t>(r.y + (r.h - shown * lineH) / 2 + lineH / 2);
    for (uint8_t i = 0; i < shown; ++i) {
        tft.drawString(lines[i], r.x + r.w / 2, y, font);
        y = static_cast<int16_t>(y + lineH);
    }
    tft.setTextDatum(TL_DATUM);
}

// ---- explore ---------------------------------------------------------------

void ElementsGame::renderExplore(AppContext& host) {
    Ui::Renderer& tft = host.display();

    if (needsFullRender()) {
        drawTable(tft, true);
        drawGapPanel(tft);
        drawMarkKey(tft);
    } else if (lastSelected_ != selected_) {
        /* Moving the selection is two cells of work, not 118. Repainting the
         * whole chart at 27fps would be ~20ms of SPI for a one-square move.
         * The corner panel names the family picked, so it follows. */
        drawCellUnringed(tft, lastSelected_);
        if (group_ == ElementGroups::NONE) drawGapPanel(tft);
    }
    if (selected_ < ELEMENT_COUNT) {
        drawCell(tft, selected_, CellStyle::Selected);
    }
    lastSelected_ = selected_;

    char buf[192];
    if (selected_ >= ELEMENT_COUNT) {
        snprintf(buf, sizeof(buf), "%s", tr("Tap any square to explore"));
        drawStrip(tft, buf, Ui::muted());
    } else {
        const ElementFact& e = ELEMENTS[selected_];
        snprintf(buf, sizeof(buf), tr("%s  %s  %u  -  tap here"), e.symbol, tr(e.name),
                 static_cast<unsigned>(e.z));
        drawStrip(tft, buf, Ui::text());
    }
}

// ---- render ----------------------------------------------------------------

void ElementsGame::render(AppContext& host) {
    Ui::Renderer& tft = host.display();
    const int16_t w = tft.width();

    if (cardOpen_) {
        renderCard(host);
        return;
    }
    if (pickerOpen_) {
        renderPicker(host);
        return;
    }

    if (needsFullRender()) {
        Ui::clear(tft);
        host.drawTopBar(title());
        const Rect explore = tabRect(w, 0);
        const Rect quiz    = tabRect(w, 1);
        const Rect level   = tabRect(w, 2);
        Ui::drawTab(tft, explore, tr("Explore"), tab_ == Tab::Explore);
        Ui::drawTab(tft, quiz,    tr("Quiz"),    tab_ == Tab::Quiz);
        Ui::drawTab(tft, level,   tr("Level"),   tab_ == Tab::Level);
        const Rect& active = tab_ == Tab::Explore ? explore
                           : tab_ == Tab::Quiz    ? quiz : level;
        Ui::drawTabBaseline(tft, 52, 0, w, active);
    }

    switch (tab_) {
        case Tab::Explore: renderExplore(host); break;
        case Tab::Quiz:    renderQuiz(host);    break;
        case Tab::Level:   renderLevel(host);   break;
    }

    /* Not under "Find it": the line below the chart is that question's
     * confirm hint, and the score used to be printed over it. */
    if (tab_ == Tab::Quiz && !questionUsesTable()) {
        char buf[96];
        tft.setTextColor(Ui::readOn(announce_ ? Ui::success() : Ui::muted(), Ui::bg()), Ui::bg());
        tft.setTextDatum(TL_DATUM);
        if (announce_) {
            ElementsCourse::levelLine(quizLevel(), buf, sizeof(buf), Lang::tr);   // a step up
        } else {
            snprintf(buf, sizeof(buf), tr("%u pts  x%u"), static_cast<unsigned>(score_),
                     static_cast<unsigned>(streak_));
        }
        const int16_t scoreY = hintLineY(w, tft.height());
        tft.fillRect(8, scoreY, static_cast<int16_t>(w - 16), 12, Ui::bg());
        tft.drawString(buf, 8, scoreY, 1);
        /* How far the next level is -- on Auto only: a level picked on the
         * Level tab stands still. */
        if (tierPin_ == 0) {
            const int16_t from = static_cast<int16_t>(8 + tft.textWidth(buf, Ui::Type::Caption) + 8);
            const int16_t dots = max<int16_t>(from, static_cast<int16_t>(w - 10 - LevelGoal::ROW_W));
            goal_.forget();
            goal_.draw(tft, ladder_, announce_, Rect{dots, static_cast<int16_t>(scoreY - 1),
                                                     static_cast<int16_t>(w - 6 - dots), 10});
            if (!announce_) {
                LevelGoal::line(tft, ladder_, Rect{from, static_cast<int16_t>(scoreY - 1),
                                                   static_cast<int16_t>(dots - 8 - from), 10}, Ui::Type::Caption);
            }
        }
    }
}

#if GUME_HAS_NAV_KEYS
/* The ring crosses the symbol on a 16x14 square, so the square is drawn again. */
bool ElementsGame::repaintUnderRing(AppContext& host, const Rect& box) {
    if (tab_ != Tab::Explore || cardOpen_ || pickerOpen_) return false;
    const Rect gap = gapRect(host.display().width(), host.display().height());
    if (gap.x == box.x && gap.y == box.y) {
        drawGapPanel(host.display());
        return true;
    }
    for (uint8_t i = 0; i < ELEMENT_COUNT; ++i) {
        const Rect r = cellRect(host.display().width(), host.display().height(),
                                ELEMENTS[i].col, ELEMENTS[i].row);
        if (r.x != box.x || r.y != box.y) continue;
        if (i == selected_) {
            drawCell(host.display(), i, CellStyle::Selected);
        } else {
            drawCellResting(host.display(), i);
        }
        return true;
    }
    return false;
}
#endif
