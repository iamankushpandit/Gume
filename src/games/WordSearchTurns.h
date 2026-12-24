// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#pragma once

/* Word Search for two players passing one console: the rules. Pure C++ like
 * WordSearchCourse.h, and proved by test/host/word_search_turns_test.cpp.
 *
 * AS PLAYED
 *
 *  - A puzzle hides WORDS_FOR_TWO words, on the grid and in the directions of
 *    the level the player who opened the game is on. Nothing here moves that
 *    level or a best score.
 *  - Players 1 and 2 take turns. A turn is one line across the grid, marked
 *    from end to end, and the turn passes whatever the line turns out to be:
 *      Exact    a hidden word and nothing else: a point to its finder.
 *      Extra    a hidden word with more letters on either end of it: the
 *               point, and the word, go to the other player. Two words in one
 *               such line both go.
 *      NoWord   no word still to be found inside it: no point for anybody.
 *  - Three lines are not an answer, and the turn stays: one under three
 *    letters (no word is that short, so it was a slip of the finger), one
 *    that is not straight, and a word already found.
 *  - Every word ends as somebody's, so the four always make four points. Two
 *    each is a draw.
 *  - The points start again with every puzzle; what is counted across them is
 *    puzzles won. The other player starts the next one. */

#include <stdint.h>

#include "WordSearchCourse.h"

namespace WordSearch {

constexpr uint8_t WORDS_FOR_TWO = 4;
/* The shortest word there is, and so the shortest line that is an answer. */
constexpr uint8_t SHORTEST = 3;
constexpr uint8_t NOBODY = 0xFF;

enum class Verdict : uint8_t { Slip, FoundAlready, Exact, Extra, NoWord };

struct Judged {
    Verdict verdict = Verdict::Slip;
    uint8_t words = 0;      // a bit per word: the one found, or those given away
};

/* Is (r, c) on the straight line between two cells that are inLine()? */
inline bool onSegment(uint8_t r1, uint8_t c1, uint8_t r2, uint8_t c2, uint8_t r, uint8_t c) {
    const int dr = (r2 > r1) - (r2 < r1), dc = (c2 > c1) - (c2 < c1);
    const int down = r2 > r1 ? r2 - r1 : r1 - r2, across = c2 > c1 ? c2 - c1 : c1 - c2;
    const int steps = down > across ? down : across;
    for (int k = 0; k <= steps; ++k) {
        if (r1 + dr * k == r && c1 + dc * k == c) return true;
    }
    return false;
}

/* What a line marked from one cell to another is worth. `found` has a bit
 * for each word already somebody's. */
inline Judged judge(const Puzzle& p, uint8_t found, uint8_t r1, uint8_t c1, uint8_t r2, uint8_t c2) {
    Judged out;
    if (!inLine(r1, c1, r2, c2)) return out;
    const uint8_t down = static_cast<uint8_t>(r2 > r1 ? r2 - r1 : r1 - r2);
    const uint8_t across = static_cast<uint8_t>(c2 > c1 ? c2 - c1 : c1 - c2);
    if ((down > across ? down : across) + 1 < SHORTEST) return out;

    const int8_t exact = wordAt(p, r1, c1, r2, c2);
    if (exact >= 0) {
        const uint8_t bit = static_cast<uint8_t>(1u << exact);
        out.verdict = (found & bit) != 0 ? Verdict::FoundAlready : Verdict::Exact;
        out.words = (found & bit) != 0 ? 0 : bit;
        return out;
    }
    for (uint8_t i = 0; i < p.count; ++i) {
        const Placed& w = p.words[i];
        if ((found & (1u << i)) == 0 && onSegment(r1, c1, r2, c2, w.row, w.col) &&
            onSegment(r1, c1, r2, c2, w.endRow(), w.endCol())) {
            out.words = static_cast<uint8_t>(out.words | (1u << i));
        }
    }
    out.verdict = out.words != 0 ? Verdict::Extra : Verdict::NoWord;
    return out;
}

/* The two players' side of a puzzle, and the puzzles they have won. Players
 * are 0 and 1 here, and 1 and 2 on the screen. */
struct Match {
    uint8_t owned[2] = {0, 0};     // a bit per word, each player's
    uint8_t turn = 0;
    uint8_t starter = 0;
    uint16_t won[2] = {0, 0};      // puzzles, since the game was opened

    uint8_t found() const { return static_cast<uint8_t>(owned[0] | owned[1]); }
    uint8_t score(uint8_t player) const {
        uint8_t n = 0;
        for (uint8_t b = owned[player & 1]; b != 0; b = static_cast<uint8_t>(b & (b - 1))) ++n;
        return n;
    }
    uint8_t ownerOf(uint8_t word) const {
        if ((owned[0] & (1u << word)) != 0) return 0;
        return (owned[1] & (1u << word)) != 0 ? 1 : NOBODY;
    }
    static uint8_t other(uint8_t player) { return static_cast<uint8_t>(player ^ 1); }

    /* The words go to whoever the line gave them to; the turn does not move
     * yet, so the screen can show what happened first. True if the line was
     * an answer, and the turn is to pass. */
    bool take(const Judged& j) {
        if (j.verdict == Verdict::Exact) {
            owned[turn] = static_cast<uint8_t>(owned[turn] | j.words);
        } else if (j.verdict == Verdict::Extra) {
            owned[other(turn)] = static_cast<uint8_t>(owned[other(turn)] | j.words);
        }
        return j.verdict == Verdict::Exact || j.verdict == Verdict::Extra || j.verdict == Verdict::NoWord;
    }
    void pass() { turn = other(turn); }

    bool over(uint8_t count) const { return found() == (1u << count) - 1; }
    /* Who has more words: NOBODY for a draw. */
    uint8_t winner() const {
        const uint8_t a = score(0), b = score(1);
        return a == b ? NOBODY : a > b ? 0 : 1;
    }
    /* Once, when the puzzle ends. */
    void countPuzzle() {
        const uint8_t w = winner();
        if (w != NOBODY) ++won[w];
    }
    void nextPuzzle() {
        owned[0] = owned[1] = 0;
        starter = other(starter);
        turn = starter;
    }
};

/* A line made by taps, for two. Not tapStep(): that finds a word the moment
 * the line is one, which would stop a player from ever taking a letter too
 * many -- and tell them when they had it right. Here the line only ever
 * moves, until its last letter is pressed again (or Check): then it is
 * judged. The first letter pressed again lets go. */
enum class TwoTap : uint8_t { Start, LetGo, Extend, Judge };
inline TwoTap twoTap(uint8_t cols, uint8_t none, uint8_t start, uint8_t end, uint8_t cell) {
    if (start == none) return TwoTap::Start;
    if (cell == start) return TwoTap::LetGo;
    if (cell == end) return TwoTap::Judge;
    return inLine(static_cast<uint8_t>(start / cols), static_cast<uint8_t>(start % cols),
                  static_cast<uint8_t>(cell / cols), static_cast<uint8_t>(cell % cols))
        ? TwoTap::Extend : TwoTap::Start;
}

/* The players' colours, from the theme: the accent for player 1, and for
 * player 2 the warning colour -- or the text colour where the theme's warning
 * and accent are nearly one colour (Sand's are both a brown). Each player
 * also has a shape, a disc and a square, so neither depends on this. */
constexpr int COLOURS_APART = 200;
inline int colourGap(uint16_t a, uint16_t b) {
    const int r = ((a >> 11) & 31) - ((b >> 11) & 31);
    const int g = ((a >> 5) & 63) - ((b >> 5) & 63);
    const int l = (a & 31) - (b & 31);
    return (r < 0 ? -r : r) * 8 + (g < 0 ? -g : g) * 4 + (l < 0 ? -l : l) * 8;
}
inline uint16_t secondColour(uint16_t accent, uint16_t warning, uint16_t text) {
    if (colourGap(accent, warning) >= COLOURS_APART) return warning;
    return colourGap(accent, text) > colourGap(accent, warning) ? text : warning;
}

}  // namespace WordSearch
