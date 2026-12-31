// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#pragma once

#include "TracingHand.h"
#include "ui/Ui.h"

/* LetterTracer's screen geometry, shared by its files.
 *
 * The tracing logic, the painting, the arrows and the copy of the letter
 * (LetterTracer*.cpp) all need the canvas and the buttons, and a rectangle
 * stated twice is a rectangle that will one day be stated two ways. Private
 * to the tracer and to Likho's own two screens, which keep its tabs
 * (LikhoRowLayout.h): nothing else outside LetterTracer*.cpp includes it.
 */
namespace LetterTracerLayout {

using TracingHand::Hand;

/* THE BUTTONS ARE WHERE THE HAND IS, AND A COPY OF THE LETTER WHERE IT IS NOT.
 *
 * Measured with three hand sizes over every letter: a medium right hand hides
 * the arrow half of the time on a 4-inch panel and four fifths of the time on
 * a 2.8-inch one, and a left hand as often. So the letter is shown a second
 * time on the free side, and all the buttons stand on the hand's own side,
 * where they are asleep while somebody traces (TracingHand.h).
 *
 * Six layouts, one per canvas (Game::playsInPortrait()) and hand:
 *
 *   landscape, Left or Right: the copy, the canvas, one column of buttons.
 *   landscape, Both: a column of buttons on either side, as there always
 *     was, and a copy in place of each while somebody traces.
 *   portrait: no room beside a letter for either, but a hand comes from below
 *     and never covers what is above its finger. So the copy stands above the
 *     canvas, on the free side (in the middle for Both), the tabs beside it,
 *     and Prev, Again and Next in a row under the canvas, to the hand's side.
 *
 * No button stands above or below the canvas in landscape: a young player
 * tracing the top of a letter runs a finger straight off its edge. In
 * portrait the caption and the progress bar lie between.
 *
 * The columns are as narrow as the labels allow, because everything they do
 * not use belongs to the letter: 52x22 with TOUCH_HIT_SLOP is about the floor
 * on a resistive panel, and holds "Words" and "Again" at font 1. A letter is
 * as tall as the canvas and keeps its size in every layout; a joined word has
 * 174px of the 200 beside a copy, and all 200 in portrait.
 *
 * The canvas is 156 tall and not 162: a glyph's coordinates run to COORD_MAX
 * exactly, so its lowest point lands on drawY + drawH, and the start ring
 * drawn on it is a 6px circle. */
struct Layout {
    int16_t drawX, drawY, drawW, drawH;   // the tracing canvas
    int16_t captionX, captionY, captionW, captionH;   // the word or letter, in type
    int16_t barY, barW;                   // the progress bar, under the canvas
    /* The alphabet tabs, tabW x tabH: one column at tabX, tabStep apart, or
     * two and two when there is a second column at tabX2. */
    int16_t tabX, tabX2, tabY, tabW, tabH, tabStep;
    Rect prev, retry, next;
    Rect copy;                            // empty: Both, held sideways
    int16_t badgeMinW;                    // the "Great job" badge, at its narrowest
    /* What the letter may draw or erase in: the canvas and the gap beside it.
     * A dot on the canvas's edge has a stop, a ring and an arrow round it that
     * reach 7px further, and past the gap is a button or the copy. Upright
     * there is nothing beside the canvas. */
    constexpr Rect strip(int16_t w, int16_t h) const {
        return h > w ? Rect{0, 0, w, h}
                     : Rect{static_cast<int16_t>(drawX - STRIP_GAP), 0,
                            static_cast<int16_t>(drawW + 2 * STRIP_GAP), h};
    }
    /* The gap is 3; the pixel left over is for a panel that is not a whole
     * number of times the canvas, where a box may round a pixel wider. */
    static constexpr int16_t STRIP_GAP = 2;
    /* Where arrows may go: the canvas, less a margin so a head does not poke
     * into the caption above or the progress bar below. */
    constexpr int16_t arrowMinX() const { return static_cast<int16_t>(drawX - 2); }
    constexpr int16_t arrowMaxX() const { return static_cast<int16_t>(drawX + drawW + 2); }
    constexpr int16_t arrowMinY() const { return static_cast<int16_t>(drawY + 3); }
    constexpr int16_t arrowMaxY() const { return static_cast<int16_t>(barY - 7); }
};

constexpr int16_t BAR_H = 10;
constexpr Rect NOWHERE{0, 0, 0, 0};

constexpr Layout landscapeFor(Hand hand) {
    if (hand == Hand::Both) {
        return Layout{60, 52, 200, 156, 60, 31, 200, 19, 220, 120,
                      4, -1, 52, 52, 22, 26,
                      Rect{4, 168, 52, 22}, Rect{264, 52, 52, 22}, Rect{264, 78, 52, 22},
                      NOWHERE, 156};
    }
    const bool left = hand == Hand::Left;
    const int16_t column = left ? 4 : 264;
    const int16_t canvas = left ? 59 : 87;
    return Layout{canvas, 52, 174, 156, canvas, 31, 174, 19, 220, 120,
                  column, -1, 44, 52, 22, 26,
                  Rect{column, 152, 52, 22}, Rect{column, 178, 52, 22}, Rect{column, 204, 52, 22},
                  Rect{static_cast<int16_t>(left ? 236 : 2), 46, 82, 160}, 156};
}

constexpr Layout portraitFor(Hand hand) {
    const bool left = hand == Hand::Left;
    const bool both = hand == Hand::Both;
    /* The first of the three buttons in the row: they stand 56 apart. */
    const int16_t row = left ? 4 : both ? 38 : 72;
    const int16_t tabs = left || both ? 4 : 130;
    return Layout{6, 114, 228, 156,
                  tabs, 86, static_cast<int16_t>(both ? 52 : 106), 19, 282, 140,
                  tabs, static_cast<int16_t>(both ? 184 : tabs + 55), 34, static_cast<int16_t>(both ? 52 : 51), 22, 26,
                  Rect{row, 296, 52, 22}, Rect{static_cast<int16_t>(row + 56), 296, 52, 22},
                  Rect{static_cast<int16_t>(row + 112), 296, 52, 22},
                  Rect{static_cast<int16_t>(left ? 116 : both ? 60 : 4), 34, 120, 76}, 156};
}

/* While the question is up there is no letter to see: Right stands in. */
constexpr Layout layoutFor(int16_t w, int16_t h, Hand hand) {
    return h > w ? portraitFor(hand) : landscapeFor(hand);
}

/* Both hands, held sideways: the button that asks again, and a copy in place
 * of each column while somebody traces. */
constexpr Rect HANDS_BUTTON{264, 168, 52, 22};
constexpr Rect COPY_LEFT{4, 52, 52, 138};
constexpr Rect COPY_RIGHT{264, 52, 52, 138};
/* The clear between the two is a pixel wider all round than what it takes
 * away, which is how the d-pad's selector knows the buttons have gone. */
constexpr Rect around(const Rect& r) {
    return Rect{static_cast<int16_t>(r.x - 1), static_cast<int16_t>(r.y - 1),
                static_cast<int16_t>(r.w + 2), static_cast<int16_t>(r.h + 2)};
}

/* The part of a box that lies in another. */
constexpr Rect within(const Rect& r, const Rect& in) {
    const int16_t x0 = r.x > in.x ? r.x : in.x;
    const int16_t y0 = r.y > in.y ? r.y : in.y;
    const int16_t x1 = static_cast<int16_t>(r.x + r.w < in.x + in.w ? r.x + r.w : in.x + in.w);
    const int16_t y1 = static_cast<int16_t>(r.y + r.h < in.y + in.h ? r.y + r.h : in.y + in.h);
    return Rect{x0, y0, static_cast<int16_t>(x1 > x0 ? x1 - x0 : 0), static_cast<int16_t>(y1 > y0 ? y1 - y0 : 0)};
}

/* The question's three cards: side by side, or one under another. */
constexpr Rect handCard(uint8_t i, bool upright) {
    return upright ? Rect{8, static_cast<int16_t>(68 + i * 82), 224, 74}
                   : Rect{static_cast<int16_t>(8 + i * 104), 76, 96, 140};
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
/* A stroke that is one dot, as the one under some of the Hindi letters. No
 * printed or joined letter has one: their dots are short lines. */
constexpr int16_t LONE_DOT_R = 3;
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

constexpr Rect setTabRect(const Layout& l, uint8_t i) {
    const bool two = l.tabX2 >= 0;
    return Rect{two && i % 2 != 0 ? l.tabX2 : l.tabX,
                static_cast<int16_t>(l.tabY + (two ? i / 2 : i) * l.tabStep), l.tabW, l.tabH};
}

/* The dots of `stroke` between which the copy's green line grew since it was
 * last drawn, when `wasPoint` dots of it were done; `done` are done now. False
 * when no piece came due. A line joins two dots, so the first new piece begins
 * at the last dot that was done before. The copy's partial repaint takes this
 * in whatever help is on: with less of it the yellow part is one dot, and the
 * box round that alone cut every new green piece short. */
constexpr bool newInk(uint8_t wasPoint, uint8_t done, uint8_t& from, uint8_t& to) {
    if (done < 2 || done <= wasPoint) return false;
    from = static_cast<uint8_t>(wasPoint > 0 ? wasPoint - 1 : 0);
    to = static_cast<uint8_t>(done - 1);
    return true;
}

/* test/host/tracing_hand_test.cpp holds the six layouts: nothing overlaps or
 * leaves the canvas, and the copy is never on the hand's side. */
static_assert(WORD_FRAME_W == landscapeFor(Hand::Both).drawW && WORD_FRAME_H == landscapeFor(Hand::Both).drawH,
              "words are laid out in landscape's widest canvas");

}   // namespace LetterTracerLayout
