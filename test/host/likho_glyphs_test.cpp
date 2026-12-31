// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.
// Covers: likho

// Hindi's letters as Likho has them traced (src/games/LikhoGlyphData.cpp).
//
//   g++ -std=c++17 -Wall -Wextra -Wno-overloaded-virtual "-DGUME_BOARD_HEADER=\"boards/host.h\"" -Ihost/shim -Ihost/src -Ihost -Isrc -Iinclude test/host/likho_glyphs_test.cpp src/games/LikhoGlyphData.cpp -o likho_glyphs_test
//
// No letter of the sets is missing, by how each is read and in the order
// they are recited in. Every stroke lies inside the box; no letter has more
// strokes or dots than the tracer holds; the line on top is the last stroke of
// every letter, matra and word, but for the dot of Ra and Rha; it is straight, from the left, at one height for the whole set, over the whole
// letter and touching it; and only a mark that is a dot is a single point.
// Every matra has its six screens, stands on its own side of the letter and
// touches it, a dot excepted, and its piece of the line goes on from the
// letter's. Every matra is written after its letter, on a letter and in a
// word, the short i too, which is one stroke though it stands before it. A curve is one stroke: ka's and pha's goes
// through the upright and on, wherever they stand, and no stroke ends where the
// next goes straight on. Shra's loop and ri's tail run the way the
// teacher writes them.
// The strokes of every letter come in the order and run the way they are
// listed here, and every sign of the barakhadi, every whole syllable and every
// word begins with its letter's own strokes, whole, before the matra's.
// Every word is there with what it means, those without a matra first, at
// least twelve of each; the line over it is one stroke, and last but for a dot
// below, unless a letter that is open on top (tha, dha) breaks it.

#include "games/LikhoGlyphData.h"

#include <math.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>

static int failures = 0, checks = 0;
#define CHECK(cond, ...)                                 \
    do {                                                 \
        ++checks;                                        \
        if (!(cond)) {                                   \
            ++failures;                                  \
            printf("FAIL line %d: ", __LINE__);          \
            printf(__VA_ARGS__);                         \
            printf("\n");                                \
        }                                                \
    } while (0)

/* Written from the varnamala, not from the table. */
static const char* const CONSONANTS[] = {
    "ka", "kha", "ga", "gha", "nga",  "cha", "chha", "ja", "jha", "nya",
    "Ta", "Tha", "Da", "Dha", "Na", "Ra", "Rha",  "ta", "tha", "da", "dha", "na",
    "pa", "pha", "ba", "bha", "ma",  "ya", "ra", "la", "va",  "sha", "Sha", "sa", "ha",
    "ksha", "tra", "gya", "shra"};
static const char* const VOWELS[] = {
    "a", "aa", "i", "ee", "u", "oo", "ri", "e", "ai", "o", "au", "am", "ah"};
/* The matras by where they stand: after the letter, before it, below, above.
 * Six screens each; the last three are the matra on other letters. */
static const char* const MATRAS[][6] = {
    {"ka + aa = kaa", "kaa", "kaa", "maa", "laa", "naa"},   {"ka + ee = kee", "kee", "kee", "nee", "dee", "lee"},
    {"ka + o = ko", "ko", "ko", "mo", "to", "lo"},          {"ka + au = kau", "kau", "kau", "pau", "mau", "nau"},
    {"ka + ah = kah", "kah", "kah", "tah", "nah", "chhah"}, {"ka + i = ki", "ki", "ki", "chi", "di", "mi"},
    {"ka + u = ku", "ku", "ku", "gu", "su", "bu"},          {"ka + oo = koo", "koo", "koo", "phoo", "doo", "bhoo"},
    {"ka + ri = kri", "kri", "kri", "gri", "mri", "vri"},   {"ka + e = ke", "ke", "ke", "se", "me", "le"},
    {"ka + ai = kai", "kai", "kai", "pai", "mai", "bai"},   {"ka + am = kam", "kam", "kam", "ram", "pam", "bam"},
    {"ka + an = kan", "kan", "kan", "han", "man", "ban"}};
constexpr int MATRA_KINDS = sizeof(MATRAS) / sizeof(MATRAS[0]);
enum { AFTER_FROM = 0, VISARGA = 4, SHORT_I = 5, BELOW_FROM = 6, ABOVE_FROM = 9, DOTS_FROM = 11 };

/* Strokes written after the line on top: the dot below Ra and Rha, no other. */
static int afterLine(const char* is) { return strcmp(is, "Ra") == 0 || strcmp(is, "Rha") == 0 ? 1 : 0; }

static void letters(const char* set, uint8_t first, uint8_t count, const char* const* sounds,
                    const char* const* want, size_t wanted) {
    CHECK(count == wanted, "%s: %u letters, not %zu", set, count, wanted);
    int lineY = -1;
    for (uint8_t n = 0; n < count && n < wanted; ++n) {
        const char* is = sounds[n];
        CHECK(strcmp(is, want[n]) == 0, "%s %u is %s, not %s", set, n, is, want[n]);
        const LetterTracer::Glyph& g = LIKHO_GLYPHS[first + n];
        CHECK(g.strokeCount >= 2 && g.strokeCount <= LetterTracer::MAX_STROKES, "%s: %u strokes", is, g.strokeCount);
        int dots = 0, left = 32767, right = -1;
        const int lineAt = g.strokeCount - 1 - afterLine(is);
        for (uint8_t s = 0; s < g.strokeCount; ++s) {
            const LetterTracer::Stroke& st = g.strokes[s];
            double length = 0;
            for (uint8_t i = 0; i < st.count; ++i) {
                const int x = st.pts[i * 2], y = st.pts[i * 2 + 1];
                CHECK(x >= 60 && x <= LIKHO_COORD_W - 60 && y >= 60 && y <= LIKHO_COORD_H - 60,
                      "%s stroke %u leaves the box at %d,%d", is, s + 1, x, y);
                if (i > 0) length += hypot(x - st.pts[i * 2 - 2], y - st.pts[i * 2 - 1]);
                if (s != lineAt) {
                    left = x < left ? x : left;
                    right = x > right ? x : right;
                }
            }
            CHECK(st.count == 1 || length > 100, "%s stroke %u is %.0f long", is, s + 1, length);
            dots += static_cast<int>(length / LIKHO_SPACING) + 2;   // as the tracer lays them, in these units
        }
        CHECK(dots <= LetterTracer::MAX_POINTS, "%s: %d dots", is, dots);

        const LetterTracer::Stroke& line = g.strokes[lineAt];
        CHECK(line.count == 2 && line.pts[1] == line.pts[3] && line.pts[0] < line.pts[2],
              "%s: stroke %d is not the line on top", is, lineAt + 1);
        if (lineY < 0) lineY = line.pts[1];
        CHECK(line.pts[1] == lineY, "%s: its line is at %d, the others' at %d", is, line.pts[1], lineY);
        bool meets = false;
        for (uint8_t s = 0; s < g.strokeCount; ++s) {
            if (s == lineAt) continue;
            const LetterTracer::Stroke& st = g.strokes[s];
            for (uint8_t i = 0; i < st.count; ++i) {
                meets = meets || (abs(st.pts[i * 2 + 1] - lineY) <= 2 && st.pts[i * 2] >= line.pts[0] - 2 &&
                                  st.pts[i * 2] <= line.pts[2] + 2);
            }
        }
        CHECK(meets, "%s: nothing of it touches its line", is);
        CHECK(line.pts[2] - line.pts[0] > (right - left) / 5, "%s: a line of %d", is, line.pts[2] - line.pts[0]);
    }
}

/* Inside the box, no stroke too short to be one, and no more than the tracer
 * holds. */
static void fits(const char* is, const LetterTracer::Glyph& g, bool traced) {
    int dots = 0;
    for (uint8_t s = 0; s < g.strokeCount; ++s) {
        const LetterTracer::Stroke& st = g.strokes[s];
        double length = 0;
        for (uint8_t i = 0; i < st.count; ++i) {
            const int x = st.pts[i * 2], y = st.pts[i * 2 + 1];
            CHECK(x >= 60 && x <= LIKHO_COORD_W - 60 && y >= 60 && y <= LIKHO_COORD_H - 60,
                  "%s stroke %u leaves the box at %d,%d", is, s + 1, x, y);
            if (i > 0) length += hypot(x - st.pts[i * 2 - 2], y - st.pts[i * 2 - 1]);
        }
        CHECK(st.count == 1 || length > 60, "%s stroke %u is %.0f long", is, s + 1, length);
        dots += static_cast<int>(length / LIKHO_MATRA_SPACING) + 2;
    }
    if (!traced) return;
    CHECK(g.strokeCount >= 1 && g.strokeCount <= LetterTracer::MAX_STROKES, "%s: %u strokes", is, g.strokeCount);
    CHECK(dots <= LetterTracer::MAX_POINTS, "%s: %d dots", is, dots);
}

static double toSegment(double x, double y, const int16_t* p) {
    const double dx = p[2] - p[0], dy = p[3] - p[1], l2 = dx * dx + dy * dy;
    double t = l2 > 0 ? ((x - p[0]) * dx + (y - p[1]) * dy) / l2 : 0;
    t = t < 0 ? 0 : (t > 1 ? 1 : t);
    return hypot(x - p[0] - dx * t, y - p[1] - dy * t);
}

/* How near two drawings come, walking the first three units at a time. */
static double gap(const LetterTracer::Glyph& a, const LetterTracer::Glyph& b) {
    double best = 1e9;
    for (uint8_t s = 0; s < a.strokeCount; ++s) {
        const LetterTracer::Stroke& st = a.strokes[s];
        for (uint8_t i = 0; i < st.count; ++i) {
            const int16_t* p = st.pts + i * 2;
            const bool last = i + 1 == st.count;
            const int steps = last ? 1 : static_cast<int>(hypot(p[2] - p[0], p[3] - p[1]) / 3) + 1;
            for (int n = 0; n < steps; ++n) {
                const double x = p[0] + (last ? 0 : (p[2] - p[0]) * double(n) / steps);
                const double y = p[1] + (last ? 0 : (p[3] - p[1]) * double(n) / steps);
                for (uint8_t t = 0; t < b.strokeCount; ++t) {
                    for (uint8_t j = 0; j + 1 < b.strokes[t].count; ++j) {
                        const double d = toSegment(x, y, b.strokes[t].pts + j * 2);
                        best = d < best ? d : best;
                        if (best < 2) return best;
                    }
                }
            }
        }
    }
    return best;
}

struct Extent {
    int left = 32767, right = -1, top = 32767, bottom = -1;
    explicit Extent(const LetterTracer::Glyph& g) {
        for (uint8_t s = 0; s < g.strokeCount; ++s) {
            for (uint8_t i = 0; i < g.strokes[s].count; ++i) {
                const int x = g.strokes[s].pts[i * 2], y = g.strokes[s].pts[i * 2 + 1];
                left = x < left ? x : left, right = x > right ? x : right;
                top = y < top ? y : top, bottom = y > bottom ? y : bottom;
            }
        }
    }
};

static bool isLine(const LetterTracer::Stroke& s) {
    return s.count == 2 && s.pts[1] == s.pts[3] && s.pts[0] < s.pts[2];
}

/* A matra alone, on a letter that stands there: on its own side of it, and
 * touching it unless it is a dot; with its own piece of the line on top where
 * it stands beside the letter, going on from the letter's at the same height. */
static void onLetter(const char* is, int m, const LetterTracer::Glyph& mine, const LetterTracer::Glyph& rest) {
    CHECK(rest.strokeCount >= 2, "%s: no letter stands there", is);
    const LetterTracer::Stroke& line = rest.strokes[rest.strokeCount - 1];
    CHECK(isLine(line), "%s: the letter has no line on top", is);
    const Extent a(mine), b(rest);
    const double near = gap(mine, rest);
    if (m == VISARGA) {
        CHECK(a.left > b.right && mine.strokeCount == 2, "%s: not two dots after the letter", is);
    } else if (m < SHORT_I) {
        CHECK(a.right > b.right + 100, "%s: does not stand after its letter", is);
    } else if (m == SHORT_I) {
        CHECK(a.left < b.left - 100, "%s: does not stand before its letter", is);
    } else if (m < ABOVE_FROM) {
        CHECK(a.bottom > b.bottom + 60, "%s: does not reach below its letter", is);
    } else {
        CHECK(a.top < line.pts[1] - 60 && a.bottom <= line.pts[1] + 2, "%s: is not above the line", is);
    }
    if (m == VISARGA || m >= DOTS_FROM) {
        CHECK(near > 60 && near < 260, "%s: its dot is %.0f from the letter", is, near);
    } else {
        CHECK(near <= 4, "%s: is %.0f from its letter", is, near);
    }
    if (m < VISARGA || m == SHORT_I) {
        const LetterTracer::Stroke& own = mine.strokes[mine.strokeCount - 1];
        CHECK(isLine(own) && own.pts[1] == line.pts[1], "%s: no piece of the line of its own, last", is);
        bool joined = false;
        for (uint8_t s = 0; s < rest.strokeCount; ++s) {
            joined = joined || (isLine(rest.strokes[s]) && (abs(own.pts[0] - rest.strokes[s].pts[2]) <= 1 ||
                                                           abs(own.pts[2] - rest.strokes[s].pts[0]) <= 1));
        }
        CHECK(joined, "%s: its line does not go on from the letter's", is);
    }
}

/* The short i is one stroke, from the line up, over to the left and down to
 * the foot, and it comes right after a stroke of the letter it stands before.
 * Ksha's own curve runs the same way, but from the middle of its upright.
 * How many a picture has. */
static int shortIs(const char* is, const LetterTracer::Glyph& g) {
    int n = 0, lineY = -1000;
    for (uint8_t s = 0; s < g.strokeCount; ++s) {
        if (isLine(g.strokes[s])) lineY = g.strokes[s].pts[1];
    }
    for (uint8_t s = 0; s < g.strokeCount; ++s) {
        const LetterTracer::Stroke& st = g.strokes[s];
        if (abs(st.pts[1] - lineY) > 12) continue;
        const int16_t* end = st.pts + st.count * 2 - 2;
        if (st.count < 5 || end[1] < st.pts[1] + 300 || end[0] > st.pts[0] - 100 || Extent({' ', &st, 1}).top > st.pts[1] - 60) continue;
        ++n;
        CHECK(s > 0 && Extent({' ', g.strokes + s - 1, 1}).left > end[0], "%s: stroke %u, the short i, does not follow its letter", is, s + 1);
    }
    return n;
}

static void matras() {
    CHECK(LIKHO_MATRA_STEPS == 6 && LIKHO_MATRA_COUNT == MATRA_KINDS * LIKHO_MATRA_STEPS, "%u matra screens", LIKHO_MATRA_COUNT);
    for (int n = 0; n < LIKHO_MATRA_COUNT && n < MATRA_KINDS * 6; ++n) {
        const int m = n / 6, step = n % 6;
        const char* is = LIKHO_MATRA_SOUNDS[n];
        CHECK(strcmp(is, MATRAS[m][step]) == 0, "matra %d step %d is %s, not %s", m, step, is, MATRAS[m][step]);
        const LetterTracer::Glyph& mine = LIKHO_GLYPHS[LIKHO_MATRA_FIRST + n];
        const LetterTracer::Glyph& rest = LIKHO_MATRA_PALE[n];
        fits(is, mine, true);
        fits(is, rest, false);
        if (step == 0) {
            CHECK(rest.strokeCount > 2 && Extent(mine).left > Extent(rest).right + 60, "%s: the vowel is not after the plus", is);
        } else if (step == 2) {
            CHECK(rest.strokeCount == 0, "%s: something stands there while all of it is written", is);
            /* The letter and the matra of the screen before, and one line. */
            const LetterTracer::Glyph& was = LIKHO_GLYPHS[LIKHO_MATRA_FIRST + n - 1];
            const int lines = m < VISARGA || m == SHORT_I ? 2 : 1;
            CHECK(mine.strokeCount == was.strokeCount + LIKHO_MATRA_PALE[n - 1].strokeCount - lines + 1,
                  "%s: %u strokes are not the letter's and the matra's", is, mine.strokeCount);
            CHECK(isLine(mine.strokes[mine.strokeCount - 1]), "%s: the line on top is not last", is);
            CHECK(shortIs(is, mine) == (m == SHORT_I), "%s: %d short i", is, shortIs(is, mine));
        } else {
            onLetter(is, m, mine, rest);
        }
    }
}

/* Read, meaning, and how many pieces its line is in: a letter open on top
 * begins a new one, or, at the start of the word, only starts it later. */
struct Word {
    const char *said, *means;
    int lines;
    const char* spelled;   // its letters, each with its matras
};
static const Word PLAIN[] = {
    {"ghar", "house", 1, "gha ra"}, {"jal", "water", 1, "ja la"}, {"phal", "fruit", 1, "pha la"}, {"nal", "tap", 1, "na la"}, {"bas", "bus", 1, "ba sa"},
    {"van", "forest", 1, "va na"}, {"rath", "chariot", 2, "ra tha"}, {"kamal", "lotus", 1, "ka ma la"}, {"namak", "salt", 1, "na ma ka"},
    {"maTar", "peas", 1, "ma Ta ra"}, {"saRak", "road", 1, "sa Ra ka"}, {"kalam", "pen", 1, "ka la ma"}, {"shahad", "honey", 1, "sha ha da"}, {"batakh", "duck", 1, "ba ta kha"}};
static const Word WITH_MATRA[] = {
    {"maala", "necklace", 1, "ma+aa la+aa"}, {"naav", "boat", 1, "na+aa va"}, {"nadee", "river", 1, "na da+ee"}, {"paanee", "water", 1, "pa+aa na+ee"},
    {"haathee", "elephant", 2, "ha+aa tha+ee"}, {"kitaab", "book", 1, "ka+i ta+aa ba"}, {"chiRiya", "bird", 1, "cha+i Ra+i ya+aa"}, {"gulaab", "rose", 1, "ga+u la+aa ba"},
    {"phool", "flower", 1, "pha+oo la"}, {"doodh", "milk", 2, "da+oo dha"}, {"seb", "apple", 1, "sa+e ba"}, {"kela", "banana", 1, "ka+e la+aa"}, {"pair", "foot", 1, "pa+ai ra"},
    {"mor", "peacock", 1, "ma+o ra"}, {"tota", "parrot", 1, "ta+o ta+aa"}, {"paudha", "plant", 2, "pa+au dha+aa"}, {"patang", "kite", 1, "pa ta+am ga"}, {"chaand", "moon", 1, "cha+aa+an da"}};
constexpr int PLAIN_WORDS = sizeof(PLAIN) / sizeof(PLAIN[0]), MATRA_WORDS = sizeof(WITH_MATRA) / sizeof(WITH_MATRA[0]);
static_assert(PLAIN_WORDS >= 12 && MATRA_WORDS >= 12, "at least twelve words of each kind");

static void words() {
    CHECK(LIKHO_PLAIN_WORDS == PLAIN_WORDS && LIKHO_WORD_COUNT == PLAIN_WORDS + MATRA_WORDS, "%u words", LIKHO_WORD_COUNT);
    for (int n = 0; n < LIKHO_WORD_COUNT && n < PLAIN_WORDS + MATRA_WORDS; ++n) {
        const Word& want = n < PLAIN_WORDS ? PLAIN[n] : WITH_MATRA[n - PLAIN_WORDS];
        const char* is = LIKHO_WORD_SOUNDS[n];
        CHECK(strcmp(is, want.said) == 0 && strcmp(LIKHO_WORD_MEANINGS[n], want.means) == 0, "word %d is %s: %s, not %s: %s", n, is,
              LIKHO_WORD_MEANINGS[n], want.said, want.means);
        const LetterTracer::Glyph& g = LIKHO_GLYPHS[LIKHO_WORD_FIRST + n];
        fits(is, g, true);
        CHECK(shortIs(is, g) == (strcmp(is, "kitaab") == 0 ? 1 : strcmp(is, "chiRiya") == 0 ? 2 : 0), "%s: %d short i", is, shortIs(is, g));
        /* The lines are the last strokes but for a dot, at one height, left to right. */
        const int late = strcmp(is, "saRak") == 0 || strcmp(is, "chiRiya") == 0;   // the dot below
        CHECK(!late || g.strokes[g.strokeCount - 1].count == 1, "%s: its dot is not last", is);
        const int y = g.strokes[g.strokeCount - 1 - late].pts[1];
        int lines = 0, covered = 0, body = g.strokeCount - late;
        while (body > 0 && isLine(g.strokes[body - 1]) && g.strokes[body - 1].pts[1] == y) {
            const int16_t* p = g.strokes[--body].pts;
            CHECK(lines == 0 || p[2] < g.strokes[body + 1].pts[0], "%s: the pieces of its line are not left to right", is);
            covered += p[2] - p[0];
            ++lines;
        }
        CHECK(lines == want.lines, "%s: its line is in %d pieces, not %d", is, lines, want.lines);
        for (int s = 0; s < body; ++s) {
            CHECK(!(isLine(g.strokes[s]) && g.strokes[s].pts[1] == y), "%s: a line on top before the word is written", is);
        }
        const Extent all(g);
        CHECK(covered * 100 > (all.right - all.left) * (lines > 1 ? 60 : 85), "%s: its line is over %d of %d", is, covered,
              all.right - all.left);
        CHECK(n >= PLAIN_WORDS || all.top >= y - 2, "%s: something stands above the line of a word without a matra", is);
        CHECK(all.right - all.left > LIKHO_COORD_W * 2 / 5, "%s: only %d wide", is, all.right - all.left);
    }
}

static bool upright(const LetterTracer::Stroke& s) {
    return s.count == 2 && s.pts[0] == s.pts[2] && s.pts[1] < s.pts[3];
}

/* How many ka and pha a reading has: each is an upright and one curve that
 * goes through it. */
static int throughLetters(const char* said) {
    int n = 0;
    for (const char* c = said; *c; ++c) {
        n += (c[0] == 'k' && c[1] != 'h' && c[1] != 's') || (c[0] == 'p' && c[1] == 'h');
    }
    return n;
}

/* The direction a stroke leaves its start in, or arrives at its end in. */
static double heading(const LetterTracer::Stroke& s, bool atEnd) {
    const int16_t* p = atEnd ? s.pts + s.count * 2 - 4 : s.pts;
    return atan2(p[3] - p[1], p[2] - p[0]);
}

static void curvesWhole(const char* is, const LetterTracer::Glyph& g) {
    int through = 0;
    for (uint8_t s = 1; s < g.strokeCount; ++s) {
        const LetterTracer::Stroke &a = g.strokes[s - 1], &b = g.strokes[s];
        const Extent e({' ', &b, 1});
        through += upright(a) && b.count > 3 && e.left < a.pts[0] - 60 && e.right > a.pts[0] + 60 && e.top > a.pts[1] - 60 &&
                   e.bottom < a.pts[3];
        if (a.count < 2 || b.count < 2 || hypot(b.pts[0] - a.pts[a.count * 2 - 2], b.pts[1] - a.pts[a.count * 2 - 1]) > 12) continue;
        double turn = fabs(heading(a, true) - heading(b, false));
        turn = turn > M_PI ? 2 * M_PI - turn : turn;
        CHECK(turn > M_PI / 4, "%s: strokes %u and %u are one line cut in two", is, s, s + 1);
    }
    CHECK(through == throughLetters(is), "%s: %d curves go through an upright, not %d", is, through, throughLetters(is));
}

static void curves() {
    for (int n = 0; n < LIKHO_CONSONANT_COUNT; ++n) curvesWhole(LIKHO_LETTER_SOUNDS[LIKHO_CONSONANT_FIRST + n], LIKHO_GLYPHS[LIKHO_CONSONANT_FIRST + n]);
    for (int n = 0; n < LIKHO_VOWEL_COUNT; ++n) curvesWhole(LIKHO_LETTER_SOUNDS[n], LIKHO_GLYPHS[LIKHO_VOWEL_FIRST + n]);
    for (int n = 2; n < LIKHO_MATRA_COUNT; n += LIKHO_MATRA_STEPS) curvesWhole(LIKHO_MATRA_SOUNDS[n], LIKHO_GLYPHS[LIKHO_MATRA_FIRST + n]);
    for (int n = 0; n < LIKHO_WORD_COUNT; ++n) curvesWhole(LIKHO_WORD_SOUNDS[n], LIKHO_GLYPHS[LIKHO_WORD_FIRST + n]);
}

/* The two letters whose shape or way round is easily drawn wrong. */
static void settled() {
    const LetterTracer::Stroke& loop = LIKHO_GLYPHS[LIKHO_CONSONANT_FIRST + LIKHO_CONSONANT_COUNT - 1].strokes[1];
    const LetterTracer::Stroke& up = LIKHO_GLYPHS[LIKHO_CONSONANT_FIRST + LIKHO_CONSONANT_COUNT - 1].strokes[0];
    CHECK(abs(loop.pts[0] - up.pts[0]) <= 2 && loop.pts[loop.count * 2 - 2] < up.pts[0] - 300,
          "shra: the loop does not run from the upright to the left");
    const LetterTracer::Glyph& ri = LIKHO_GLYPHS[LIKHO_VOWEL_FIRST + 6];
    const LetterTracer::Stroke& tail = ri.strokes[ri.strokeCount - 2];
    CHECK(tail.pts[tail.count * 2 - 2] < Extent({' ', &tail, 1}).right - 100, "ri: does not end to the left");
}

/* The barakhadi: every letter but nga and nya, in the order of the letters,
 * alone and then with each matra Hindi writes on it. */
static void rows() {
    static const char* const ADDS[] = {"aa", "i", "ee", "u", "oo", "ri", "e", "ai", "o", "au", "am", "ah"};
    static const char* const RI[] = {"ka", "ga", "gha", "ta", "da", "dha", "na", "pa", "ba", "bha", "ma", "va", "sha", "sa", "ha"};
    CHECK(LIKHO_ROW_COUNT == LIKHO_CONSONANT_COUNT - 2, "%u rows", LIKHO_ROW_COUNT);
    int at = 0, letter = 0;
    for (int r = 0; r < LIKHO_ROW_COUNT; ++r, ++letter) {
        const LikhoRow& row = LIKHO_ROWS[r];
        while (letter < LIKHO_CONSONANT_COUNT && (!strcmp(CONSONANTS[letter], "nga") || !strcmp(CONSONANTS[letter], "nya"))) ++letter;
        if (letter >= LIKHO_CONSONANT_COUNT) break;
        const char* is = CONSONANTS[letter];
        CHECK(row.letter == letter && row.first == at, "row %d is letter %u from %u, not %s from %d", r, row.letter, row.first, is, at);
        bool ri = false;
        for (const char* c : RI) ri = ri || strcmp(c, is) == 0;
        CHECK(row.count == (ri ? 13 : 12), "%s: a row of %u", is, row.count);
        int lineY = -1, m = 0;
        for (int n = 0; n < row.count; ++n) {
            const char* said = LIKHO_ROW_SOUNDS[at + n];
            const char* add = LIKHO_ROW_ADDS[at + n];
            char want[16];
            if (n == 0) {
                CHECK(add == nullptr && strcmp(said, is) == 0, "%s: its row begins with %s", is, said);
            } else {
                if (!ri && m == 5) ++m;
                snprintf(want, sizeof(want), "%.*s%s", static_cast<int>(strlen(is)) - 1, is, ADDS[m]);
                CHECK(add != nullptr && strcmp(add, ADDS[m]) == 0 && strcmp(said, want) == 0, "%s %d is %s, not %s", is, n, said, want);
                ++m;
            }
            const LetterTracer::Glyph& g = LIKHO_ROW_GLYPHS[at + n];
            fits(said, g, true);
            CHECK(shortIs(said, g) == (add != nullptr && strcmp(add, "i") == 0 ? 1 : 0), "%s: %d short i", said, shortIs(said, g));
            /* The line last, but for the dot, and at one height for the row. */
            const LetterTracer::Stroke& line = g.strokes[g.strokeCount - 1 - afterLine(is)];
            CHECK(isLine(line), "%s: the line is not last", said);
            if (lineY < 0) lineY = line.pts[1];
            CHECK(line.pts[1] == lineY, "%s: its line is at %d, the row's at %d", said, line.pts[1], lineY);
            curvesWhole(is, g);
        }
        at += row.count;
    }
    CHECK(at == LIKHO_SIGN_COUNT, "%d signs, not %u", at, LIKHO_SIGN_COUNT);
}

/* The order inside each letter, written from what the two videos show and the
 * exceptions named in tools/hindi_strokes.py, not from the table. A letter for
 * each stroke but the line on top: U an upright, written down; a dot; and for
 * any other where it ends from where it began: R to the right, L to the left,
 * D below. In the order of CONSONANTS and VOWELS. */
static const char* const CONSONANT_ORDER[] = {
    "UR", "RUD", "DU", "RU", "L.",  "RU", "RU", "URL", "DRU", "URD",
    "D", "D", "L", "D", "RU", "L", "D",  "UL", "RU", "D", "RU", "UR",
    "RU", "UR", "UDR", "RU", "RU",  "RU", "D", "UL", "UD",  "DU", "RUR", "DRU", "DR",
    "UL", "URL", "UL", "ULL"};
static const char* const VOWEL_ORDER[] = {
    "DRU", "DRUU", "D", "DD", "L", "LR", "URLR", "RD", "RDR", "DRUUR", "DRUURR", "DRU.", "DRU.."};

static char way(const LetterTracer::Stroke& s, int height) {
    if (s.count == 1) return '.';
    if (upright(s)) return 'U';
    const int dx = s.pts[s.count * 2 - 2] - s.pts[0], dy = s.pts[s.count * 2 - 1] - s.pts[1];
    if (abs(dx) * 5 > height) return dx > 0 ? 'R' : 'L';
    return dy > 0 ? 'D' : '^';
}

static void order(uint8_t first, const char* const* sounds, const char* const* want, int count) {
    int height = 0;   // of the set's letters: its longest upright
    for (int n = 0; n < count; ++n) {
        const LetterTracer::Glyph& g = LIKHO_GLYPHS[first + n];
        for (uint8_t s = 0; s < g.strokeCount; ++s) {
            if (upright(g.strokes[s]) && g.strokes[s].pts[3] - g.strokes[s].pts[1] > height) height = g.strokes[s].pts[3] - g.strokes[s].pts[1];
        }
    }
    for (int n = 0; n < count; ++n) {
        const LetterTracer::Glyph& g = LIKHO_GLYPHS[first + n];
        char is[LetterTracer::MAX_STROKES + 1] = {};
        for (int s = 0; s < g.strokeCount - 1 - afterLine(sounds[n]); ++s) is[s] = way(g.strokes[s], height);
        CHECK(strcmp(is, want[n]) == 0, "%s: its strokes run %s, not %s", sounds[n], is, want[n]);
    }
}

/* The letter's own strokes, without the line and what comes after it. */
static LetterTracer::Glyph lettersOwn(const char* is) {
    for (int n = 0; n < LIKHO_CONSONANT_COUNT; ++n) {
        if (strcmp(CONSONANTS[n], is) != 0) continue;
        const LetterTracer::Glyph& g = LIKHO_GLYPHS[LIKHO_CONSONANT_FIRST + n];
        return {' ', g.strokes, static_cast<uint8_t>(g.strokeCount - 1 - afterLine(is))};
    }
    return {' ', nullptr, 0};
}

/* From stroke `at` on, a picture has the letter's strokes, one for one, each
 * from its own start to its own end, moved and scaled. */
static void beginsWith(const char* said, const char* letter, const LetterTracer::Glyph& g, int at) {
    const LetterTracer::Glyph own = lettersOwn(letter);
    CHECK(own.strokeCount > 0 && at + own.strokeCount < g.strokeCount, "%s: no room for %s in it", said, letter);
    if (own.strokeCount == 0 || at + own.strokeCount >= g.strokeCount) return;
    const LetterTracer::Glyph part = {' ', g.strokes + at, own.strokeCount};
    const Extent a(own), b(part);
    const bool wide = a.right - a.left > a.bottom - a.top;
    const double k = wide ? double(b.right - b.left) / (a.right - a.left) : double(b.bottom - b.top) / (a.bottom - a.top);
    const double near = 0.04 * k * (wide ? a.right - a.left : a.bottom - a.top) + 3;
    for (uint8_t s = 0; s < own.strokeCount; ++s) {
        const LetterTracer::Stroke &want = own.strokes[s], &is = part.strokes[s];
        for (int end = 0; end < 2; ++end) {
            const int16_t* p = want.pts + (end ? want.count * 2 - 2 : 0);
            const int16_t* q = is.pts + (end ? is.count * 2 - 2 : 0);
            const double off = hypot(b.left + (p[0] - a.left) * k - q[0], b.top + (p[1] - a.top) * k - q[1]);
            CHECK(off <= near, "%s: stroke %d %s %.0f from where %s has it", said, at + s + 1, end ? "ends" : "begins", off, letter);
        }
    }
}

/* How many strokes a matra has. */
static int strokesOf(const char* matra) {
    if (!strcmp(matra, "au")) return 3;
    return !strcmp(matra, "ai") || !strcmp(matra, "o") || !strcmp(matra, "an") || !strcmp(matra, "ah") ? 2 : 1;
}

static void letterFirst() {
    for (int r = 0; r < LIKHO_ROW_COUNT; ++r) {
        const LikhoRow& row = LIKHO_ROWS[r];
        const char* letter = LIKHO_ROW_SOUNDS[row.first];
        const int own = lettersOwn(letter).strokeCount;
        for (int n = row.first; n < row.first + row.count; ++n) {
            const LetterTracer::Glyph& g = LIKHO_ROW_GLYPHS[n];
            int matra = LIKHO_ROW_ADDS[n] != nullptr ? strokesOf(LIKHO_ROW_ADDS[n]) : 0;
            /* roo's sign, at ra's side, is two strokes. And the line of a
             * letter open on top is in two pieces beside a short i. */
            matra += strcmp(LIKHO_ROW_SOUNDS[n], "roo") == 0;
            int body = g.strokeCount - afterLine(letter), lines = 0;
            const int16_t y = g.strokes[body - 1].pts[1];
            for (; body > 0 && isLine(g.strokes[body - 1]) && g.strokes[body - 1].pts[1] == y; --body) ++lines;
            CHECK(body == own + matra && lines >= 1 && lines <= 2, "%s: %d strokes, not %d, under a line in %d", LIKHO_ROW_SOUNDS[n], body, own + matra, lines);
            beginsWith(LIKHO_ROW_SOUNDS[n], letter, g, 0);
        }
    }
    for (int n = 2; n < LIKHO_MATRA_COUNT; n += LIKHO_MATRA_STEPS) beginsWith(LIKHO_MATRA_SOUNDS[n], "ka", LIKHO_GLYPHS[LIKHO_MATRA_FIRST + n], 0);
    for (int n = 0; n < PLAIN_WORDS + MATRA_WORDS; ++n) {
        const Word& w = n < PLAIN_WORDS ? PLAIN[n] : WITH_MATRA[n - PLAIN_WORDS];
        const LetterTracer::Glyph& g = LIKHO_GLYPHS[LIKHO_WORD_FIRST + n];
        char spelled[48];
        snprintf(spelled, sizeof(spelled), "%s", w.spelled);
        int at = 0, late = 0;
        for (char* syllable = strtok(spelled, " "); syllable != nullptr; syllable = strtok(nullptr, " ")) {
            char* matra = strchr(syllable, '+');
            if (matra != nullptr) *matra++ = 0;
            beginsWith(w.said, syllable, g, at);
            at += lettersOwn(syllable).strokeCount;
            late += afterLine(syllable);
            while (matra != nullptr) {
                char* next = strchr(matra, '+');
                if (next != nullptr) *next++ = 0;
                at += strokesOf(matra);
                matra = next;
            }
        }
        CHECK(at + w.lines + late == g.strokeCount, "%s: %d strokes and its line are not its %u", w.said, at, g.strokeCount);
    }
}

/* A reading is a key of the translations, the ri sign's apart from the others'
 * (LetterTracer::syllable()). Two signs with one key would have one caption in
 * Hindi too: ta with ri and tra with i did. */
static void keysApart() {
    auto ri = [](int n) { return LIKHO_ROW_ADDS[n] != nullptr && strcmp(LIKHO_ROW_ADDS[n], "ri") == 0; };
    int shared = 0;
    for (int a = 0; a < LIKHO_SIGN_COUNT; ++a) {
        for (int b = 0; b < a; ++b) {
            if (strcmp(LIKHO_ROW_SOUNDS[a], LIKHO_ROW_SOUNDS[b]) != 0) continue;
            ++shared;
            CHECK(ri(a) != ri(b), "signs %d and %d are both read %s, with one key", b, a, LIKHO_ROW_SOUNDS[a]);
        }
    }
    CHECK(shared == 2, "%d pairs of signs are read alike, not tri and shri", shared);
}

int main() {
    letters("consonants", LIKHO_CONSONANT_FIRST, LIKHO_CONSONANT_COUNT, LIKHO_LETTER_SOUNDS + LIKHO_CONSONANT_FIRST, CONSONANTS,
            sizeof(CONSONANTS) / sizeof(CONSONANTS[0]));
    letters("vowels", LIKHO_VOWEL_FIRST, LIKHO_VOWEL_COUNT, LIKHO_LETTER_SOUNDS, VOWELS,
            sizeof(VOWELS) / sizeof(VOWELS[0]));
    /* No two letters are read alike: the caption is how a player tells which
     * one is up. */
    constexpr int LETTERS = LIKHO_CONSONANT_COUNT + LIKHO_VOWEL_COUNT;
    auto said = [](int i) { return LIKHO_LETTER_SOUNDS[i]; };
    for (int a = 0; a < LETTERS; ++a) {
        for (int b = 0; b < a; ++b) CHECK(strcmp(said(a), said(b)) != 0, "letters %d and %d are both read %s", b, a, said(a));
    }
    matras();
    words();
    settled();
    curves();
    rows();
    order(LIKHO_CONSONANT_FIRST, LIKHO_LETTER_SOUNDS + LIKHO_CONSONANT_FIRST, CONSONANT_ORDER, sizeof(CONSONANT_ORDER) / sizeof(CONSONANT_ORDER[0]));
    order(LIKHO_VOWEL_FIRST, LIKHO_LETTER_SOUNDS, VOWEL_ORDER, sizeof(VOWEL_ORDER) / sizeof(VOWEL_ORDER[0]));
    letterFirst();
    keysApart();
    CHECK(LIKHO_VOWEL_FIRST == 0 && LIKHO_CONSONANT_FIRST == LIKHO_VOWEL_COUNT && LIKHO_MATRA_FIRST == LIKHO_CONSONANT_COUNT + LIKHO_VOWEL_COUNT &&
              LIKHO_WORD_FIRST == LIKHO_MATRA_FIRST + LIKHO_MATRA_COUNT && LIKHO_GLYPH_COUNT == LIKHO_WORD_FIRST + LIKHO_WORD_COUNT,
          "the sets do not follow one another");
    /* A tab's picture stays inside a button of 51 x 22 pixels. */
    for (int t = 0; t < 4; ++t) {
        for (uint8_t s = 0; s < LIKHO_TABS[t].strokeCount; ++s) {
            const LetterTracer::Stroke& st = LIKHO_TABS[t].strokes[s];
            for (uint8_t i = 0; i < st.count; ++i) {
                CHECK(abs(st.pts[i * 2]) <= 220 && abs(st.pts[i * 2 + 1]) <= 85, "tab %d leaves its button", t);
            }
        }
    }
    printf("%d checks, %d failures\n", checks, failures);
    return failures ? 1 : 0;
}
