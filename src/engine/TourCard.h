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

#include "engine/SetupFlow.h"

/* The card the tour's words are on: how tall it is, and where it goes so that
 * it hides nothing its page puts a ring round.
 *
 * Pure C++ with no Arduino, so test/host/tour_card_test.cpp checks it on a
 * PC. SetupTour.cpp measures the words and draws; this is the arithmetic. */
namespace TourCard {

constexpr int16_t EDGE = 8;         // the card's, from the panel's
constexpr int16_t PAD = 8;          // inside the card
constexpr int16_t BUTTON_H = 24;
constexpr int16_t GROUND = 3;       // cleared round the card, so it stands off the picture
constexpr int16_t RING = 4;         // how far the ring reaches past what it is round
constexpr uint8_t MAX_LINES = 7;

/* THE MOST LINES A PAGE'S WORDS MAY TAKE, in every language, on the two
 * smallest panels: 240x320 held upright, and 320x240. The card is as tall as
 * its words, so past this it hides what its page is about: under a tile in
 * the middle row of three on 240 rows there is room for a card of two lines.
 * The Cards page is held to a tile in ANY row, because Expansions stands
 * where its translated title sorts it.
 *
 * NOBODY CHOOSES THESE. Each is all that fits, up to MAX_LINES:
 * tour_card_test.cpp works them out from the rows the launcher, the player
 * picker and a player's list are laid out in, and prints the right number
 * when one is wrong. tools/check_lang.py holds every page's words to them,
 * the English too (tour_overruns() in tools/lang_fit.py reads this table). */
struct Most {
    SetupFlow::TourPage page;
    uint8_t upright;
    uint8_t wide;
};
constexpr Most MOST_LINES[] = {
    {SetupFlow::TourPage::Tiles, 4, 4},
    {SetupFlow::TourPage::Group, 4, 4},
    {SetupFlow::TourPage::Pages, 7, 5},
    {SetupFlow::TourPage::Name, 7, 7},
    {SetupFlow::TourPage::Lock, 7, 7},
    {SetupFlow::TourPage::Gear, 7, 7},
    {SetupFlow::TourPage::Game, 7, 7},
    {SetupFlow::TourPage::Picker, 7, 3},
    {SetupFlow::TourPage::Edit, 7, 3},
    {SetupFlow::TourPage::Games, 7, 4},
    {SetupFlow::TourPage::Cards, 3, 2},
};

/* Ui::wrapLines() answers how many lines the words NEED and writes no more
 * than it is given room for, so what is counted and drawn is this many and
 * never what it answered. */
constexpr uint8_t linesShown(uint8_t needed) { return needed < MAX_LINES ? needed : MAX_LINES; }

constexpr int16_t height(uint8_t lines, int16_t lineH) {
    return static_cast<int16_t>(PAD + lines * lineH + 4 + BUTTON_H + PAD);
}

/* Whether a card at `y`, with the ground cleared round it, leaves the rows
 * from `ringTop` up to `ringBottom` alone. */
constexpr bool clears(int16_t y, int16_t cardH, int16_t ringTop, int16_t ringBottom) {
    return y - GROUND >= ringBottom || y + cardH + GROUND <= ringTop;
}

/* Whole, with at least a row of the panel to be seen above it and below. */
constexpr bool onPanel(int16_t y, int16_t cardH, int16_t panelH) {
    return y > 0 && y + cardH < panelH;
}

/* The card's top row: at the foot of the panel; nearer the panel's edge than
 * that, where the ring needs the rows; under the header; over the header, no
 * further up than the ring makes it. Where it can be clear of the ring
 * nowhere, on the side of it with more room. */
constexpr int16_t top(int16_t panelH, int16_t headerH, int16_t ringTop, int16_t ringBottom,
                      int16_t cardH) {
    const int16_t foot = static_cast<int16_t>(panelH - EDGE - cardH);
    if (clears(foot, cardH, ringTop, ringBottom)) return foot;
    const int16_t below = static_cast<int16_t>(ringBottom + GROUND);
    if (onPanel(below, cardH, panelH)) return below;
    const int16_t above = static_cast<int16_t>(ringTop - GROUND - cardH);
    if (above >= headerH) return headerH;
    if (onPanel(above, cardH, panelH)) return above;
    return panelH - ringBottom >= ringTop ? foot : headerH;
}

}   // namespace TourCard
