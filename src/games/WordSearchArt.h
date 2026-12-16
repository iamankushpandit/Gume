// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#pragma once

/* Word Search: the little scene that plays across a word's cells when it is
 * found -- waves for SEA, a fish swimming along FISH, a star twinkling in
 * each letter of STAR. Which scene a word gets is data (WordSearchScenes.h);
 * this is how each one is drawn.
 *
 * A scene is drawn one cell at a time and only ever inside that cell: the
 * cell's box is painted whole in the scene's ground, then everything else is
 * drawn through a viewport a pixel inside the box. So a fish crossing from
 * one letter to the next is drawn in both, clipped to each, and nothing
 * outside the word's cells is touched, whichever of the eight ways the word
 * runs. Every frame is idempotent for its step: no state, no allocation. */

#include <stdint.h>

#include "ui/Ui.h"
#include "WordSearchScenes.h"

namespace WordSearchArt {

/* A scene plays in STEPS frames over PLAY_MS, then the cells go back to
 * the found look with their letters. About 24 a second. */
constexpr uint8_t STEPS = 24;
constexpr uint32_t PLAY_MS = 1000;

/* The word's line on the canvas: the centre of its first letter's cell and
 * the step from one letter's centre to the next -- which is how a scene that
 * travels knows which way the word reads. */
struct Path {
    int16_t x0, y0;
    int16_t sx, sy;
    uint8_t n;          // letters
};

/* Paints the whole of `box` (letter k of the word) as frame `step`. */
void drawCell(Ui::Renderer& tft, const Rect& box, const WordSearch::WordArt& art,
              const Path& path, uint8_t k, uint8_t step);

}  // namespace WordSearchArt
