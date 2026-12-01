// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#pragma once

#include <stdint.h>

#include "ui/Ui.h"

/* CLOCKS THAT ARE DRAWN, NOT TYPESET.
 *
 * The lock screen and the screen savers show the time large. A font cannot do
 * that here: TFT_eSPI's 7-segment font 7 is not loaded on the PC and handheld
 * builds (they draw nothing for fonts 6-8), and font 4 scaled up is blocks. So
 * a digit is seven segments of filled rounded rectangles, sized by its box --
 * the same on a 2.8-inch board, a 4-inch one and a 1080p screen, and smoothed
 * where the platform smooths shapes.
 *
 * Every clock here repaints only what changed. A clock that wiped its box
 * every second would be a flash a second on a screen whose whole job is to be
 * looked at while nothing happens.
 *
 * Nothing in this file allocates or reads the time: the caller passes hours,
 * minutes and seconds (Clock::now()) and the colours, so the same drawing
 * serves a themed lock screen and a black saver. */
namespace ClockArt {

/* The ink for a clock: what its cards or its face are filled with, the
 * digits or hands on them, and the ground around them. */
struct Colours {
    uint16_t ground;
    uint16_t card;
    uint16_t ink;
    uint16_t dim;   // the dial's ring and minute dots, the digital clock's seconds
    /* The seconds hand: a warm amber unless a caller says otherwise. */
    uint16_t accent = 0xFD48;
};

/* One figure, 0-9, one of the letters 'A', 'P' and 'M', or a currency sign
 * -- 'D' dollar, 'E' euro, 'Y' yen and yuan, 'L' pound, 'R' rupee: the
 * panel fonts have the dollar alone, and Money asks in six -- in the box
 * (x, y, w, h). The figure is filled as ONE shape: each pixel is lit by how
 * far it lies inside the stroke, and the pixels on its edge are blended with
 * the colour behind them -- `bgTop` above `splitY`, `bgBottom` from it down,
 * which is how a flip card's two leaves are told apart. `glyph` < 0 or
 * unknown draws nothing. */
void drawGlyph(Ui::Renderer& tft, int16_t x, int16_t y, int16_t w, int16_t h, int8_t glyph,
               uint16_t ink, uint16_t bgTop, uint16_t bgBottom, int16_t splitY,
               float lineWeight = 0.0f);
/* `lineWeight` > 0 draws the figure as ONE LINE of that width -- no nib, the
 * same weight all the way round, as the product mark is drawn. 0 keeps the
 * broad nib. */

/* A straight stroke with round ends, `width` across, smooth on every
 * platform; `bg` is what its edge is blended with. */
void strokeLine(Ui::Renderer& tft, float x0, float y0, float x1, float y1, float width,
                uint16_t ink, uint16_t bg);
inline void drawDigit(Ui::Renderer& tft, int16_t x, int16_t y, int16_t w, int16_t h, int8_t digit,
                      uint16_t ink, uint16_t bg) {
    drawGlyph(tft, x, y, w, h, digit, ink, bg, bg, static_cast<int16_t>(y + h));
}

/* A FLIP CLOCK, DRAWN IN LINES like the product mark: one card per digit, as
 * on a real one -- HH:MM:SS is six cards in three pairs, the hours with a
 * leading zero -- each card an outline with a notch at each side for its
 * hinge, its figure one line of even weight, and a small AM/PM card. No fill,
 * no shading: a card is the ground inside an outline.
 *
 * When a card's value changes it FLIPS, and the flip is drawn: the old upper
 * leaf folds down onto the hinge, uncovering the new value behind it, then
 * the new lower leaf falls from the hinge over the old one -- FLIP_STEPS
 * pictures across FLIP_MS, each leaf squashed towards the hinge and darkened
 * as it turns edge-on. Only that card is repainted, and only the leaf that is
 * moving; the other cards are not touched. */
class FlipClock {
public:
    static constexpr uint32_t FLIP_MS = 320;
    static constexpr uint8_t FLIP_STEPS = 8;   // four folding down, four falling
    /* Six digit cards -- hours, minutes and seconds, tens then units -- and
     * the small AM/PM card beside the seconds, which flips like the others
     * when the morning turns into afternoon. */
    static constexpr uint8_t CARDS = 7;
    static constexpr uint8_t AMPM = 6;

    /* Lay out in a box `width` wide with its top at `y`, centred on `cx`. The
     * height follows from the width, up to `maxH`. */
    void layout(int16_t cx, int16_t y, int16_t width, int16_t maxH);
    Rect bounds() const { return bounds_; }
    /* Forget what is on the panel: the next tick() paints every card. */
    void invalidate();
    /* Paint what changed. `hour24` is 0-23; the cards show 12-hour time with
     * AM or PM in the hour card's corner. Call every frame. */
    void tick(Ui::Renderer& tft, uint8_t hour24, uint8_t minute, uint8_t second,
              uint32_t nowMs, const Colours& c);
    /* Repaint the cards whose boxes meet `r` -- a ball flew through them. */
    void repairUnder(const Rect& r);

private:
    void paintCard(Ui::Renderer& tft, uint8_t card, int16_t value, bool topOnly,
                   const Colours& c);
    /* One picture of a turning leaf: `upper` folding down (or the lower one
     * falling), showing `value`, at `k` hundredths of its full height. */
    void paintLeaf(Ui::Renderer& tft, uint8_t card, int16_t value, bool upper, uint8_t k,
                   const Colours& c);
    void paintFaces(Ui::Renderer& tft, uint8_t card, int16_t value, int16_t clipY, int16_t clipH,
                    uint16_t upperFill, uint16_t lowerFill, const Colours& c);
    void paintColons(Ui::Renderer& tft, const Colours& c);

    Rect bounds_{0, 0, 0, 0};
    Rect cards_[7];
    int16_t shown_[7] = {-1, -1, -1, -1, -1, -1, -1};    // value before this flip; -1 nothing
    int16_t target_[7] = {-1, -1, -1, -1, -1, -1, -1};   // value it is turning to
    uint32_t flipStart_[7] = {0, 0, 0, 0, 0, 0, 0};      // 0: not turning
    uint8_t stepDrawn_[7] = {0, 0, 0, 0, 0, 0, 0};
    bool colonsDrawn_ = false;
};

/* A NUMBERED DIAL, light on dark: a thin ring, a dot for every minute, every
 * hour numbered in the flip clock's line figures, plain straight hands with
 * round ends, and a fine seconds hand in the accent that SWEEPS -- it moves
 * every frame, not once a second.
 *
 * The face is painted once. After that a tick() takes off only the hands that
 * moved (drawing them again in the ground), puts back whatever they crossed --
 * a numeral, a dot, the other hands -- and draws the hands. Nothing else on
 * the panel is touched, so a sweep at the frame rate is a strip of pixels a
 * frame, not a repaint. */
class AnalogClock {
public:
    void layout(int16_t cx, int16_t cy, int16_t radius);
    Rect bounds() const;
    void invalidate() { faceDrawn_ = false; }
    void tick(Ui::Renderer& tft, uint8_t hour24, uint8_t minute, uint8_t second,
              uint32_t nowMs, const Colours& c);

private:
    struct Hand {
        float x0, y0, x1, y1, w;
    };
    Hand hourHand(int16_t deg10) const;
    Hand minuteHand(int16_t deg10) const;
    Hand secondHand(int16_t deg10) const;
    Rect numeralBox(uint8_t hour) const;
    void paintFace(Ui::Renderer& tft, const Colours& c);
    void repairUnder(Ui::Renderer& tft, const Hand& gone, const Colours& c);

    int16_t cx_ = 0, cy_ = 0, r_ = 0;
    bool faceDrawn_ = false;
    int16_t drawn_[3] = {-1, -1, -1};   // hour, minute, second, in tenths of a degree
    int16_t lastSecond_ = -1;
    uint32_t secondStartMs_ = 0;
};

/* A DIGITAL CLOCK: HH:MM in big segments and the seconds smaller beside
 * them. A digit is repainted only when it changes. */
class DigitalClock {
public:
    void layout(int16_t cx, int16_t cy, int16_t width);
    Rect bounds() const { return bounds_; }
    void invalidate();
    void tick(Ui::Renderer& tft, uint8_t hour24, uint8_t minute, uint8_t second,
              const Colours& c);

private:
    Rect bounds_{0, 0, 0, 0};
    Rect boxes_[6];
    int8_t shown_[6] = {-2, -2, -2, -2, -2, -2};
    bool colonDrawn_ = false;
    Rect colon_{0, 0, 0, 0};
    bool pmShown_ = false;
    bool pmDrawn_ = false;
};

}   // namespace ClockArt
