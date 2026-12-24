// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

// Covers: wordsearch

// Host-side test of src/games/WordPictureTable.h: every word Word Search can
// hide has a picture of its own to end on.
//
// Build and run it with any host C++17 compiler:
//
//   g++ -std=c++17 -O2 -Wall -Wextra -I src -I src/games test/host/word_search_pictures_test.cpp -o word_search_pictures_test && ./word_search_pictures_test
//
// Every word in WORDS has exactly one picture and every picture a word in
// WORDS; no two words share a picture; every picture is well formed -- known
// shapes, known colours, inside its box, built in more than one part -- and
// drawing it, at a board's size, paints something with every part and never
// outside the card. A word added to the list fails here until it is drawn.
// Whether a picture looks like its word only a person can say:
// tools/word_pictures.py draws them all on one sheet.

#include "WordPictureTable.h"
#include "WordSearchCourse.h"

#include <cstdio>
#include <cstring>

namespace P = WordPictures;
namespace W = WordSearch;

static int failures = 0;
#define CHECK(cond, ...)                                         \
    do {                                                         \
        if (!(cond)) {                                           \
            if (++failures <= 20) {                              \
                std::printf("FAIL %s:%d: ", __FILE__, __LINE__); \
                std::printf(__VA_ARGS__);                        \
                std::printf("\n");                               \
            }                                                    \
        }                                                        \
    } while (0)

/* A canvas that keeps only where it was painted. */
struct Extent {
    int l = 9999, t = 9999, r = -9999, b = -9999;
    unsigned calls = 0;
    void at(int x0, int y0, int x1, int y1) {
        ++calls;
        if (x0 < l) l = x0;
        if (y0 < t) t = y0;
        if (x1 > r) r = x1;
        if (y1 > b) b = y1;
    }
    void fillCircle(int x, int y, int rad, uint16_t) { at(x - rad, y - rad, x + rad, y + rad); }
    void fillRoundRect(int x, int y, int w, int h, int, uint16_t) { at(x, y, x + w - 1, y + h - 1); }
    void fillTriangle(int a, int b1, int c, int d, int e, int f, uint16_t) {
        at(a, b1, a, b1);
        at(c, d, c, d);
        at(e, f, e, f);
    }
    bool drawCapsulesArt(const float*, uint16_t, uint16_t) { return false; }
};

/* The bytes up to and with END, or 0 if they do not read. */
static size_t lengthOf(const char* word, const uint8_t* p) {
    size_t n = 0;
    while (n < 600) {
        const uint8_t op = p[n];
        if (op == P::END) return n + 1;
        if (op == P::NEXT || op == P::BLINK) { ++n; continue; }
        CHECK(op <= P::ARC, "%s: no shape %u", word, op);
        if (op > P::ARC) return 0;
        CHECK((p[n + 1] & 0x3F) < P::COLOUR_COUNT, "%s: no colour %u", word, p[n + 1] & 0x3F);
        const uint8_t places = op == P::ELL ? 4 : op == P::CAP ? 4 : op == P::ARC ? 3 : op == P::BOX ? 4 : P::OPERANDS[op];
        for (uint8_t i = 0; i < places; ++i) {
            CHECK(p[n + 2 + i] <= 100, "%s: %u is outside the picture", word, p[n + 2 + i]);
        }
        n += 2u + P::OPERANDS[op];
    }
    CHECK(false, "%s: no end", word);
    return 0;
}

int main() {
    size_t bytes = 0;
    for (uint16_t i = 0; i < W::WORD_COUNT; ++i) {
        unsigned rows = 0;
        for (const P::Picture& p : P::PICTURES) rows += std::strcmp(p.word, W::WORDS[i]) == 0;
        CHECK(rows == 1, "%s has %u pictures, wants exactly one of its own", W::WORDS[i], rows);
        CHECK((P::pictureOf(W::WORDS[i]) != nullptr) == (rows > 0), "%s: pictureOf() disagrees", W::WORDS[i]);
    }
    for (uint16_t i = 0; i < P::PICTURE_COUNT; ++i) {
        const P::Picture& p = P::PICTURES[i];
        bool listed = false;
        for (uint16_t j = 0; j < W::WORD_COUNT && !listed; ++j) listed = std::strcmp(p.word, W::WORDS[j]) == 0;
        CHECK(listed, "%s is drawn but is not in WORDS", p.word);

        const size_t n = lengthOf(p.word, p.shapes);
        bytes += n;
        if (n == 0) continue;
        const uint8_t parts = P::partsIn(p.shapes);
        CHECK(parts >= 3 && parts <= 12, "%s is built in %u parts", p.word, parts);
        for (uint16_t j = 0; j < i; ++j) {
            const P::Picture& q = P::PICTURES[j];
            CHECK(n != lengthOf(q.word, q.shapes) || std::memcmp(p.shapes, q.shapes, n) != 0,
                  "%s and %s are the same picture", p.word, q.word);
        }
        /* On the card as the game draws it: 116px, 8 in from each side. */
        Extent all;
        P::Painter<Extent> whole(all, P::Place{0, 0, 116, 1, 0});
        for (uint8_t k = 0; k < parts; ++k) {
            const unsigned before = all.calls;
            whole.part(p.shapes, k);
            CHECK(all.calls > before, "%s: part %u paints nothing", p.word, k);
        }
        CHECK(all.l >= -5 && all.r <= 120 && all.t >= -4 && all.b <= 121,
              "%s reaches %d..%d by %d..%d, off its card", p.word, all.l, all.r, all.t, all.b);
        CHECK(all.r - all.l >= 60 || all.b - all.t >= 60, "%s is too small to see", p.word);
        if (P::blinks(p.shapes)) {
            const unsigned before = all.calls;
            whole.part(p.shapes, parts);
            CHECK(all.calls > before, "%s: its blink paints nothing", p.word);
        }
    }
    if (failures != 0) {
        std::printf("%d failure(s)\n", failures);
        return 1;
    }
    std::printf("ok: %u words, %u pictures, %u bytes\n", W::WORD_COUNT, P::PICTURE_COUNT,
                static_cast<unsigned>(bytes));
    return 0;
}
