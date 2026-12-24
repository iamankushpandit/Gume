// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

// Covers: wordsearch

// Host-side test of src/games/WordPictureTable.h, WordPictures.h and
// WordSearchScratch.h: every word Word Search can hide has a picture of its
// own, to be scratched free in the word's own boxes.
//
// Build and run it with any host C++17 compiler:
//
//   g++ -std=c++17 -O2 -Wall -Wextra -I src -I src/games test/host/word_search_pictures_test.cpp -o word_search_pictures_test && ./word_search_pictures_test
//
// Every word in WORDS has exactly one picture and every picture a word in
// WORDS. Every picture is well formed -- known shapes, known colours, inside
// its 100 x 100 -- and in every box the grids have, 18 pixels to 26, it fills
// the box one way, never reaches past it, and no two look alike. The strokes
// take every pixel of a box once and none twice, box after box, along a word
// that runs any of the eight ways, and a frame never costs more than one stroke
// of the largest box, counted in shapes read, pixels asked about and roots
// taken, whatever the frame has to catch up with. A word added to the list fails here until
// it is drawn. Whether a picture looks like its word only a person can say:
// tools/word_pictures.py draws them all on one sheet, at the smallest box.

#define WORD_PICTURES_COUNT
#include "WordPictureTable.h"
#include "WordSearchCourse.h"
#include "WordSearchScratch.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <vector>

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

/* A picture in a box, as the game works it out. */
static std::vector<uint16_t> drawn(const uint8_t* p, int16_t w, int16_t h, uint16_t ground = 0x0841) {
    static P::Drawing at;
    at.make(p, w, h, 0xFFFF, ground);
    std::vector<uint16_t> out(static_cast<size_t>(w) * h);
    for (int16_t y = 0; y < h; ++y) at.row(y, 0, w, &out[static_cast<size_t>(y) * w]);
    return out;
}
static int apart(uint16_t a, uint16_t b) {
    return std::abs((a >> 11) - (b >> 11)) + std::abs((a >> 5 & 63) - (b >> 5 & 63)) / 2 + std::abs((a & 31) - (b & 31));
}

/* How the letters are rubbed away: which pixel when, and nothing twice. */
static void strokesTest() {
    for (int16_t w = 16; w <= 200; w = static_cast<int16_t>(w < 32 ? w + 1 : w + 23)) {
        for (const int16_t h : {w, static_cast<int16_t>(w * 8 / 9), static_cast<int16_t>(w + 5)}) {
            for (int16_t y = 0; y < h; ++y) {
                CHECK(W::scratchedTo(0, y, w, h) == 0, "%d x %d row %d starts scratched", w, h, y);
                CHECK(W::scratchedTo(W::STROKES, y, w, h) == w, "%d x %d row %d ends short", w, h, y);
                for (uint8_t s = 0; s < W::STROKES; ++s) {
                    CHECK(W::scratchedTo(s, y, w, h) <= W::scratchedTo(s + 1, y, w, h),
                          "%d x %d row %d: stroke %u goes back", w, h, y, s);
                }
            }
            for (uint8_t s = 0; s < W::STROKES; ++s) {
                int took = 0;
                for (int16_t y = 0; y < h; ++y) took += W::scratchedTo(s + 1, y, w, h) - W::scratchedTo(s, y, w, h);
                CHECK(took * 20 > w * h, "%d x %d: stroke %u takes only %d pixels", w, h, s, took);
            }
        }
    }
    for (uint8_t boxes = 3; boxes <= W::MAX_COLS; ++boxes) {
        CHECK(W::strokesDue(0, boxes) == 0 && W::strokesDue(W::SCRATCH_AFTER_MS - 1, boxes) == 0,
              "%u boxes: scratched before the word was seen", boxes);
        for (uint32_t ran = 1; ran <= W::scratchedAt(boxes) + W::ENJOY_MS; ++ran) {
            const int more = W::strokesDue(ran, boxes) - W::strokesDue(ran - 1, boxes);
            CHECK(more == 0 || more == 1, "%u boxes at %u ms: %d strokes at once", boxes, ran, more);
        }
        CHECK(W::strokesDue(W::scratchedAt(boxes) - 1, boxes) == boxes * W::STROKES - 1 &&
                  W::strokesDue(W::scratchedAt(boxes), boxes) == boxes * W::STROKES,
              "%u boxes are not all out when they are said to be", boxes);
    }
    CHECK(W::strokesDue(0xFFFFFFFFu, 10) == 10 * W::STROKES, "a long wait makes too many strokes");
}

/* What one frame may cost on a board: a stroke of its largest box, which is 42
 * by 37 pixels on the 480 x 320 one, with the picture read for the first time
 * in the same frame. */
constexpr int16_t LARGEST_W = 42, LARGEST_H = 37;
constexpr uint32_t MOST_SHAPES = P::MAX_SHAPES, MOST_DOTS = 2200, MOST_ROOTS = 1700;

/* The word as the game draws it, frame after frame, `frameMs` apart: what each
 * frame costs, and that every box ends as its picture. A full repaint, or the
 * selector's ring lifted off a box, comes at `upsetAt`. */
enum class Upset { None, Repaint, Ring };
static P::Work playTest(const P::Picture& p, uint8_t boxes, uint32_t frameMs, Upset upset, uint32_t upsetAt) {
    static P::Drawing drawing;
    drawing = P::Drawing();
    const size_t size = static_cast<size_t>(LARGEST_W) * LARGEST_H;
    const std::vector<uint16_t> whole = drawn(p.shapes, LARGEST_W, LARGEST_H);
    std::vector<std::vector<uint16_t>> glass(boxes, std::vector<uint16_t>(size, 0));
    W::Scratched scratched;
    P::Work most;
    for (uint32_t ran = 0; ran < W::scratchedAt(boxes) + W::ENJOY_MS; ran += frameMs) {
        if (upset != Upset::None && ran >= upsetAt) {
            for (uint8_t b = 0; b < boxes; ++b) {
                if (upset == Upset::Ring && b != 1) continue;
                scratched.again(b);
                std::fill(glass[b].begin(), glass[b].end(), uint16_t{0});
            }
            upset = Upset::None;
        }
        uint8_t box, stroke;
        P::work = P::Work();
        if (scratched.next(W::strokesDue(ran, boxes), box, stroke)) {
            if (!drawing.is(p.shapes, LARGEST_W, LARGEST_H, 0xFFFF, 0x0841)) {
                drawing.make(p.shapes, LARGEST_W, LARGEST_H, 0xFFFF, 0x0841);
            }
            for (int16_t y = 0; y < LARGEST_H; ++y) {
                const int16_t from = W::scratchedTo(stroke, y, LARGEST_W, LARGEST_H);
                const int16_t to = W::scratchedTo(stroke + 1, y, LARGEST_W, LARGEST_H);
                if (from < to) drawing.row(y, from, to, &glass[box][static_cast<size_t>(y) * LARGEST_W + from]);
            }
            scratched.drew(box);
        }
        most.shapes = std::max(most.shapes, P::work.shapes);
        most.dots = std::max(most.dots, P::work.dots);
        most.roots = std::max(most.roots, P::work.roots);
    }
    for (uint8_t b = 0; b < boxes; ++b) CHECK(glass[b] == whole, "%s: box %u does not end as its picture", p.word, b);
    return most;
}

static void costTest() {
    P::Work most;
    const char* busiest = "";
    for (const P::Picture& p : P::PICTURES) {
        const uint8_t boxes = static_cast<uint8_t>(std::strlen(p.word));
        const uint32_t out = W::scratchedAt(boxes);
        for (const P::Work& w : {playTest(p, boxes, 20, Upset::None, 0), playTest(p, boxes, 70, Upset::None, 0),
                                 playTest(p, boxes, 20, Upset::Repaint, out / 2), playTest(p, boxes, 20, Upset::Repaint, out + 200),
                                 playTest(p, boxes, 20, Upset::Ring, out + 200)}) {
            CHECK(w.shapes <= MOST_SHAPES && w.dots <= MOST_DOTS && w.roots <= MOST_ROOTS,
                  "%s: a frame reads %u shapes, asks %u pixels, takes %u roots", p.word, w.shapes, w.dots, w.roots);
            if (w.dots > most.dots) busiest = p.word;
            most = {std::max(most.shapes, w.shapes), std::max(most.dots, w.dots), std::max(most.roots, w.roots)};
        }
    }
    std::printf("the most one frame does on %d x %d: %u shapes, %u pixels (%s), %u roots\n", LARGEST_W, LARGEST_H,
                most.shapes, most.dots, busiest, most.roots);
}

/* The word's own cells, all eight ways, in the order it is read. */
static void runTest() {
    for (uint8_t dir = 0; dir < 8; ++dir) {
        for (uint8_t len = 3; len <= W::MAX_ROWS; ++len) {
            const int r = W::DR[dir] < 0 ? len - 1 : 0, c = W::DC[dir] < 0 ? len - 1 : 1;
            if (c + W::DC[dir] * (len - 1) >= W::MAX_COLS) continue;
            const int r2 = r + W::DR[dir] * (len - 1), c2 = c + W::DC[dir] * (len - 1);
            const W::Run run = W::runOf(static_cast<uint8_t>(r * W::MAX_COLS + c),
                                        static_cast<uint8_t>(r2 * W::MAX_COLS + c2), W::MAX_COLS);
            CHECK(run.boxes == len, "way %u: %u boxes for %u letters", dir, run.boxes, len);
            for (uint8_t i = 0; i < len; ++i) {
                CHECK(run.cell(i) == (r + W::DR[dir] * i) * W::MAX_COLS + c + W::DC[dir] * i,
                      "way %u: box %u is not the word's", dir, i);
            }
        }
    }
}

/* The bytes up to and with END, or 0 if they do not read. */
static size_t lengthOf(const char* word, const uint8_t* p) {
    size_t n = 0;
    unsigned more = 0;
    while (n < 600) {
        const uint8_t op = p[n];
        if (op == P::END) return n + 1;
        if (op == P::MORE) {
            CHECK(more++ == 0 && n > 0, "%s: MORE is once, and after something", word);
            ++n;
            continue;
        }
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
    std::vector<std::vector<uint16_t>> small;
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
        /* The boxes the boards have, and one big enough for what is after MORE. */
        constexpr int16_t SIZES[][2] = {{18, 18}, {19, 19}, {20, 20}, {21, 21}, {22, 22}, {24, 24}, {26, 28},
                                        {30, 26}, {33, 29}, {36, 32}, {39, 37}, {LARGEST_W, LARGEST_H}, {90, 90}};
        for (const auto& size : SIZES) {
            const int16_t w = size[0], h = size[1];
            const std::vector<uint16_t> whole = drawn(p.shapes, w, h);
            /* Rubbed free in strokes it is the picture drawn at once. */
            static P::Drawing at;
            at.make(p.shapes, w, h, 0xFFFF, 0x0841);
            unsigned wanted = 0;
            for (const uint8_t* q = P::shapeAt(p.shapes, w == 90); q != nullptr; q = P::nextShape(q, w == 90)) ++wanted;
            CHECK(at.count() == wanted, "%s at %d: %u of its %u shapes", p.word, w, at.count(), wanted);
            std::vector<uint16_t> bit(static_cast<size_t>(w) * h, 0);
            for (uint8_t s = 0; s < W::STROKES; ++s) {
                for (int16_t y = 0; y < h; ++y) {
                    const int16_t from = W::scratchedTo(s, y, w, h), to = W::scratchedTo(s + 1, y, w, h);
                    if (from < to) at.row(y, from, to, &bit[static_cast<size_t>(y) * w + from]);
                }
            }
            CHECK(bit == whole, "%s at %d is not the same in strokes", p.word, w);
            int seen = 0, l = w, t = h, r = -1, b = -1;
            for (int y = 0; y < h; ++y) {
                for (int x = 0; x < w; ++x) {
                    if (apart(whole[static_cast<size_t>(y) * w + x], 0x0841) < 4) continue;
                    ++seen;
                    l = x < l ? x : l;
                    r = x > r ? x : r;
                    t = y < t ? y : t;
                    b = y > b ? y : b;
                }
            }
            /* MOON is a circle with a bite out of it, so a little less. */
            CHECK((r - l + 1) * 5 >= w * 4 || (b - t + 1) * 5 >= h * 4, "%s at %d is %d by %d, not the size of its box", p.word, w,
                  r - l + 1, b - t + 1);
            CHECK(seen * 5 >= w * h, "%s at %d paints %d pixels", p.word, w, seen);
        }
        static P::Drawing big;
        big.make(p.shapes, 90, 90, 0xFFFF, 0x0841);
        const P::Extent e = big.extent;
        CHECK(e.l > -8 && e.t > -8 && e.r < 108 && e.b < 108, "%s reaches out of its 100 x 100", p.word);
        small.push_back(drawn(p.shapes, 18, 18));
        for (uint16_t j = 0; j + 1u < small.size(); ++j) {
            int off = 0;
            for (size_t k = 0; k < small[j].size(); ++k) off += apart(small[j][k], small.back()[k]) > 12;
            CHECK(off >= 60, "%s and %s look alike in the smallest box (%d pixels)", p.word, P::PICTURES[j].word, off);
        }
    }
    strokesTest();
    runTest();
    costTest();
    if (failures != 0) {
        std::printf("%d failure(s)\n", failures);
        return 1;
    }
    std::printf("ok: %u words, %u pictures, %u bytes\n", W::WORD_COUNT, P::PICTURE_COUNT,
                static_cast<unsigned>(bytes));
    return 0;
}
