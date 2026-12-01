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
#include "engine/AppRegistry.h"

#include <cstdio>
#include <cstring>

/*
 * Shell, chart and element card. The quiz and the level tab live in
 * ElementsQuiz.cpp -- one class, two translation units, because in one piece
 * this runs past the ~600 line ceiling CLAUDE.md sets.
 */

namespace {

constexpr AppScoreInfo ELEMENTS_SCORE = {
    "elements", "Elements", "elemBest", "pts", false
};

constexpr AppMetadata ELEMENTS_METADATA = {
    "elements",
    "Elements",
    nullptr,
    "Periodic table.",
    "Elements",
    "Explore the periodic table.",
    &ELEMENTS_SCORE,
    LauncherIcon::Elements,
    30,
    true,
};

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

/* Ink drawn on top of a category fill. Every fill below is a light tint, so
 * one near-black works on all of them in both themes -- which is the point:
 * the chart reads the same whichever theme the device is in. */
uint16_t cellInk() { return Ui::rgb(20, 26, 36); }

}  // namespace

const AppMetadata& elementsAppMetadata() {
    return ELEMENTS_METADATA;
}

const char* ElementsGame::title() const {
    return elementsAppMetadata().screenTitle != nullptr
        ? elementsAppMetadata().screenTitle
        : elementsAppMetadata().title;
}

uint16_t ElementsGame::categoryColor(uint8_t category) {
    /* Ten families, ten tints. Through Ui::rgb rather than RGB565 literals for
     * the reason LauncherIcons.cpp gives: a hand-packed literal in a comment
     * claiming to be a colour was, once, simply not that colour. */
    switch (category) {
        case ELEM_ALKALI:         return Ui::rgb(255, 122,  92);
        case ELEM_ALKALINE_EARTH: return Ui::rgb(255, 190,  84);
        case ELEM_TRANSITION:     return Ui::rgb(166, 182, 204);
        case ELEM_METAL:          return Ui::rgb(126, 206, 194);
        case ELEM_METALLOID:      return Ui::rgb(192, 164, 244);
        case ELEM_NONMETAL:       return Ui::rgb(126, 220, 146);
        case ELEM_HALOGEN:        return Ui::rgb(248, 226, 112);
        case ELEM_NOBLE:          return Ui::rgb(134, 184, 255);
        case ELEM_RARE_EARTH:     return Ui::rgb(242, 154, 202);
        case ELEM_RADIOACTIVE:    return Ui::rgb(214, 136, 154);
        default:                  return Ui::rgb(180, 180, 180);
    }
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
    selected_  = 0xFF;
    lastSelected_ = 0xFF;
    forcedElement_ = -1;
    wrappedFor_ = 0xFF;
    nextQuestion();
    markFullDirty();
}

/* Points scored are a quiz under way. Without them it is a place -- a tab, a
 * square picked, a card being read -- and the tabs and Back leave any of it.
 * The bare chart with nothing picked is where begin() starts anyway. */
Game::Keep ElementsGame::keepsGame() const {
    if (score_ > 0) return Keep::Ask;
    if (tab_ != Tab::Explore || cardOpen_ || selected_ < ELEMENT_COUNT) return Keep::Quietly;
    return Keep::No;
}

/* An answer being shown keeps the rest of its moment, after the repaint. */
void ElementsGame::resume(AppContext& host, uint32_t awayMs) {
    (void)host;
    movedOn(revealUntilMs_, awayMs);
}

// ---- text wrapping ---------------------------------------------------------

void ElementsGame::wrapInto(const char* src, char dst[FACT_LINES][FACT_COLS + 1],
                            uint8_t& lineCount) {
    lineCount = 0;
    for (uint8_t i = 0; i < FACT_LINES; ++i) dst[i][0] = '\0';
    if (src == nullptr) return;

    uint16_t pos = 0;
    const uint16_t len = static_cast<uint16_t>(strlen(src));
    while (pos < len && lineCount < FACT_LINES) {
        uint16_t take = FACT_COLS;
        if (pos + take >= len) {
            take = static_cast<uint16_t>(len - pos);
        } else {
            uint16_t brk = take;
            while (brk > 0 && src[pos + brk] != ' ') --brk;
            if (brk > 0) take = brk;
        }
        memcpy(dst[lineCount], src + pos, take);
        dst[lineCount][take] = '\0';
        ++lineCount;
        pos = static_cast<uint16_t>(pos + take);
        while (pos < len && src[pos] == ' ') ++pos;
    }
}

void ElementsGame::rewrapIfStale() {
    if (selected_ >= ELEMENT_COUNT || wrappedFor_ == selected_) return;
    wrapInto(ELEMENTS[selected_].fact, factLines_, factLineCount_);
    wrappedFor_ = selected_;
}

// ---- update ----------------------------------------------------------------

void ElementsGame::update(AppContext& host, const TouchPoint& touch) {
    const int16_t w = host.display().width();
    const int16_t h = host.display().height();

    if (revealUntilMs_ != 0 && millis() > revealUntilMs_) {
        nextQuestion();
        return;
    }

    if (!touch.justPressed) return;

    /* The card covers the tab strip, so it gets first refusal on every touch.
     * Otherwise a tap meant for "Back" could land on a tab underneath it. */
    if (cardOpen_) {
        if (cardQuizRect(w, h).contains(touch.x, touch.y, TOUCH_HIT_SLOP)) {
            forcedElement_ = static_cast<int16_t>(selected_);
            cardOpen_ = false;
            tab_ = Tab::Quiz;
            nextQuestion();
            markFullDirty();
            return;
        }
        if (cardBackRect(w, h).contains(touch.x, touch.y, TOUCH_HIT_SLOP)) {
            cardOpen_ = false;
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
    uint16_t ink  = cellInk();
    switch (style) {
        case CellStyle::Dimmed:
            /* Out of the current quiz level: still legible, still tappable,
             * just visibly not what is being asked about. Both the fill and
             * the symbol are shades of the family's own colour, so a dimmed
             * cell still says which family it belongs to. */
            ink  = Ui::shade(fill, 155);
            fill = Ui::shade(fill, 38);
            break;
        case CellStyle::Correct: fill = Ui::success(); break;
        case CellStyle::Wrong:   fill = Ui::error(); ink = TFT_WHITE; break;
        default: break;
    }

    tft.fillRect(r.x, r.y, r.w, r.h, fill);
    if (style == CellStyle::Selected || style == CellStyle::Pending) {
        // A ring in the gutter, so highlighting never eats the symbol.
        const uint16_t edge = (style == CellStyle::Pending) ? Ui::warning() : Ui::text();
        tft.drawRect(r.x - 1, r.y - 1, r.w + 2, r.h + 2, edge);
        tft.drawRect(r.x, r.y, r.w, r.h, edge);
    } else {
        /* An outline in the cell's own colour, so nothing on the panel
         * changes: a fill and an outline of one rectangle is what the d-pad's
         * selector stops at, and every square on the chart is pressed. */
        tft.drawRect(r.x, r.y, r.w, r.h, fill);
    }

    tft.setTextDatum(MC_DATUM);
    tft.setTextColor(ink, fill);
    tft.drawString(e.symbol, r.x + r.w / 2, r.y + r.h / 2, 1);
    tft.setTextDatum(TL_DATUM);
}

void ElementsGame::drawCellResting(Ui::Renderer& tft, uint8_t index) {
    if (index >= ELEMENT_COUNT) return;
    drawCell(tft, index, ELEMENTS[index].tier > activeTier() ? CellStyle::Dimmed
                                                             : CellStyle::Normal);
}

void ElementsGame::drawTable(Ui::Renderer& tft, bool full) {
    if (!full) return;
    const uint8_t tier = activeTier();
    for (uint8_t i = 0; i < ELEMENT_COUNT; ++i) {
        drawCell(tft, i, ELEMENTS[i].tier > tier ? CellStyle::Dimmed : CellStyle::Normal);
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
    tft.setTextColor(ink, Ui::surface());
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
    const int16_t lineH = font == 2 ? 17 : 11;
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
    } else if (lastSelected_ != selected_) {
        /* Moving the selection is two cells of work, not 118. Repainting the
         * whole chart at 27fps would be ~20ms of SPI for a one-square move. */
        drawCellResting(tft, lastSelected_);
    }
    if (selected_ < ELEMENT_COUNT) {
        drawCell(tft, selected_, CellStyle::Selected);
    }
    lastSelected_ = selected_;

    char buf[64];
    if (selected_ >= ELEMENT_COUNT) {
        snprintf(buf, sizeof(buf), "Tap any square to explore");
        drawStrip(tft, buf, Ui::muted());
    } else {
        const ElementFact& e = ELEMENTS[selected_];
        snprintf(buf, sizeof(buf), "%s  %s  %u  -  tap here", e.symbol, e.name,
                 static_cast<unsigned>(e.z));
        drawStrip(tft, buf, Ui::text());
    }
}

// ---- element card ----------------------------------------------------------

void ElementsGame::renderCard(AppContext& host) {
    Ui::Renderer& tft = host.display();
    const int16_t w = tft.width();
    if (selected_ >= ELEMENT_COUNT) return;
    const ElementFact& e = ELEMENTS[selected_];

    if (!needsFullRender()) return;   // the card has no moving parts
    const int16_t h = tft.height();

    /* The top bar too: a card is not only ever opened over the chart, which
     * had painted it. Coming back to one -- from the launcher, the saver or
     * the lock screen -- finds something else in those 30 rows. */
    host.drawTopBar(title());
    // Covers the tab strip too: the card is a place, not an overlay panel.
    tft.fillRect(0, 30, w, static_cast<int16_t>(tft.height() - 30), Ui::bg());

    const uint16_t fill = categoryColor(e.category);
    if (h > w) {
        drawCardPortrait(tft, e, fill);
    } else {
        tft.fillRoundRect(12, 44, 76, 76, 6, fill);
        tft.setTextColor(cellInk(), fill);
        tft.setTextDatum(MC_DATUM);
        tft.drawString(e.symbol, 50, 84, 4);
        tft.setTextDatum(TL_DATUM);
        char buf[32];
        snprintf(buf, sizeof(buf), "%u", static_cast<unsigned>(e.z));
        tft.drawString(buf, 17, 48, 2);

        tft.setTextColor(Ui::text(), Ui::bg());
        tft.drawString(e.name, 100, 48, 4);
        tft.setTextColor(Ui::muted(), Ui::bg());
        tft.drawString(elementCategoryName(e.category), 100, 78, 2);
        snprintf(buf, sizeof(buf), "%s  -  %u protons", elementStateName(e.state),
                 static_cast<unsigned>(e.z));
        tft.drawString(buf, 100, 98, 2);

        rewrapIfStale();
        tft.setTextColor(Ui::text(), Ui::bg());
        for (uint8_t i = 0; i < factLineCount_; ++i) {
            tft.drawString(factLines_[i], 14, static_cast<int16_t>(132 + i * 20), 2);
        }
    }

    /* Drawn here rather than through Ui::drawButton, which takes a String and
     * would allocate a temporary on every repaint. */
    const Rect quiz = cardQuizRect(w, h);
    tft.fillRoundRect(quiz.x, quiz.y, quiz.w, quiz.h, 6, Ui::rgb(45, 154, 96));
    tft.drawRoundRect(quiz.x, quiz.y, quiz.w, quiz.h, 6, Ui::outline());
    tft.setTextColor(TFT_WHITE, Ui::rgb(45, 154, 96));
    tft.setTextDatum(MC_DATUM);
    tft.drawString("Quiz me", quiz.x + quiz.w / 2, quiz.y + quiz.h / 2, 2);

    const Rect back = cardBackRect(w, h);
    tft.fillRoundRect(back.x, back.y, back.w, back.h, 6, Ui::panel());
    tft.drawRoundRect(back.x, back.y, back.w, back.h, 6, Ui::outline());
    tft.setTextColor(Ui::text(), Ui::panel());
    tft.drawString("Back", back.x + back.w / 2, back.y + back.h / 2, 2);
    tft.setTextDatum(TL_DATUM);
}

/* The card on the portrait canvas, stacked: the square big and central, the
 * name under it, what kind of element it is, and the fact. Landscape puts the
 * name beside the square, which at 240px leaves "Rutherfordium" no room, so
 * everything here is centred and measured: a name too wide for font 4 drops
 * to font 2, and a fact is wrapped to the width it has (three lines of font
 * 2, or font 1 if it needs a fourth) rather than to landscape's 34 columns.
 * Wrapped here, on the card's one full repaint, not per frame. */
void ElementsGame::drawCardPortrait(Ui::Renderer& tft, const ElementFact& e, uint16_t fill) {
    const int16_t w = tft.width();
    const int16_t cx = static_cast<int16_t>(w / 2);
    constexpr int16_t TILE = 84;
    const int16_t tx = static_cast<int16_t>(cx - TILE / 2);
    constexpr int16_t TY = 40;
    tft.fillRoundRect(tx, TY, TILE, TILE, 6, fill);
    tft.setTextColor(cellInk(), fill);
    tft.setTextDatum(MC_DATUM);
    tft.drawString(e.symbol, cx, TY + TILE / 2 + 4, 4);
    tft.setTextDatum(TL_DATUM);
    char buf[32];
    snprintf(buf, sizeof(buf), "%u", static_cast<unsigned>(e.z));
    tft.drawString(buf, tx + 5, TY + 4, 2);

    tft.setTextDatum(TC_DATUM);
    tft.setTextColor(Ui::text(), Ui::bg());
    const uint8_t nameFont = tft.textWidth(e.name, 4) <= w - 16 ? 4 : 2;
    tft.drawString(e.name, cx, nameFont == 4 ? 132 : 138, nameFont);
    tft.setTextColor(Ui::muted(), Ui::bg());
    tft.drawString(elementCategoryName(e.category), cx, 164, 2);
    snprintf(buf, sizeof(buf), "%s  -  %u protons", elementStateName(e.state),
             static_cast<unsigned>(e.z));
    tft.drawString(buf, cx, 184, 2);

    char lines[4][Ui::WRAP_LINE_MAX];
    const int16_t textW = static_cast<int16_t>(w - 24);
    uint8_t font = 2;
    uint8_t needed = Ui::wrapLines(tft, e.fact, textW, font, lines, 3);
    if (needed > 3) {
        font = 1;
        needed = Ui::wrapLines(tft, e.fact, textW, font, lines, 3);
    }
    const uint8_t shown = needed < 3 ? needed : 3;
    const int16_t lineH = font == 2 ? 18 : 11;
    tft.setTextColor(Ui::text(), Ui::bg());
    for (uint8_t i = 0; i < shown; ++i) {
        tft.drawString(lines[i], cx, static_cast<int16_t>(212 + i * lineH), font);
    }
    tft.setTextDatum(TL_DATUM);
}

// ---- render ----------------------------------------------------------------

void ElementsGame::render(AppContext& host) {
    Ui::Renderer& tft = host.display();
    const int16_t w = tft.width();

    if (cardOpen_) {
        renderCard(host);
        return;
    }

    if (needsFullRender()) {
        Ui::clear(tft);
        host.drawTopBar(title());
        const Rect explore = tabRect(w, 0);
        const Rect quiz    = tabRect(w, 1);
        const Rect level   = tabRect(w, 2);
        Ui::drawTab(tft, explore, "Explore", tab_ == Tab::Explore);
        Ui::drawTab(tft, quiz,    "Quiz",    tab_ == Tab::Quiz);
        Ui::drawTab(tft, level,   "Level",   tab_ == Tab::Level);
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
        char buf[32];
        tft.setTextColor(announce_ ? Ui::success() : Ui::muted(), Ui::bg());
        tft.setTextDatum(TL_DATUM);
        if (announce_) {
            ElementsCourse::levelLine(quizLevel(), buf, sizeof(buf));   // a step up
        } else {
            snprintf(buf, sizeof(buf), "%u pts  x%u", static_cast<unsigned>(score_),
                     static_cast<unsigned>(streak_));
        }
        const int16_t scoreY = hintLineY(w, tft.height());
        tft.fillRect(8, scoreY, 190, 12, Ui::bg());
        tft.drawString(buf, 8, scoreY, 1);
    }
}

#if GUME_HAS_NAV_KEYS
/* The ring crosses the symbol on a 16x14 square, so the square is drawn again. */
bool ElementsGame::repaintUnderRing(AppContext& host, const Rect& box) {
    if (tab_ != Tab::Explore) return false;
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
