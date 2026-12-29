// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

// Where every printed letter and digit in Trace begins, and the order of its
// strokes (issue 387). Players learn exactly the order the arrows show, so it
// is the order school guides teach: the formation charts of Learning Without
// Tears and the University of Utah Reading Clinic's letter page, compared
// letter by letter in src/games/CLAUDE.md ("Tracing games"), with what the
// guides differ on.
//
// The list below is written from the guides, not from the table: each stroke
// is where it starts, the way it sets off and where it ends, on the letter's
// own box in thirds. A printed word is made of the same letters, so the list
// holds for words too; that every word of the Words tab has room for its
// strokes is checked last. The two cursive capitals whose order the font had
// the wrong way round are held here as well.
//
//   g++ -std=c++17 -Wall -Wextra -Wno-overloaded-virtual "-DGUME_BOARD_HEADER=\"boards/host.h\"" -Ihost/shim -Ihost/src -Ihost -Isrc -Iinclude test/host/trace_order_test.cpp src/games/TraceGlyphData.cpp src/games/CursiveGlyphData.cpp -o trace_order_test

#include "games/CursiveGlyphData.h"
#include "games/TraceGlyphData.h"

#include <stdlib.h>
#include <stdio.h>
#include <string>
#include <vector>

namespace {

int failures = 0;

void check(bool ok, const std::string& what) {
    if (ok) return;
    ++failures;
    printf("FAIL %s\n", what.c_str());
}

/* start:way:end, a stroke at a time. The places: t m b (top, middle, bottom)
 * and l c r (left, centre, right). The ways: u d l r and the four between. */
struct Taught {
    char letter;
    const char* strokes;
};

const Taught TAUGHT[] = {
    // Capitals: the upright first, from the top down.
    {'A', "tc:dl:bl tc:dr:br ml:r:mr"},
    {'B', "tl:d:bl tl:r:ml ml:r:bl"},
    {'C', "tr:ul:br"},
    {'D', "tl:d:bl tl:r:bl"},
    {'E', "tl:d:bl tl:r:tr ml:r:mr bl:r:br"},
    {'F', "tl:d:bl tl:r:tr ml:r:mr"},
    {'G', "tr:ul:mc"},
    {'H', "tl:d:bl tr:d:br ml:r:mr"},
    {'I', "tc:d:bc tl:r:tr bl:r:br"},
    {'J', "tr:d:bl tl:r:tr"},
    {'K', "tl:d:bl tr:dl:br"},
    {'L', "tl:d:br"},
    {'M', "tl:d:bl tl:dr:br"},
    {'N', "tl:d:bl tl:dr:tr"},
    {'O', "tc:l:tc"},
    {'P', "tl:d:bl tl:r:ml"},
    {'Q', "tc:l:tc bc:dr:br"},
    {'R', "tl:d:bl tl:r:ml mc:dr:br"},
    {'S', "tr:ul:bl"},
    {'T', "tc:d:bc tl:r:tr"},
    {'U', "tl:d:tr"},
    {'V', "tl:dr:tr"},
    {'W', "tl:d:tr"},
    {'X', "tl:dr:br tr:dl:bl"},
    {'Y', "tl:dr:mc tr:dl:bc"},
    {'Z', "tl:r:br"},
    // Small letters: from the top down; round ones back from the top right.
    {'a', "tr:ul:br tr:d:br"},
    {'b', "tl:d:bl ml:ur:bl"},
    {'c', "tr:ul:br"},
    {'d', "mr:ul:br tr:d:br"},
    {'e', "ml:r:br"},
    {'f', "tr:ul:bc ml:r:mr"},
    {'g', "tr:ul:tr tr:d:bl"},
    {'h', "tl:d:bl ml:ur:br"},
    {'i', "tc:d:bc tc:d:tc"},
    {'j', "tr:d:bl tr:d:tr"},
    {'k', "tl:d:bl tr:dl:br"},
    {'l', "tc:d:bc"},
    {'m', "tl:d:bl tl:ur:bc tc:ur:br"},
    {'n', "tl:d:bl tl:ur:br"},
    {'o', "tc:l:tc"},
    {'p', "tl:d:bl tl:ur:ml"},
    {'q', "tr:ul:mr tr:d:br"},
    {'r', "tl:d:bl tl:ur:tr"},
    {'s', "tr:ul:bl"},
    {'t', "tc:d:br tl:r:tr"},
    {'u', "tl:d:tr tr:d:br"},
    {'v', "tl:dr:tr"},
    {'w', "tl:dr:tr"},
    {'x', "tl:dr:br tr:dl:bl"},
    {'y', "tl:dr:mc tr:dl:bl"},
    {'z', "tl:r:br"},
    // Digits.
    {'0', "tc:l:tc"},
    {'1', "tl:ur:bc bl:r:br"},
    {'2', "tl:ur:br"},
    {'3', "tl:ur:bl"},
    {'4', "tr:dl:br tr:d:br"},
    {'5', "tl:d:bl tl:r:tr"},
    {'6', "tr:ul:ml"},
    {'7', "tl:r:bc"},
    {'8', "tr:ul:tr"},
    {'9', "tr:ul:bl"},
};

struct Box {
    int x0 = 32767, x1 = -32768, y0 = 32767, y1 = -32768;
    void add(const LetterTracer::Stroke& s) {
        for (int i = 0; i < s.count; ++i) {
            x0 = s.pts[i * 2] < x0 ? s.pts[i * 2] : x0;
            x1 = s.pts[i * 2] > x1 ? s.pts[i * 2] : x1;
            y0 = s.pts[i * 2 + 1] < y0 ? s.pts[i * 2 + 1] : y0;
            y1 = s.pts[i * 2 + 1] > y1 ? s.pts[i * 2 + 1] : y1;
        }
    }
};

/* Which third, `names` in order; a box with no width is all its middle. */
char third(int v, int lo, int hi, const char* names) {
    if (hi - lo < 20) return names[1];
    const int t = (v - lo) * 3 / (hi - lo + 1);
    return names[t];
}

std::string way(int dx, int dy) {
    std::string w;
    /* Straight, unless the smaller part is more than a quarter of the larger. */
    if (abs(dy) * 4 > abs(dx)) w += dy < 0 ? 'u' : 'd';
    if (abs(dx) * 4 > abs(dy)) w += dx < 0 ? 'l' : 'r';
    return w;
}

std::string drawn(const LetterTracer::Glyph& g) {
    Box b;
    for (int s = 0; s < g.strokeCount; ++s) b.add(g.strokes[s]);
    std::string out;
    for (int s = 0; s < g.strokeCount; ++s) {
        const LetterTracer::Stroke& st = g.strokes[s];
        const int16_t* p = st.pts;
        const int16_t* e = st.pts + (st.count - 1) * 2;
        if (s) out += ' ';
        out += third(p[1], b.y0, b.y1, "tmb");
        out += third(p[0], b.x0, b.x1, "lcr");
        out += ':' + way(p[2] - p[0], p[3] - p[1]) + ':';
        out += third(e[1], b.y0, b.y1, "tmb");
        out += third(e[0], b.x0, b.x1, "lcr");
    }
    return out;
}

}   // namespace

int main() {
    const int count = sizeof(TAUGHT) / sizeof(TAUGHT[0]);
    check(count == TRACE_GLYPH_COUNT, "the list has not one line for each letter and digit");
    for (int i = 0; i < count && i < TRACE_GLYPH_COUNT; ++i) {
        const LetterTracer::Glyph& g = TRACE_GLYPHS[i];
        const std::string name(1, g.label);
        check(g.label == TAUGHT[i].letter, name + " is out of place in the table");
        const std::string is = drawn(g);
        check(is == TAUGHT[i].strokes, name + " is drawn " + is + ", and taught " + TAUGHT[i].strokes);

        Box b;
        for (int s = 0; s < g.strokeCount; ++s) b.add(g.strokes[s]);
        for (int s = 0; s < g.strokeCount; ++s) {
            const int16_t* p = g.strokes[s].pts;
            /* The fault itself: an upright drawn from the bottom up. */
            check(p[1] - p[3] < (b.y1 - b.y0) / 3 || abs(p[0] - p[2]) * 4 > p[1] - p[3],
                  name + " has a stroke that sets off from the bottom up");
        }
        /* Small letters stand on one line, and only these go under it. */
        if (g.label >= 'a' && g.label <= 'z') {
            const bool under = std::string("gjpqy").find(g.label) != std::string::npos;
            check(under ? b.y1 >= 190 : (b.y1 >= 155 && b.y1 <= 172), name + " does not stand on the line");
        }
    }

    /* A word has room for the strokes of any three letters but the few with
     * three of their own twice over: tried on the letters of every word. */
    FILE* f = fopen("src/games/TraceGame.cpp", "rb");
    check(f != nullptr, "src/games/TraceGame.cpp is not there: run this from the top of the repository");
    int words = 0;
    if (f) {
        std::string src;
        char buf[4096];
        for (size_t n; (n = fread(buf, 1, sizeof(buf), f)) > 0;) src.append(buf, n);
        fclose(f);
        size_t at = src.find("TRACE_WORDS[] = {");
        const size_t end = src.find("};", at);
        while (at != std::string::npos && (at = src.find('"', at)) < end) {
            const size_t close = src.find('"', at + 1);
            const std::string word = src.substr(at + 1, close - at - 1);
            at = close + 1;
            ++words;
            int strokes = 0, coords = 0;
            for (char c : word) {
                const LetterTracer::Glyph& g = TRACE_GLYPHS[26 + (c - 'a')];
                strokes += g.strokeCount;
                for (int s = 0; s < g.strokeCount; ++s) coords += g.strokes[s].count * 2;
            }
            check(strokes <= LetterTracer::MAX_STROKES, word + " has more strokes than a word may");
            check(coords <= LetterTracer::MAX_WORD_COORDS, word + " has more points than a word may");
        }
    }
    check(words > 40, "the words of the Words tab were not found");

    /* Joined writing: the font's I began at its last curve and its K with the
     * arm. I sets off from the line, up; K from the top of its upright. */
    const LetterTracer::Glyph& I = CURSIVE_GLYPHS['I' - 'A'];
    const int16_t* i0 = I.strokes[0].pts;
    check(I.label == 'I' && i0[1] > 90 && i0[21] < i0[1], "the joined I does not begin on the line, going up");
    const LetterTracer::Glyph& K = CURSIVE_GLYPHS['K' - 'A'];
    check(K.label == 'K' && K.strokeCount == 2 && K.strokes[0].pts[0] < K.strokes[1].pts[0],
          "the joined K does not begin with its upright");

    printf("%s: %d letters and digits, %d words, %d failures\n", failures ? "FAILED" : "ok", count, words, failures);
    return failures ? 1 : 0;
}
