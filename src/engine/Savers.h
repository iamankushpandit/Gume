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

#include "ui/ClockArt.h"
#include "ui/Ui.h"

class Board;

/* THE SCREEN SAVERS, beside the self-playing Pong the runtime has always had.
 *
 * Which one runs is a device setting (Board::saverStyle(), Settings -> Power,
 * the console's `saver_style`), unless the administrator gave the player
 * using the console one of their own (Board::activeSaverStyle()). Either is
 * stored as the Style's number: entries are
 * APPENDED, never reordered, for the same reason as the themes -- a console
 * that had chosen one must not come back up on another.
 *
 * Every saver draws on black whatever the theme: it is up for hours and black
 * is what lets an LCD's lamp be the only thing lit. Every one repaints only
 * what moved, because a saver that wipes the panel is a flashing screen in a
 * dark room. Every one that does not move across the whole panel drifts a
 * little every few minutes instead, so that nothing stands on the same pixels
 * all night. The four with a clock read the time from Clock::now(), which is
 * NTP's once it has run and the build-time estimate before. */
namespace Savers {

enum class Style : uint8_t {
    PongClock = 0,   // the rally, with a flip clock over it (the default)
    Pong = 1,        // the rally alone
    Flip = 2,        // a large flip clock
    Analog = 3,      // a face with hands
    Digital = 4,     // large segment digits in a colour that changes each minute
    Bounce = 5,      // the mark on a card, bouncing off the edges
    Stars = 6,       // flying through stars
    Count = 7,
};

/* For Settings' button and the console: never null. */
const char* name(Style s);
const char* key(Style s);
Style fromStored(uint8_t value);
/* The Pong rally is drawn by the runtime (AppRuntimeScreenSaver.cpp). */
inline bool isPong(Style s) { return s == Style::PongClock || s == Style::Pong; }

/* What a saver keeps between frames. One instance, owned by the runtime. */
struct State {
    Style style = Style::PongClock;
    ClockArt::FlipClock flip;
    ClockArt::AnalogClock analog;
    ClockArt::DigitalClock digital;
    int16_t driftX = 0, driftY = 0;
    /* Where a still saver's mark and date sit: worked out with the clock in
     * layoutStill(), so the three are spaced evenly. */
    int16_t markCx = 0, markCy = 0, dateY = 0;
    uint32_t nextDriftMs = 0;
    uint8_t colour = 0;
    int16_t lastMinute = -1;
    // Bounce
    int16_t bx = 0, by = 0, bdx = 1, bdy = 1, bw = 0, bh = 0;
    // Stars: positions in 1/16 px relative to the centre, and where each was drawn.
    struct Star { int16_t x, y, vx, vy, px, py; uint16_t ink; };
    static constexpr uint8_t STAR_COUNT = 56;
    Star stars[STAR_COUNT];
    // The battery badge in the top right corner.
    int8_t batteryDrawn = -2;
    int8_t chargerDrawn = -2;
    uint32_t batteryAtMs = 0;
};

/* A SMALL LIVE COPY OF A SAVER, for Settings to show beside the button that
 * picks one. It runs the same idea at the size of a box -- the clocks are the
 * same ClockArt classes laid out smaller, the rally and the stars are the
 * same motions -- and draws nothing outside `area`. It never touches the LED:
 * the console's light belongs to the real saver, not to a picture of it. */
struct Preview {
    Style style = Style::PongClock;
    Rect area{0, 0, 0, 0};
    bool live = false;
    ClockArt::FlipClock flip;
    ClockArt::AnalogClock analog;
    ClockArt::DigitalClock digital;
    // The rally: a ball and two paddles, in the part of the area under any clock.
    Rect court{0, 0, 0, 0};
    int16_t ballX = 0, ballY = 0, ballDx = 2, ballDy = 1;
    int16_t padL = 0, padR = 0;          // paddle tops
    int16_t drawnBallX = -1, drawnBallY = -1, drawnPadL = -1, drawnPadR = -1;
    // Bounce
    int16_t bx = 0, by = 0, bdx = 1, bdy = 1, bw = 0, bh = 0;
    uint8_t colour = 0;
    int16_t lastMinute = -1;
    uint32_t nextStepMs = 0;
    static constexpr uint8_t STAR_COUNT = 22;
    State::Star stars[STAR_COUNT];
};

/* Paint `style` into `area` from scratch: the box is cleared to black first. */
void previewBegin(Preview& p, Ui::Renderer& tft, const Rect& area, Style style, uint32_t nowMs);
/* Move it on; call every frame while the box is on the panel. Clips itself. */
void previewFrame(Preview& p, Ui::Renderer& tft, uint32_t nowMs);

/* A non-Pong saver's first frame, after the panel was cleared to black. */
void begin(State& s, Ui::Renderer& tft, Board& board, uint32_t nowMs);
/* Every frame while it is up. */
void frame(State& s, Ui::Renderer& tft, Board& board, uint32_t nowMs);

/* The colours every clock on a saver is drawn in: light cards on black. */
ClockArt::Colours saverClockColours();
/* The rally's six colours, which the Digital and Bounce savers cycle too. */
uint16_t rallyColour(uint8_t index);
void rallyLed(Board& board, uint8_t index);

/* The battery badge in the top right corner of a black panel; draws only
 * when the reading changed, or when `force`. Returns the box it occupies. */
Rect drawCornerBattery(State& s, Ui::Renderer& tft, Board& board, bool force);

}   // namespace Savers
