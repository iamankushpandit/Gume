// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#pragma once

/* Word Search: every rectangle on the screen, for one player and for two. */

#include "LevelGoal.h"
#include "ui/Ui.h"
#include "WordSearchTurns.h"

namespace WordSearch {

/* Two arrangements, one per canvas (Game::playsInPortrait()). Landscape: the
 * grid on the left, the level and the word list in a column on the right,
 * Hint at its foot. Portrait: the grid on top, the level under it, and the
 * words in two columns beside Hint. In both the grid's area is fixed and a
 * puzzle's cells are sized to fill it, so nothing else moves whatever the
 * level. Every rectangle on the screen comes from here, with the canvas the
 * frame has -- a device pivoted mid-puzzle redraws the same puzzle. */
struct Layout {
    Rect area;              // where the grid may go
    Rect level;             // "Level 5"
    Rect name;              // the level's name, or "All found!"
    Rect goal;              // how many puzzles to the next level: dots, then "3 to go"
    int16_t wordsX, wordsY; // the first word's row
    int16_t wordW;          // one column of words
    uint8_t perColumn;      // words before the list turns a column
    Rect hint;
    /* The button that has a line judged: two players, and no list, where it
     * is over Hint's place. */
    Rect check;
    /* Two players only: what just happened or whose turn it is, over the
     * grid; and the two scores. */
    Rect message;
    Rect chip[2];
};
constexpr int16_t WORD_STEP = 17;
/* In landscape the goal stands where the list would start, and the list
 * starts this much lower. The top level has no next one, so no goal, and the
 * room goes to its eighth word. */
constexpr int16_t GOAL_H = 21;
/* The goal's dots are every quiz's (LevelGoal.h): here, one for each right
 * puzzle a level takes. */
constexpr uint8_t GOAL_DOTS = LevelGoal::DOTS;
constexpr int16_t DOT_STEP = LevelGoal::DOT_STEP;
constexpr int16_t MAX_CELL = 28;

constexpr Layout layoutFor(int16_t w, int16_t h) {
    return h > w
        ? Layout{Rect{6, 36, static_cast<int16_t>(w - 12), 180},
                 Rect{6, 218, 56, 18}, Rect{64, 222, 70, 12},
                 Rect{134, 221, static_cast<int16_t>(w - 134), 14},
                 6, 238, 80, 4,
                 Rect{static_cast<int16_t>(w - 6 - 68), 276, 68, 28},
                 Rect{static_cast<int16_t>(w - 6 - 68), 242, 68, 28}, {}, {}}
        : Layout{Rect{6, 36, 232, 198},
                 Rect{244, 34, static_cast<int16_t>(w - 250), 18},
                 Rect{244, 52, static_cast<int16_t>(w - 250), 12},
                 Rect{244, 66, static_cast<int16_t>(w - 250), GOAL_H},
                 244, 66, static_cast<int16_t>(w - 250), MAX_WORDS,
                 Rect{244, 206, static_cast<int16_t>(w - 250), 28},
                 Rect{244, 172, static_cast<int16_t>(w - 250), 28}, {}, {}};
}

/* Both arrangements against their canvases: a six-letter word at font 2
 * (about 50px) in its column, the list clear of Hint and of the canvas, the
 * grid on the canvas, and no cell under 12px -- too small to press, and
 * under the d-pad's smallest stop. */
constexpr bool fits(const Layout& l, int16_t w, int16_t h) {
    const uint8_t columns = static_cast<uint8_t>((MAX_WORDS + l.perColumn - 1) / l.perColumn);
    const int16_t listBottom = static_cast<int16_t>(l.wordsY + l.perColumn * WORD_STEP);
    const int16_t listRight = static_cast<int16_t>(l.wordsX + columns * l.wordW);
    const bool clearOfHint = columns == 1 ? listBottom <= l.hint.y : listRight <= l.hint.x;
    const bool goalFits = h > w
        ? l.goal.y + l.goal.h <= l.wordsY && l.name.x + l.name.w <= l.goal.x
        : l.goal.y == l.wordsY && l.wordsY + GOAL_H + (MAX_WORDS - 1) * WORD_STEP <= l.hint.y;
    return goalFits && l.goal.x + l.goal.w <= w && l.goal.w >= GOAL_DOTS * DOT_STEP && l.wordW >= 64 && clearOfHint && listBottom <= h && l.hint.y + l.hint.h <= h &&
           l.area.x + l.area.w <= w &&
           (h > w ? l.area.y + l.area.h <= l.level.y : l.area.x + l.area.w <= l.level.x) &&
           l.area.y + l.area.h <= h &&
           l.area.w / MAX_COLS >= 12 && l.area.h / MAX_ROWS >= 12;
}
static_assert(fits(layoutFor(GAME_CANVAS_WIDTH, GAME_CANVAS_HEIGHT), GAME_CANVAS_WIDTH, GAME_CANVAS_HEIGHT),
              "the landscape layout does not fit");
static_assert(fits(layoutFor(GAME_CANVAS_HEIGHT, GAME_CANVAS_WIDTH), GAME_CANVAS_HEIGHT, GAME_CANVAS_WIDTH),
              "the portrait layout does not fit");

/* With no list. The level is one block and the words are another, with a rule
 * between them, or "6 to go" would be read as words. In landscape the level's
 * is made smaller for it: its dots without the number under them, and for
 * more than six words without the level's name. The buttons are a little
 * lower too. The words start at wordsY with how many are found. */
constexpr int16_t RULE_GAP = 3;             // over the rule, and under it
constexpr Layout layoutForNoList(int16_t w, int16_t h, uint8_t words, bool goal) {
    Layout l = layoutFor(w, h);
    if (h > w) {
        l.wordsY = 241;
        return l;
    }
    l.hint = Rect{l.hint.x, 212, l.hint.w, 23};
    l.check = Rect{l.check.x, 185, l.check.w, 23};
    if (words > 6) l.name.h = 0;
    l.goal = Rect{l.goal.x, static_cast<int16_t>(l.name.y + l.name.h), l.goal.w, static_cast<int16_t>(goal ? 10 : 0)};
    l.wordsY = static_cast<int16_t>(l.goal.y + l.goal.h + 2 * RULE_GAP);
    return l;
}

/* "1 of 3 words", and under it a line for each hidden word, as far apart as a
 * list's rows are if there is room. Rows left over are for words nobody hid.
 * The words are capitals, 10 pixels high at font 2 and more on a large
 * panel: closer than 14 they touch. */
struct Lines {
    Rect count;
    int16_t x, y, w, pitch;
    uint8_t perColumn, rows;
    constexpr Rect at(uint8_t i) const {
        return Rect{static_cast<int16_t>(x + i / perColumn * w), static_cast<int16_t>(y + i % perColumn * pitch), w, pitch};
    }
};
constexpr int16_t COUNT_H = 14;
constexpr int16_t LEAST_PITCH = 14;
constexpr Lines linesFor(const Layout& l, uint8_t words) {
    const int16_t y = static_cast<int16_t>(l.wordsY + COUNT_H);
    if (l.perColumn < MAX_WORDS) {
        return Lines{Rect{l.wordsX, l.wordsY, static_cast<int16_t>(2 * l.wordW), COUNT_H},
                     l.wordsX, y, l.wordW, 16, l.perColumn, MAX_WORDS};
    }
    const int16_t room = static_cast<int16_t>(l.check.y - y);
    const int16_t share = static_cast<int16_t>(room / (words > 0 ? words : 1));
    const int16_t pitch = share < WORD_STEP ? share : WORD_STEP;
    const uint8_t rows = static_cast<uint8_t>(room / pitch);
    return Lines{Rect{l.wordsX, l.wordsY, l.wordW, COUNT_H}, l.wordsX, y, l.wordW, pitch, rows, rows};
}
/* Every level's lines, clear of the buttons and on the canvas. */
constexpr bool fitsNoList(int16_t w, int16_t h) {
    for (uint8_t level = 1; level <= LEVEL_COUNT; ++level) {
        const uint8_t words = LEVELS[level - 1].words;
        const Layout l = layoutForNoList(w, h, words, level < LEVEL_COUNT);
        const Lines n = linesFor(l, words);
        const Rect last = n.at(static_cast<uint8_t>((words < n.perColumn ? words : n.perColumn) - 1));
        if (l.check.y + l.check.h + Ui::BUTTON_SHADOW_DY > l.hint.y || l.hint.y + l.hint.h + Ui::BUTTON_SHADOW_DY > h) return false;
        if (words > n.rows || n.pitch < LEAST_PITCH || last.y + last.h > h) return false;
        if (l.level.y + l.level.h > n.count.y - 2 * RULE_GAP + 1 || l.goal.y + l.goal.h > n.count.y - 2 * RULE_GAP) return false;
        if (h > w ? n.x + 2 * n.w > l.check.x : last.y + last.h > l.check.y) return false;
    }
    return true;
}
static_assert(fitsNoList(GAME_CANVAS_WIDTH, GAME_CANVAS_HEIGHT) && fitsNoList(GAME_CANVAS_HEIGHT, GAME_CANVAS_WIDTH),
              "the layout with no list does not fit");

/* The same two arrangements for two players: a line of words over the grid,
 * a score each where the level was, four words, and Hint and Check. */
constexpr Layout layoutForTwo(int16_t w, int16_t h) {
    return h > w
        ? Layout{Rect{6, 52, static_cast<int16_t>(w - 12), 166}, {}, {}, {},
                 6, 254, 78, 2,
                 Rect{static_cast<int16_t>(w - 6 - 68), 254, 68, 26},
                 Rect{static_cast<int16_t>(w - 6 - 68), 285, 68, 28},
                 Rect{6, 32, static_cast<int16_t>(w - 12), 18},
                 {Rect{6, 222, 111, 27}, Rect{static_cast<int16_t>(w - 6 - 111), 222, 111, 27}}}
        : Layout{Rect{6, 52, 232, 184}, {}, {}, {},
                 244, 97, static_cast<int16_t>(w - 250), WORDS_FOR_TWO,
                 Rect{244, 169, static_cast<int16_t>(w - 250), 28},
                 Rect{244, 203, static_cast<int16_t>(w - 250), 28},
                 Rect{6, 32, 232, 18},
                 {Rect{244, 34, static_cast<int16_t>(w - 250), 27},
                  Rect{244, 65, static_cast<int16_t>(w - 250), 27}}};
}

/* The words clear of the scores, of both buttons and of the canvas; the grid
 * between the message and what is under it; no cell under 12px. */
constexpr bool fitsTwo(const Layout& l, int16_t w, int16_t h) {
    const uint8_t columns = static_cast<uint8_t>((WORDS_FOR_TWO + l.perColumn - 1) / l.perColumn);
    const int16_t listBottom = static_cast<int16_t>(l.wordsY + l.perColumn * WORD_STEP);
    const int16_t listRight = static_cast<int16_t>(l.wordsX + columns * l.wordW);
    return (columns == 1 ? listBottom <= l.hint.y : listRight <= l.hint.x) && listBottom <= h &&
           l.chip[1].y + l.chip[1].h < l.wordsY && l.chip[1].y + l.chip[1].h < l.hint.y &&
           l.hint.y + l.hint.h + Ui::BUTTON_SHADOW_DY <= l.check.y &&
           l.check.y + l.check.h + Ui::BUTTON_SHADOW_DY <= h && l.message.y + l.message.h <= l.area.y &&
           (h > w ? l.area.y + l.area.h <= l.chip[0].y : l.area.x + l.area.w <= l.chip[0].x) &&
           l.area.y + l.area.h <= h && l.area.w / MAX_COLS >= 12 && l.area.h / MAX_ROWS >= 12;
}
static_assert(fitsTwo(layoutForTwo(GAME_CANVAS_WIDTH, GAME_CANVAS_HEIGHT), GAME_CANVAS_WIDTH, GAME_CANVAS_HEIGHT),
              "the landscape layout for two does not fit");
static_assert(fitsTwo(layoutForTwo(GAME_CANVAS_HEIGHT, GAME_CANVAS_WIDTH), GAME_CANVAS_HEIGHT, GAME_CANVAS_WIDTH),
              "the portrait layout for two does not fit");

}  // namespace WordSearch
