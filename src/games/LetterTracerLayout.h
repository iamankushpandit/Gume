// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#pragma once

#include "ui/Ui.h"

/* LetterTracer's screen geometry, shared by its two translation units.
 *
 * LetterTracer.cpp (the tracing logic) and LetterTracerDraw.cpp (the
 * painting) both need the canvas and the control columns, and a rectangle
 * stated twice is a rectangle that will one day be stated two ways. Private
 * to the tracer: nothing outside src/games/LetterTracer*.cpp includes it.
 */
namespace LetterTracerLayout {

/* EVERY CONTROL LIVES IN A SIDE COLUMN, AND NONE ABOVE OR BELOW THE CANVAS.
 *
 * They used to sit in a strip 4px above the tracing area and another 12px
 * below it. A young player tracing the top of a letter runs a finger straight off the
 * top edge into the mode tabs and lands on a different alphabet mid-stroke;
 * the same happens at the bottom with Prev and Next. The buttons were sitting
 * in the natural overshoot of the gesture the game exists to teach.
 *
 * THE COLUMNS ARE AS NARROW AS THE LABELS ALLOW, because everything they do
 * not use belongs to the letter. They were 68px wide with 26px buttons, which
 * left a 164px canvas -- fine for a single letter and cramped for a joined
 * word, where the whole point is the run across the page. At 52px they still
 * hold "Words" at font 1 and the canvas grows to 200x162, a fifth more area
 * and most of it in the direction a word needs. Do not shrink them further
 * without checking "Words" still fits and the targets are still finger-sized:
 * 52x22 with TOUCH_HIT_SLOP is about the floor on a resistive panel. */
/*
 * Four tabs, since Trace gained Words: 52, 78, 104 and 130. Prev sits a clear
 * gap below the last of them in EVERY tracing game, including Cursive with its
 * three -- a control that moves depending on which game you opened is a
 * control you have to look for.
 *
 * The word or letter is spelled out in ordinary type above the canvas (the
 * caption). There was no such thing before -- only a font-1 watermark behind
 * the dots, which at word sizes was illegible, so a young player tracing
 * 'quiz' had no way to know that was the word. A label is not a decoration
 * here: the whole task is "write this", and the young player has to be able
 * to read what "this" is.
 *
 * The canvas is 156 tall in landscape and not 162: a glyph's coordinates run
 * to COORD_MAX exactly, so its lowest point lands on drawY + drawH, and the
 * start ring drawn on it is a 6px circle. At 162 the 7px badge it replaced
 * touched the progress bar.
 *
 * TWO LAYOUTS, ONE PER CANVAS (Game::playsInPortrait()). Landscape is the one
 * above, number for number. Portrait (240x320) has no room for two 52px
 * columns beside a letter -- they would leave it 128px wide -- so the tabs go
 * in a row across the top and Prev, Again and Next in a row along the bottom,
 * and the canvas takes the whole width and every row between. A letter is
 * taller than it is wide, so that is a bigger letter than landscape's: 182px
 * against 156. The caption sits between the tabs and the canvas and the
 * progress bar between the canvas and the buttons, so the overshoot the
 * column rule above is about lands on a label or a bar, never on a control
 * (and a control acts only on a fresh press, never on a finger dragged into
 * it). Every draw and every hit test asks layoutFor() with the canvas it has
 * now; see LetterTracer::fitCanvas() for what happens to a letter half traced
 * when the device is turned. */
struct Layout {
    int16_t drawX, drawY, drawW, drawH;   // the tracing canvas
    int16_t captionY, captionH;           // the word or letter, in type
    int16_t barY, barW;                   // the progress bar, centred
    /* The alphabet tabs. A column (landscape): each tabW wide, tabStep apart
     * downwards. A row (portrait): the whole row is tabW wide from tabX,
     * shared out evenly between however many tabs the game has, tabStep
     * apart. */
    bool tabsInRow;
    int16_t tabX, tabY, tabW, tabH, tabStep;
    Rect prev, retry, next;
    int16_t badgeMinW;                    // the "Great job" badge, at its narrowest
    /* Where arrows may go: the canvas, less a margin so a head does not poke
     * into the caption above or the progress bar below. */
    constexpr int16_t arrowMinX() const { return static_cast<int16_t>(drawX - 2); }
    constexpr int16_t arrowMaxX() const { return static_cast<int16_t>(drawX + drawW + 2); }
    constexpr int16_t arrowMinY() const { return static_cast<int16_t>(drawY + 3); }
    constexpr int16_t arrowMaxY() const { return static_cast<int16_t>(barY - 7); }
};

constexpr int16_t BAR_H = 10;

constexpr Layout layoutFor(int16_t w, int16_t h) {
    return h > w
        ? Layout{6, 78, static_cast<int16_t>(w - 12), 182,
                 59, 18,
                 272, 140,
                 true, 6, 33, static_cast<int16_t>(w - 12), 26, 4,
                 Rect{6, 288, 64, 28},
                 Rect{static_cast<int16_t>(w / 2 - 32), 288, 64, 28},
                 Rect{static_cast<int16_t>(w - 6 - 64), 288, 64, 28},
                 156}
        : Layout{60, 52, 200, 156,
                 31, 19,
                 220, 120,
                 false, 4, 52, 52, 22, 26,
                 Rect{4, 168, 52, 22},
                 Rect{264, 52, 52, 22},
                 Rect{264, 78, 52, 22},
                 156};
}

/* Printed words are laid out once, in this box, whichever way up the device
 * is -- and then drawn through the same letterbox as a table authored to it.
 * That is what keeps a word's dots the same dots in both orientations: they
 * are counted in this box. It is landscape's canvas, and is held to it. */
constexpr int16_t WORD_FRAME_W = 200;
constexpr int16_t WORD_FRAME_H = 156;

constexpr int16_t HIT_RADIUS = 16;
constexpr uint32_t PULSE_PERIOD_MS = 500;

/* Dot sizes, and they are small on purpose.
 *
 * They were radius 3 for a waypoint and 4 or 6 for the next one, which at a
 * single letter's 20px spacing was fine and at a word's 12px spacing merged
 * the letters into a chain of blobs -- reported from the device as not being
 * able to tell that the word was 'quiz'. At radius 2 the shape shows through
 * between the dots.
 *
 * The next dot pulses by CHANGING COLOUR AND NOT SIZE, which is also what
 * makes the incremental repaint below possible: a dot that never grows never
 * has to be erased, so a frame can overdraw it and touch nothing else. */
constexpr int16_t DOT_R = 2;
constexpr int16_t NEXT_R = 3;

/* THE DIRECTION ARROWS, AND WHY THEY ARE BESIDE THE LINE AND NOT ON IT.
 *
 * They used to sit on the path itself, one at a time, just past whichever turn
 * came next, and jump forward as the finger reached it. User testing with
 * young players said plainly that this confused them: an arrow on the line
 * covers the dots it is pointing along, and one that moves is one more thing
 * on the screen changing while they concentrate.
 *
 * So they are drawn the way every handwriting workbook draws them: a short
 * numbered arrow BESIDE each stroke, outside the letter, all of them visible
 * from the start and none of them moving. See LetterTracerArrows.cpp for how
 * "beside" and "outside" are decided. */
constexpr int16_t ARROW_LEN = 16;        // tail to tip
constexpr int16_t ARROW_HEAD = 5;        // length of the head
constexpr int16_t ARROW_HALF = 4;        // half the head's width
/* How far the arrow stands off the stroke. The nearest reads most clearly as
 * belonging to its stroke; the others are for when it hits something. The
 * widest exists for a short stroke with something poking past it -- the
 * crossbar of a printed t, whose stem stands 9px above it in a word. */
constexpr int16_t ARROW_OFFSETS[] = {9, 12, 15};
/* The stroke number sits this far beyond the arrow's tail, outwards. */
constexpr int16_t ARROW_LABEL_BACK = 3;
constexpr int16_t ARROW_LABEL_OUT = 7;
/* Nothing an arrow draws may come closer than this to any stroke. */
constexpr int16_t ARROW_CLEAR = 5;
/* The ring on the first dot of the stroke being traced -- "start here". */
constexpr int16_t START_RING_R = 6;
/* How far the moving guide arrow stands off the dot it belongs to. Closer
 * than the numbered arrows, because it has to read as belonging to that dot
 * rather than to the letter. */
constexpr int16_t GUIDE_OFFSET = 8;
/* And it is not drawn at all if it cannot keep this much daylight from the
 * strokes. Lower than ARROW_CLEAR: the guide is worth a tighter fit, since
 * it is the answer to "which way now". */
constexpr float GUIDE_CLEAR = 3.0f;
/* A turn earns an arrow of its own only when it is a REVERSAL -- more than
 * about 100 degrees, like each point of an M or the waist of a 3. A right
 * angle, like the corner of an L, is left to the dots: they show the way round
 * it on their own, and every extra arrow is one more thing for a young player to
 * read. Measured on the authored vertices, never the resampled dots, because
 * the resampler can land either side of an apex and split one sharp turn into
 * two gentle ones. */
constexpr float TURN_COS = -0.2f;

/* Tab `i` of `count`. In a row the tabs share its width evenly, the row
 * centred on what the division leaves over, so three tabs fill the row as
 * four do rather than leaving a gap where Trace's fourth would be: in
 * portrait Prev is in a row of its own and nothing moves with the count. */
constexpr Rect setTabRect(const Layout& l, uint8_t i, uint8_t count) {
    if (!l.tabsInRow) {
        return Rect{l.tabX, static_cast<int16_t>(l.tabY + i * l.tabStep), l.tabW, l.tabH};
    }
    const uint8_t n = count == 0 ? 1 : count;
    const int16_t each = static_cast<int16_t>((l.tabW - (n - 1) * l.tabStep) / n);
    const int16_t used = static_cast<int16_t>(n * each + (n - 1) * l.tabStep);
    return Rect{static_cast<int16_t>(l.tabX + (l.tabW - used) / 2 + i * (each + l.tabStep)),
                l.tabY, each, l.tabH};
}

/* Held here, for both canvases: nothing off the canvas, no strip erasing its
 * neighbour, and the labels in their buttons. GAME_CANVAS_* appear here and
 * nowhere else in the tracer. "Words" and "Again" are five font-1 characters,
 * 6px each, and want 4px of air either side. */
constexpr Layout LAND = layoutFor(GAME_CANVAS_WIDTH, GAME_CANVAS_HEIGHT);
constexpr Layout PORT = layoutFor(GAME_CANVAS_HEIGHT, GAME_CANVAS_WIDTH);
constexpr int16_t LABEL5_W = 5 * 6 + 8;
static_assert(LAND.drawX == 60 && LAND.drawY == 52 && LAND.drawW == 200 && LAND.drawH == 156,
              "landscape's canvas is the one this screen always had");
static_assert(WORD_FRAME_W == LAND.drawW && WORD_FRAME_H == LAND.drawH,
              "words are laid out in landscape's canvas");
static_assert(LAND.tabY + 3 * LAND.tabStep + LAND.tabH < LAND.prev.y,
              "the fourth tab would run into Prev");
static_assert(LAND.drawX + LAND.drawW <= LAND.retry.x && LAND.tabX + LAND.tabW <= LAND.drawX,
              "a control column would overlap the landscape canvas");
static_assert(LAND.barY + BAR_H <= GAME_CANVAS_HEIGHT && LAND.retry.x + LAND.retry.w <= GAME_CANVAS_WIDTH,
              "the landscape layout would leave the canvas");
static_assert(PORT.tabY >= 30 && PORT.tabY + PORT.tabH <= PORT.captionY,
              "the portrait tabs would run into the top bar or the caption");
static_assert(PORT.captionY + PORT.captionH <= PORT.drawY,
              "the portrait caption's clear would erase the canvas");
static_assert(PORT.drawX >= 0 && PORT.drawX + PORT.drawW <= GAME_CANVAS_HEIGHT,
              "the portrait canvas would leave the canvas");
static_assert(PORT.drawY + PORT.drawH + 12 <= PORT.barY && PORT.barY + BAR_H + 6 <= PORT.prev.y,
              "the portrait start ring would touch the bar, or the bar the buttons");
static_assert(PORT.prev.y + PORT.prev.h <= GAME_CANVAS_WIDTH &&
                  PORT.next.x + PORT.next.w <= GAME_CANVAS_HEIGHT &&
                  PORT.prev.x + PORT.prev.w < PORT.retry.x && PORT.retry.x + PORT.retry.w < PORT.next.x,
              "the portrait buttons would overlap or leave the canvas");
static_assert(setTabRect(PORT, 3, 4).w >= LABEL5_W && PORT.retry.w >= LABEL5_W && LAND.tabW >= LABEL5_W,
              "a tab or button is narrower than its label");
static_assert(setTabRect(PORT, 3, 4).x + setTabRect(PORT, 3, 4).w <= PORT.tabX + PORT.tabW,
              "the last portrait tab would leave its row");
static_assert(PORT.badgeMinW <= PORT.drawW && LAND.badgeMinW <= LAND.drawW,
              "the badge is wider than the canvas it sits on");

}   // namespace LetterTracerLayout
