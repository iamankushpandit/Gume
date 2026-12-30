// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#pragma once

#include "TracingCourse.h"
#include "TracingHand.h"
#include "engine/Game.h"
#include "engine/TouchSwallow.h"
#include "ui/Ui.h"

namespace LetterTracerLayout { struct Layout; }

/* The finger-tracing engine, shared by every game that asks a young player to draw a
 * shape by following dots.
 *
 * It was TraceGame, entirely: the waypoint resampling, the hit testing, the
 * pulsing next-dot, the progress bar, the side columns of controls and the
 * "Great job" badge. None of that is specific to printed letters -- it is
 * specific to *tracing* -- and the second tracing game would have had to copy
 * four hundred lines to get it. So it moved here first, unchanged in
 * behaviour, and the games became shells that supply a glyph table and the
 * names of their alphabets. See src/games/CLAUDE.md's modularity rule.
 *
 * A game owns one of these as a member and forwards begin/update/render to it.
 * The tracer never touches the Game's dirty flags -- it raises its own and the
 * shell drains them with takeDirty()/takeFullDirty(). Reaching into a
 * protected base from a helper would have made the helper part of the class it
 * is trying to be independent of.
 */
class LetterTracer {
public:
    /* One stroke of a glyph: a polyline in the design coordinate box, as
     * x,y pairs. Curves are approximated by enough points that resampling
     * cannot see the corners -- which is why the cursive tables are generated
     * rather than typed. */
    struct Stroke {
        const int16_t* pts;
        uint8_t count;
    };

    struct Glyph {
        char label;
        const Stroke* strokes;
        uint8_t strokeCount;
    };

    /* One selectable alphabet, and the tab that switches to it. `count` rather
     * than a last index: an off-by-one in a boundary is silent and picks the
     * wrong letter, and a count cannot be off by one without being obviously
     * wrong.
     *
     * `spacing` is how far apart the dots a young player chases are, in pixels. It
     * belongs to the set rather than to the engine because a single letter
     * fills the canvas and wants generous spacing, while a three-letter word
     * is a third of the height and would get two dots per letter at the same
     * number. Zero means the default. */
    struct Set {
        const char* label;
        uint8_t first;
        uint8_t count;
        uint8_t spacing;
        /* What to print under the canvas for each entry in this set, when a
         * single character is not enough to say what is being traced. Null for
         * an alphabet -- Glyph::label already carries the letter. A word set
         * points this at its own array of words. */
        const char* const* names;
        /* Open this set at a random entry rather than its first.
         *
         * Right for words and wrong for an alphabet: A B C is the order a
         * young player is learning and shuffling it would be actively unhelpful,
         * while always being handed the same word first makes fifty words feel
         * like one. Prev and Next still walk in order from wherever it lands,
         * because a young player who wants the word they had a moment ago has to be
         * able to get back to it. */
        bool randomStart;
        /* Whether a sharp reversal inside a stroke -- the points of an M,
         * the waist of a 3 -- gets an arrow of its own, as well as the numbered
         * arrow every stroke gets at its start.
         *
         * On for printed letters, where a stroke really does change direction
         * abruptly and the dots alone do not say which way the finger goes
         * next. Off for cursive and for words: a joined word is one long
         * stroke full of loops, and arrows at every loop were exactly what
         * young players in testing found confusing. */
        bool turnArrows;
        /* Build each entry from its name, letter by letter, instead of
         * reading it from the glyph table.
         *
         * NO_ALPHABET for a set whose glyphs are in the table. Otherwise the
         * index in the table of the glyph for 'a'; every entry's name is then
         * spelled out of that alphabet at load time. That is how Trace has
         * printed words without a single extra byte of letterform in flash --
         * a printed word is just its letters side by side, each with its own
         * strokes, which is exactly what print is. Cursive cannot do this,
         * because joining the letters is the whole skill, so its words are
         * generated. `first` is unused for such a set. */
        uint8_t alphabet;
        /* How fat the dots are, in pixels of radius. Zero means the default.
         *
         * Cursive asks for 1. Its letterforms are loops, and inside a tight
         * one -- the eye of an 'l', the crossing of a 'k' -- two runs of dots
         * pass within a few pixels of each other, so at the printed letters'
         * radius they merge into a blob and the shape a young player is copying is
         * lost. The dot a young player is actually aiming at keeps its own size
         * whatever this is; see NEXT_R. */
        uint8_t dotRadius;
        /* A tab that is a picture of its letters, for letters the panel's
         * fonts do not have (Likho's). Its points are tenths of a pixel from
         * the tab's middle. Null for a tab that says `label`. */
        const Glyph* tab = nullptr;
        /* `names` say how a single letter is read, not what the word is: they
         * are translated as they are drawn, and the copy beside the canvas
         * shows the letter whole, never a part. */
        bool lettersOnly = false;
        /* A stroke whose arrow finds no room still gets its number, alone.
         * For letters of many strokes (Likho), where a number left out makes
         * the ones after it read as a mistake. */
        bool everyNumber = false;
        /* What stands on the canvas already while an entry is traced: the
         * letter a matra goes on (Likho). One for each entry of this set, in
         * the same box as its strokes; one with no strokes adds nothing. Null
         * for a set where everything drawn is traced. */
        const Glyph* pale = nullptr;
        /* What each entry means, said after its name: "nadee: river". In
         * English here, translated as it is drawn. */
        const char* const* meanings = nullptr;
        /* No numbered arrows: a word of a dozen strokes would be more numbers
         * than word. The ball, the ring at a stroke's start and the guide
         * arrow still say the order and the way. */
        bool guideOnly = false;
        /* A table of this set's own, where `first` counts from its start: a
         * row of the barakhadi is a part of a table too long for an index
         * (Likho). Null for the table configure() was given. */
        const Glyph* own = nullptr;
        /* What was added to entry 0 to make each entry: "ka + aa = kaa". Null
         * for an entry said by its name alone. */
        const char* const* adds = nullptr;
        /* A run with a beginning and an end that the shell keeps: this set's
         * tab, Prev at its first entry and Next at its last are the shell's to
         * answer (takeAsked()). The bar has a part for each entry
         * (setWritten()). */
        bool run = false;
    };

    using Hand = TracingHand::Hand;

    static constexpr uint8_t NO_ALPHABET = 0xFF;

    /* Longest resampled run, across all of a glyph's strokes.
     *
     * Raised from 96 for word tracing: three letters at a tighter spacing than
     * a single letter needs is comfortably more dots than any one letter, and
     * running out silently truncates the last stroke -- a word whose final
     * letter cannot be finished, with nothing on screen to say why. 128 points
     * is 512 bytes of static RAM, which on this device is nothing; see
     * CLAUDE.md's memory rule on trading RAM for certainty. */
    static constexpr uint8_t MAX_POINTS = 128;
    /* A cursive word is one stroke plus the marks on its i, j or t, a printed
     * word every stroke of every letter ('kit' is six), and a Hindi word of
     * three letters with their matras twelve. */
    static constexpr uint8_t MAX_STROKES = 12;
    static constexpr uint8_t DEFAULT_SPACING = 20;
    /** Four tabs is what the left column holds; see LetterTracerLayout.h. */
    static constexpr uint8_t MAX_SETS = 4;
    /* One numbered arrow per stroke, plus one per sharp reversal in a set
     * that asks for those. Print 'M' is the most: two strokes, two turns. */
    static constexpr uint8_t MAX_ARROWS = 12;
    /* Raw points in a word spelled out of an alphabet, x and y counted
     * separately: 96 points. The printed lowercase letters are sparse
     * polylines -- the longest, 'g' and 's', are fourteen and twelve points --
     * so a three-letter word is under fifty. A word that would not fit loses
     * its last strokes, visibly; keep word lists to short words. */
    static constexpr uint16_t MAX_WORD_COORDS = 192;

    /* Point the tracer at a table. Called once, from the shell's constructor
     * or begin(); the pointers must outlive the tracer, which they do because
     * every glyph table in this firmware is `static const` in flash.
     *
     * `coordW` and `coordH` are the box the table's coordinates live in. They
     * exist because THE MAPPING MUST BE UNIFORM: a table authored in a square
     * box and drawn into a canvas that is not square has to be letterboxed,
     * not stretched. See scaleX(). Trace's letters are authored 200x200;
     * Cursive's are authored to the canvas's own shape so that a joined word
     * gets the full width. */
    void configure(const Glyph* glyphs, const Set* sets, uint8_t setCount,
                   int16_t coordW = 200, int16_t coordH = 200);

    /* Back to the first letter of alphabet `set`, or to the one `from` places
     * after it, laid out for the hand this
     * player said they use -- or, while they have not said, with the question
     * up. Guest keeps nothing, so Guest is asked at every begin(). */
    void begin(AppContext& host, uint8_t set, uint8_t aids, uint8_t from = 0);
    /* The screen came back without begin(): the finger is long gone, and a
     * letter nobody has touched shows its way again. */
    void resume();

    /* How much help is drawn: 0 all of it, 1 without the numbered arrows and
     * the guide arrow, 2 without the ghost line and the dots not yet reached
     * as well -- the caption, the start ring and the next dot stay. A course
     * stage sets it (TracingCourse.h); it never locks anything. */
    void setAids(uint8_t aids);
    /** The tab being traced, for a shell counting finished glyphs by tab. */
    uint8_t setIndex() const { return setIndex_; }
    /* The stage the glyph just finished moved the player on to: the "Great
     * job" badge says "Next: <stage>" in its place, on that glyph only. The
     * stage is kept rather than its words, which are written as the badge is
     * drawn, in the language that is current then. */
    void setNote(const TracingCourse::Stage* next) { note_ = next; }
    void update(AppContext& host, const TouchPoint& touch);
    /* `fullRender` comes from the shell's needsFullRender(), because whether
     * the chrome needs repainting is the Game's business and not the
     * tracer's. */
    void render(AppContext& host, const char* title, bool fullRender);

    /** True once, if something changed that needs a repaint. */
    bool takeDirty();
    /** True once, if the chrome changed too. */
    bool takeFullDirty();
    /* True once per glyph finished. The shell counts these; the tracer does
     * not know what a score is and should not -- it also does not know
     * whether it just traced a letter or a whole word. */
    bool takeCompleted();

    /* What a set with `run` leaves to the shell, once per press. */
    enum class Asked : uint8_t { Nothing, Tab, Before, After };
    Asked takeAsked();
    /** Which entry of the set is up, from 0. */
    uint8_t entry() const { return static_cast<uint8_t>(glyphIndex_ - setFirstIndex()); }
    /* Open an entry of a set from the shell. The finger that asked may stand
     * on the first dot by now, so it traces nothing. */
    void open(uint8_t set, uint8_t entry);
    /** The entries of a run already written, a bit each, for its bar. */
    void setWritten(uint16_t entries) { written_ = entries; }

    /* For a screen of the shell's own that keeps the tabs. */
    /** Every frame while one is up, in place of update(): follow the canvas
     *  and the finger. True when the canvas turned. */
    bool behind(Ui::Renderer& tft, const TouchPoint& touch);
    /** The tab under a press, or -1. */
    int8_t tabAt(int16_t x, int16_t y) const;
    void drawTabs(Ui::Renderer& tft) const;
    /** The player's hand, for where the tabs stand. */
    TracingHand::Hand hand() const { return hand_; }
    /* A glyph small: `k` pixels to a unit, (midX, midY) of its box at (cx, cy),
     * in lines 2r thick. */
    static void drawSmall(Ui::Renderer& tft, const Glyph& g, float cx, float cy, float k,
                          float midX, float midY, float r, uint16_t ink);

private:
    struct Pt {
        int16_t x, y;
    };

    /* One direction arrow. Canvas pixels throughout, so drawing it is
     * arithmetic-free. The numbered ones are placed once per glyph and never
     * move; the guide is rebuilt as the finger advances. */
    struct Arrow {
        int16_t tailX, tailY;
        int16_t tipX, tipY;
        /* Where the stroke number goes; unused when `numbered` is false. */
        int16_t labelX, labelY;
        uint8_t stroke;
        /* True for the arrow at a stroke's start, which carries its number;
         * false for one at a turn part-way along. */
        bool numbered;
    };

    /** The layout for the canvas and the hand there are now. */
    LetterTracerLayout::Layout lay() const;
    bool upright() const { return canvasH_ > canvasW_; }
    bool asking() const { return hand_ == Hand::Ask; }
    /** Both hands, held sideways: the columns turn into copies and back. */
    bool swapsColumns() const { return hand_ == Hand::Both && !upright(); }
    void answerHand(AppContext& host, const TouchPoint& touch);
    void drawQuestion(Ui::Renderer& tft);
    /* The copy or copies of the letter, green for what is done and yellow for
     * where to go now. whole: all of it, not only what has moved. */
    void drawCopies(Ui::Renderer& tft, bool whole);
    void drawCopy(Ui::Renderer& tft, const Rect& box, bool whole);
    void drawHands(Ui::Renderer& tft, int16_t x, int16_t cy, uint16_t col) const;
    /* The dots `a` and `z`, first and last, the copy shows in yellow for the
     * dot `point` of `stroke`. False when there is nothing to show. */
    bool copyRun(uint8_t stroke, uint8_t point, uint8_t& a, uint8_t& z) const;
    /** Nothing of this glyph has been traced yet. */
    bool untouched() const { return !complete_ && activeStroke_ == 0 && nextPoint_ == 0; }
    /* The ball that runs the whole way once, before the finger comes. */
    void startShow();
    bool showAt(int16_t& x, int16_t& y) const;
    void moveBall(Ui::Renderer& tft);
    uint8_t dotCount() const;
    /** The set currently selected. */
    const Set& set() const { return sets_[setIndex_]; }
    /** Switch to set `i` and open it at its starting entry. */
    void selectSet(uint8_t i, uint8_t from = 0);
    /** True when the current set spells its entries out of an alphabet. */
    bool spelled() const;
    /** The glyph being traced: from the table, or spelled into RAM. */
    const Glyph& glyph() const;
    /* Recompute the uniform scale and the letterbox offsets, for the canvas
     * the tracer has now and for the landscape one the dots are counted on. */
    void fitBox();
    /* Lay the glyph being traced out on the canvas the tracer has now: the
     * letterbox, the dots, the arrows and the guide. Progress is not touched,
     * which is what lets it run again when the device is turned. */
    void placeGlyph();
    /* Adopt a canvas w x h. When it is not the one the glyph was laid out
     * on -- the device was turned -- the same glyph is laid out again, with
     * the same strokes done and the same dot next; true then, and the shell
     * gets a full repaint. */
    bool fitCanvas(int16_t w, int16_t h);
    /* Lay the current word out of its letters, into spelled_. See
     * LetterTracerWords.cpp. */
    void spellWord();
    /* The one scale every word of a spelled set is drawn at: the widest word
     * decides it, once, when the set is chosen. */
    void fitSpelledSet();
    void loadGlyph();
    void resampleWaypoints();
    int16_t scaleX(int16_t nx) const;
    int16_t scaleY(int16_t ny) const;
    /** What is being traced, as text: the letter, or the whole word. */
    static constexpr uint8_t CAPTION_MAX = 80;
    const char* caption(char* buf, size_t len) const;
    /** How sign n of a barakhadi row is read, in the language that is up. */
    const char* syllable(uint8_t n) const;
    void drawCaption(Ui::Renderer& tft);
    /** The finished shape, faintly, as the thing to aim at. */
    void drawGhost(Ui::Renderer& tft);
    /** What stands there already for this entry, or null. See Set::pale. */
    const Glyph* paleGlyph() const;
    /* Decide where every arrow for this glyph goes. Called once per glyph,
     * from loadGlyph(); see LetterTracerArrows.cpp. */
    void planArrows();
    /* Place one arrow for the stroke `s`, starting `arc` pixels along it.
     * (cx, cy) is the middle of the glyph, which "outside" leads away from. */
    void placeArrow(uint8_t s, float arc, bool numbered, float cx, float cy);
    /* Distance from (x, y) to the nearest stroke, as the dots draw it. Stops
     * early, with some distance under `floor`, once the answer is "too near";
     * a floor of zero or less always measures fully. */
    float clearance(float x, float y, float floor) const;
    void drawArrows(Ui::Renderer& tft);
    void drawStartRing(Ui::Renderer& tft);
    /** One arrow, drawn wherever it currently is. */
    void drawArrow(Ui::Renderer& tft, const Arrow& a, uint16_t colour);
    /* Work out where the guide arrow goes for the dot the finger is aiming
     * at. Called whenever that changes; see LetterTracerArrows.cpp. */
    void updateGuide();
    /** The pixels one arrow covers, padded. Where an erase has to reach. */
    Rect arrowBox(const Arrow& a) const;
    /* Repaint the guide, and the letter under where it was, without clearing
     * the screen. */
    bool moveGuide(Ui::Renderer& tft);   // true when it changed the panel
    /* The d-pad's stop on the dot to aim at next: a square around it, painted
     * as a fill and an outline of one rectangle in the background colour with
     * the letter repainted over it, so nothing changes on the panel. A on it
     * is a touch there, which is how a player without a finger on the glass
     * traces -- one dot at a time, in the order the letter is written. */
    bool stopBox(Rect& out) const;
    void repaintCanvasIn(Ui::Renderer& tft, const Rect& r);
    Rect strip() const;                          // Layout::strip()
    void clipToStrip(Ui::Renderer& tft) const;   // ends at resetViewport()
    void placeStop(Ui::Renderer& tft, bool force);
public:
#if GUME_HAS_NAV_KEYS
    /* Puts back what the d-pad selector's ring covered on the stop. */
    bool repaintUnderRing(Ui::Renderer& tft, const Rect& box);
#endif
private:
    /** Dot radius for the current set, and for the dot being aimed at. */
    int16_t dotRadius() const;
    void drawTracedSegment(Ui::Renderer& tft, uint8_t from, uint8_t to);
    void drawAllDots(Ui::Renderer& tft);
    void drawProgress(Ui::Renderer& tft);
    void drawRunProgress(Ui::Renderer& tft);
    void drawCompleteStatus(Ui::Renderer& tft);
    void drawModeTabs(Ui::Renderer& tft);
    void drawTab(Ui::Renderer& tft, const Rect& r, const char* label, bool active) const;
    void drawTabPicture(Ui::Renderer& tft, const Rect& r, const Glyph& g, uint16_t ink) const;
    void updatePulsePhase();
    void previousGlyph();
    void nextGlyph();
    uint8_t setFirstIndex() const;
    uint8_t setLastIndex() const;
    uint8_t setStartIndex() const;
    int16_t waypointSpacing() const;
    void markDirty() { dirty_ = true; }
    void markFullDirty() { dirty_ = true; fullDirty_ = true; }

    const Glyph* glyphs_ = nullptr;
    const Set* sets_ = nullptr;
    int16_t coordW_ = 200;
    int16_t coordH_ = 200;
    /* One scale for both axes, and where the box lands inside the canvas.
     * Computed once per configure() rather than per point. */
    float boxScale_ = 1.0f;
    int16_t boxX_ = 0;
    int16_t boxY_ = 0;
    /* The same letterbox on the landscape canvas, whichever way up the
     * device is. The resampler decides one thing in pixels -- whether a
     * stroke's last dot lands on its end -- and it decides it here, so a
     * letter has the same dots in both orientations and a half-traced one
     * survives being turned. In landscape this is the box above. */
    float refScale_ = 1.0f;
    int16_t refX_ = 0;
    int16_t refY_ = 0;
    /* The canvas the glyph is laid out on, from the shell's display(). */
    int16_t canvasW_ = 0;
    int16_t canvasH_ = 0;
    uint8_t setCount_ = 0;
    uint8_t setIndex_ = 0;

    /* A word spelled out of an alphabet, laid out in canvas pixels relative
     * to the canvas's corner. Fixed arrays, filled in place: the tracer never
     * allocates, and a word is rebuilt on every Next, which is exactly the
     * churn CLAUDE.md's memory rule is about. */
    int16_t spelledPts_[MAX_WORD_COORDS] = {};
    Stroke spelledStrokes_[MAX_STROKES] = {};
    Glyph spelled_ = {0, spelledStrokes_, 0};
    /* The scale for every word in the spelled set, and how far down the
     * canvas the letters' top guide sits. Set by fitSpelledSet(). */
    float wordScale_ = 1.0f;
    int16_t wordTop_ = 0;

    Pt pts_[MAX_POINTS] = {};
    /* Each stroke's waypoints' bounding box, as min x, max x, min y, max y.
     * Lets the arrow planner skip a stroke nowhere near a candidate instead
     * of measuring every segment of it -- a printed word is eight strokes and
     * any one candidate is near one or two. */
    int16_t strokeBox_[MAX_STROKES][4] = {};
    Arrow arrows_[MAX_ARROWS] = {};
    uint8_t arrowCount_ = 0;
    /* THE ONE ARROW THAT MOVES, and why there is one at all.
     *
     * The numbered arrows say how the letter is built; they are a plan, and a
     * plan that moved would be unreadable. But a young player part way along a
     * cursive stroke is not asking "how does this letter go", they are asking
     * "which way now" -- and an arrow that answered that only at the start was
     * reported from the device as an arrow that does not move. So one arrow
     * follows the dot being aimed at, beside the line rather than on it, for
     * the same reason the numbered ones are beside it: on the line it covers
     * the dots it is pointing along. */
    Arrow guide_ = {};
    bool guideShown_ = false;
    uint8_t aids_ = 0;
    const TracingCourse::Stage* note_ = nullptr;
    /* What the panel actually has, so a partial frame can erase exactly the
     * pixels it drew last time. */
    Arrow guideDrawn_ = {};
    bool guideOnPanel_ = false;
    Rect stopDrawn_ = {};
    bool stopOnPanel_ = false;
    uint8_t strokeStart_[MAX_STROKES] = {};
    uint8_t strokeLen_[MAX_STROKES] = {};
    uint8_t strokeCount_ = 0;
    uint8_t activeStroke_ = 0;
    uint8_t nextPoint_ = 0;

    uint8_t glyphIndex_ = 0;
    bool complete_ = false;

    Hand hand_ = Hand::Ask;
    TouchSwallow answered_{TOUCH_DROPOUT_MS};   // the press that answered or asked
    TracingHand::Tracing tracing_;
    bool copiesUp_ = false;       // the columns show copies (swapsColumns())
    bool columnsStale_ = false;
    /* What the copy has on the panel: how far it was, and the middle of the
     * part of a word it shows, in canvas pixels. */
    uint8_t copyStroke_ = 0;
    uint8_t copyPoint_ = 0;
    int16_t copyMid_ = INT16_MIN;

    bool showing_ = false;
    bool showHeld_ = false;       // the press that opened the letter is still down
    uint16_t showStep_ = 0;       // three to a dot
    uint32_t showNext_ = 0;
    bool ballOnPanel_ = false;
    Rect ball_ = {};

    uint32_t lastPulseChange_ = 0;
    bool pulseState_ = false;

    bool dirty_ = true;
    bool fullDirty_ = true;
    bool justCompleted_ = false;
    Asked asked_ = Asked::Nothing;
    uint16_t written_ = 0;
    /* What the panel already shows, so a partial frame can draw only what has
     * appeared since. See the note above render() in the .cpp. */
    uint8_t paintedStroke_ = 0;
    uint8_t paintedPoint_ = 0;
};
