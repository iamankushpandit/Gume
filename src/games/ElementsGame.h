// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#pragma once

#include "engine/Game.h"
#include "engine/Course.h"
#include "LevelGoal.h"
#include "ElementsCourse.h"
#include "ElementAtom.h"
#include "ElementGroups.h"
#include "ElementMarks.h"
#include "ui/Ui.h"
#include "catalog/GameListings.h"

/*
 * The periodic table, for a player who has never taken chemistry.
 *
 * Three tabs, and the order matters: Explore first, because a quiz about
 * something you have never seen is a test, not a lesson.
 *
 *   Explore  the real 118-cell wall chart, every square coloured by its
 *            family. Tap a square to select it, tap the strip above to open
 *            a card with the name, the atomic number, what kind of element
 *            it is, one line about where the player has already met it, and
 *            its atom -- the nucleus with its protons and neutrons, and the
 *            electrons going round on their shells. From the card, "Quiz me"
 *            starts a round about that element. The panel in the chart's
 *            empty corner says what a colour means; tapped, it opens the
 *            groups, and picking one (the noble gases, or every gas) dims
 *            the rest of the chart.
 *   Quiz     six question shapes generated from the same table, so the bank
 *            cannot drift from the data. One of them ("tap it in the table")
 *            reuses the chart itself, which is the only one that teaches where
 *            things live rather than what they are called.
 *   Level    which elements the quiz may ask about. Auto follows mastery;
 *            Easy / Common / All pin it.
 *
 * The level only ever narrows the *quiz*. Explore always shows and opens all
 * 118 -- out-of-level squares are drawn dimmed, not hidden. A player who wants
 * to go and read about Oganesson is doing exactly the thing this screen is
 * for, and nothing here should stop them.
 */
class ElementsGame : public AppGame {
public:
    /* Where the card's atom sits: centre, nucleus and the first and last
     * ring's radii, on the canvas up now (ElementsCard.cpp). */
    struct AtomGeom { int16_t cx, cy, nucleus, inner, outer; };
    /* The atom on the panel's own pixels (ElementsCard.cpp): where the
     * canvas is stretched more one way than the other, rings drawn on it are
     * circles and positions are not, so the atom is drawn unscaled. */
    struct AtomPanel {
        Ui::Renderer* out;
        float cx, cy, scale;
        int16_t dot, box, reach;
    };

#if GUME_HAS_NAV_KEYS
    /* Puts back what the d-pad selector's ring covered (Game.h). */
    bool repaintUnderRing(AppContext& host, const Rect& box) override;
#endif
    const char* title() const override;
    void begin(AppContext& host) override;
    void update(AppContext& host, const TouchPoint& touch) override;
    void render(AppContext& host) override;
    Keep keepsGame() const override;
    bool playsInPortrait() const override { return true; }
    void resume(AppContext& host, uint32_t awayMs) override;

private:
    enum class Tab : uint8_t { Explore, Quiz, Level };

    /* Question shapes. All six are generated from ElementData, so adding an
     * element adds its questions and nothing has to be written twice. */
    enum class CellStyle : uint8_t { Normal, Dimmed, Selected, Pending, Correct, Wrong };

    static constexpr uint8_t MAX_OPTIONS = 4;
    /* The group picker's buttons: every group, then Back. */
    static constexpr uint8_t PICK_SLOTS = ElementGroups::COUNT + 1;
    /* How often the atom's electrons move: 25 a second, and a frame moves at
     * most ATOM_MOVES_PER_FRAME of them (whole shells, in turn), so even
     * Oganesson's 118 stay well inside the frame budget. */
    static constexpr uint32_t ATOM_FRAME_MS = 40;
    static constexpr uint8_t ATOM_MOVES_PER_FRAME = 40;

    // ---- geometry (see ElementsGame.cpp for why these numbers) ----
    static Rect tabRect(int16_t w, uint8_t index);
    /* All of them on a canvas w x h, landscape or portrait. */
    static Rect stripRect(int16_t w, int16_t h);
    static Rect cellRect(int16_t w, int16_t h, uint8_t col, uint8_t row);
    static Rect optionRect(int16_t w, int16_t h, uint8_t index, uint8_t count);
    static Rect levelRect(int16_t w, int16_t h, uint8_t index);
    static Rect cardQuizRect(int16_t w, int16_t h);
    static Rect cardBackRect(int16_t w, int16_t h);
    /** Element index under (x, y), or 0xFF if the touch missed every cell. */
    static uint8_t cellHit(int16_t w, int16_t h, int16_t x, int16_t y);
    /** The line under the chart or the answers: score, or FindIt's hint. */
    static int16_t hintLineY(int16_t w, int16_t h);
    /** The Level tab's last line. */
    static int16_t levelLineY(int16_t w, int16_t h);

    static uint16_t categoryColor(uint8_t category);

    // ---- groups (ElementsGroups.cpp) ----
    /** The panel in the chart's empty corner, above the transition metals. */
    static Rect gapRect(int16_t w, int16_t h);
    /** Slot `slot` of the group picker: PICK_ORDER, then Back. */
    static Rect pickRect(int16_t w, int16_t h, uint8_t slot);
    /** Whether element `index` is in the group lit up (all are, with none). */
    bool lit(uint8_t index) const;
    void drawGapPanel(Ui::Renderer& tft);
    void renderPicker(AppContext& host);
    void updatePicker(AppContext& host, const TouchPoint& touch);
    /** A square's writing: the symbol, and where the panel has the pixels
     *  the atomic number and the name as well. */
    void drawCellText(Ui::Renderer& tft, const ElementFact& e, const Rect& r,
                      uint16_t ink, uint16_t fill, ElementMarks::Shape mark);
    /** The mark `e` wears on the chart up now: a gas's or a liquid's on
     *  Explore, none on the Quiz, where it would answer a question. */
    ElementMarks::Shape markOf(const ElementFact& e) const;
    static void drawMark(Ui::Renderer& tft, const Rect& r, ElementMarks::Shape shape, uint16_t ink);
    /** The line under Explore's chart that says what the two marks mean. */
    static void drawMarkKey(Ui::Renderer& tft);
    /** The gap round a square: the line round its family where one passes. */
    void drawGutter(Ui::Renderer& tft, uint8_t index) const;
    /** Every such line at once, for a panel just cleared. */
    static void drawLines(Ui::Renderer& tft);

    // ---- the card and its atom (ElementsCard.cpp) ----
    static AtomGeom atomGeom(int16_t w, int16_t h);
    void drawAtom(Ui::Renderer& tft);
    void stepAtom(Ui::Renderer& tft);
    static AtomPanel atomPanel(Ui::Renderer& tft, const AtomGeom& g);
    void eraseElectron(const AtomPanel& p, const AtomGeom& g, uint8_t shells,
                       int16_t x, int16_t y);

    // ---- level ----
    /** The level questions are asked at: the ladder's, or 3 / 6 / 9 while
     * the Level tab pins Easy / Common / All. */
    uint8_t quizLevel() const;
    /** 1..3: the elements that level asks about. */
    uint8_t activeTier() const;
    /** Percent of elements at or below `tier` that have been answered right. */

    // ---- quiz ----
    void nextQuestion();
    void buildOptions();
    void answer(AppContext& host, bool correct);
    /** True when the current question is answered on the chart rather than on
     *  four buttons. Drives whether a tab switch needs a full repaint. */
    bool questionUsesTable() const { return q_.kind == ElementsCourse::Kind::FindIt; }
    void optionLabel(uint8_t index, char* out, size_t len) const;
    void updateQuiz(AppContext& host, const TouchPoint& touch);
    void updateLevel(AppContext& host, const TouchPoint& touch);

    // ---- render ----
    void drawTable(Ui::Renderer& tft, bool full);
    void drawCell(Ui::Renderer& tft, uint8_t index, CellStyle style);
    /** Repaint one cell in its resting style: Normal, or Dimmed if out of level. */
    void drawCellResting(Ui::Renderer& tft, uint8_t index);
    /** The same for a square whose ring goes away: the gutter round it too. */
    void drawCellUnringed(Ui::Renderer& tft, uint8_t index);
    CellStyle restingStyle(uint8_t index) const;
    void drawStrip(Ui::Renderer& tft, const char* text, uint16_t ink);
    void renderExplore(AppContext& host);
    void renderCard(AppContext& host);
    void renderQuiz(AppContext& host);
    void renderLevel(AppContext& host);

    Course::Ladder ladder_;
    LevelGoal goal_;                // the dots beside the level
    Course::QuestionDeck deck_;
    uint8_t  deckTier_ = 0;           // the pool the deck was dealt for
    uint8_t  kindTurn_[ELEMENT_COUNT] = {};   // each element gets each kind in turn
    ElementsCourse::Question q_ = {};
    bool     announce_ = false;       // the score line names the new level
    Tab      tab_       = Tab::Explore;
    uint8_t  tierPin_   = 0;          // 0 = auto, else 1..3
    uint32_t score_     = 0;
    uint16_t streak_    = 0;

    // Explore
    uint8_t selected_     = 0xFF;     // element index, 0xFF = nothing yet
    uint8_t lastSelected_ = 0xFF;     // so a move repaints two cells, not 118
    bool    cardOpen_     = false;
    bool    pickerOpen_   = false;
    uint8_t group_        = ElementGroups::NONE;   // lit up on the chart

    // The card's atom: where each electron was last drawn, shell by shell.
    uint32_t atomFrameMs_ = 0;        // the last frame that moved any
    uint8_t  atomShell_   = 0;        // the shell whose turn it is to move
    bool     atomDrawn_   = false;    // electronX_/Y_ are on the panel, in its own pixels
    int16_t  electronX_[ELEMENT_ATOM_COUNT] = {};
    int16_t  electronY_[ELEMENT_ATOM_COUNT] = {};

    // Quiz
    uint8_t  qElement_      = 0;
    uint8_t  optionCount_   = MAX_OPTIONS;
    uint8_t  optionValue_[MAX_OPTIONS] = {};   // element index, or state id for StateOf
    uint8_t  correctOption_ = 0;
    int8_t   chosenOption_  = -1;
    uint8_t  pendingCell_   = 0xFF;   // FindIt: tapped once, waiting to confirm
    /* Cells currently drawn in something other than their resting style. The
     * next partial repaint puts these two back, which is what lets a FindIt
     * round change question without repainting all 118 squares. */
    uint8_t  restoreA_      = 0xFF;
    uint8_t  restoreB_      = 0xFF;
    int16_t  forcedElement_ = -1;     // set by the card's "Quiz me"
    uint32_t revealUntilMs_ = 0;
};
