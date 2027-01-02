// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

// Host-side test of how the console tells whether a game from a card drew its
// picture again after the saver, sleep or the lock screen took it off the
// panel (src/wasm/WasmPicture.h).
//
//   g++ -std=c++17 -Wall -Wextra -Isrc test/host/wasm_picture_test.cpp -o /tmp/wasm_picture && /tmp/wasm_picture

#include <cstdint>
#include <cstdio>

#include "vm/Shapes.h"
#include "wasm/WasmPicture.h"

#define CHECK(cond)                                                     \
    do {                                                                \
        ++checks;                                                       \
        if (!(cond)) {                                                  \
            std::printf("FAILED line %d: %s\n", __LINE__, #cond);       \
            ++failures;                                                 \
        }                                                               \
    } while (0)

static int checks = 0;
static int failures = 0;

using WasmPicture::GIVEN_MS;
using WasmPicture::Watch;

constexpr int32_t W = 320, H = 210;

/* Play `frame` for three seconds after a wake: how often it is started again. */
template <typename Frame>
static int afterWake(Watch& watch, Frame frame, uint32_t from = 1000) {
    watch.lost(from);
    int again = 0;
    for (uint32_t ms = 0; ms < 3000; ms += 20) {
        frame(static_cast<int>(ms / 20));
        if (watch.frameDone(from + ms)) ++again;
    }
    return again;
}

/* A list of shapes as WasmDraw.cpp's fill_shapes notes it: each run it paints. */
struct Noted {
    Watch& watch;
    void run(int x, int y, int w, int h, uint16_t colour) {
        if (colour) watch.drew(x, y, w, h);
        else watch.blacked(x, y, w, h);
    }
};

/* A background drawn once, then these shapes alone, every frame. */
template <int N>
static int shapesAlone(const Vm::Shape (&list)[N]) {
    Watch w;
    w.begin(W, H);
    w.drew(0, 0, W, H);
    w.frameDone(0);
    return afterWake(w, [&](int) {
        int at = 0;
        Noted out{w};
        Vm::drawShapes(W, H, out, [&](Vm::Shape& s) { return at < N && (s = list[at++], true); });
    });
}

static void shapes() {
    CHECK(shapesAlone({Vm::Shape{0, 0, W, H, 1, Vm::SHAPE_FRAME}}) == 1);
    CHECK(shapesAlone({Vm::Shape{W / 2, H / 2, 190, 188, 1, Vm::SHAPE_RING}}) == 1);
    CHECK(shapesAlone({Vm::Shape{W / 2, H / 2, 190, 188, 0, Vm::SHAPE_RING}}) == 1);
    CHECK(shapesAlone({Vm::Shape{10, 10, 10, 10, 0, Vm::SHAPE_CLIP}, Vm::Shape{0, 0, W, H, 1, Vm::SHAPE_RECT}}) == 1);
    CHECK(shapesAlone({Vm::Shape{0, 0, W - 1, H - 1, 1, Vm::SHAPE_LINE}}) == 1);
    /* All of it is all of it, however it is painted. */
    CHECK(shapesAlone({Vm::Shape{0, 0, W, H, 1, Vm::SHAPE_RECT}}) == 0);
    CHECK(shapesAlone({Vm::Shape{W / 2, H / 2, 200, 0, 1, Vm::SHAPE_DISC}}) == 0);
    CHECK(shapesAlone({Vm::Shape{0, 0, W - 1, 0, 1, Vm::SHAPE_TRIANGLE}, Vm::Shape{0, H - 1, 0, 0, 0, 0},
                       Vm::Shape{W - 1, 0, W - 1, H - 1, 1, Vm::SHAPE_TRIANGLE}, Vm::Shape{0, H - 1, 0, 0, 0, 0}}) == 0);
}

int main() {
    shapes();
    Watch w;
    auto nothing = [](int) {};
    auto everything = [&](int) { w.drew(0, 0, W, H); };

    /* A menu drawn once. */
    w.begin(W, H);
    w.drew(0, 0, W, H);
    CHECK(!w.frameDone(0));
    CHECK(!w.frameDone(20));
    CHECK(afterWake(w, nothing) == 1);

    /* Not before its time, and across millis() wrapping. */
    w.lost(0xFFFFFF00u);
    CHECK(!w.frameDone(0xFFFFFF00u + GIVEN_MS - 1));
    CHECK(w.frameDone(0xFFFFFF00u + GIVEN_MS));
    CHECK(!w.frameDone(0xFFFFFF00u + GIVEN_MS + 20));

    /* Everything every frame, or once in the time it is given. */
    w.begin(W, H);
    w.drew(0, 0, W, H);
    w.frameDone(0);
    CHECK(afterWake(w, everything) == 0);
    CHECK(afterWake(w, [&](int i) { if (i == 30) w.drew(0, 0, W, H); }) == 0);

    /* A frame that once painted the area three times over does not make one
     * plain repaint too little. */
    w.begin(W, H);
    for (int i = 0; i < 3; ++i) w.drew(0, 0, W, H);
    w.frameDone(0);
    CHECK(afterWake(w, everything) == 0);

    /* Only its score and what moves: the board under them is gone. */
    w.begin(W, H);
    w.drew(0, 0, W, H);
    w.frameDone(0);
    CHECK(afterWake(w, [&](int i) {
              w.drew(0, 0, W / 2, 24);
              w.drew(i, 100, 20, 20);
          }) == 1);

    /* Small things all over the screen, in every cell, are not a picture of
     * the background they stood on. */
    w.begin(W, H);
    w.drew(0, 0, W, H);
    w.frameDone(0);
    CHECK(afterWake(w, [&](int) {
              for (int y = 0; y < 8; ++y)
                  for (int x = 0; x < 8; ++x) w.drew(x * 40 + 4, y * 26 + 4, 8, 8);
          }) == 1);

    /* Words on the bare black area, written every frame: all of it is back. */
    w.begin(W, H);
    w.drew(100, 40, 80, 16);
    w.drew(90, 120, 120, 16);
    w.frameDone(0);
    CHECK(afterWake(w, [&](int) {
              w.drew(100, 40, 80, 16);
              w.drew(90, 120, 120, 16);
          }) == 0);

    /* The whole area blacked once, then a playfield in the middle painted
     * every frame: the margin is as black as the console left it. */
    w.begin(W, H);
    w.blacked(0, 0, W, H);
    w.frameDone(0);
    auto field = [&](int) { w.drew(80, 5, 160, 200); };
    field(0);
    w.frameDone(20);
    CHECK(afterWake(w, field) == 0);

    /* The same, with a title drawn over it all first and then blacked: in
     * its own frame, or in the one that drew the title. */
    w.begin(W, H);
    w.drew(0, 0, W, H);
    w.frameDone(0);
    w.blacked(0, 0, W, H);
    field(0);
    w.frameDone(20);
    CHECK(afterWake(w, field) == 0);
    CHECK(afterWake(w, field) == 0);
    w.begin(W, H);
    w.drew(0, 0, W, H);
    w.blacked(0, 0, W, H);
    w.frameDone(0);
    CHECK(afterWake(w, nothing) == 0);

    /* A black playfield whose edges cut through cells, small things moving
     * in it, after a coloured title. */
    w.begin(W, H);
    w.drew(0, 0, W, H);
    w.frameDone(0);
    w.blacked(0, 0, W, H);
    auto moving = [&](int i) {
        w.blacked(70, 10, 170, 190);
        w.drew(70 + i % 160, 12 + i % 180, 8, 8);
    };
    for (int i = 0; i < 400; ++i) {
        moving(i);
        w.frameDone(20 * i);
    }
    CHECK(afterWake(w, moving, 9000) == 0);

    /* A ball on black, drawn every frame and rubbed out with a black box of
     * its own size: the box covers no whole cell, so every cell the ball has
     * been in is still waited for, and the game is started again. This is how
     * it is, not a wish: such a game must export redraw() (wasm/braino.h). */
    auto ball = [&](int i) {
        if (i > 0) w.blacked((i - 1) % 300, 100, 10, 10);
        w.drew(i % 300, 100, 10, 10);
    };
    w.begin(W, H);
    for (int i = 0; i < 300; ++i) {
        ball(i);
        w.frameDone(20 * i);
    }
    CHECK(afterWake(w, ball, 9000) == 1);
    /* The same ball with the whole area blacked every frame is left alone. */
    auto cleared = [&](int i) {
        w.blacked(0, 0, W, H);
        w.drew(i % 300, 100, 10, 10);
    };
    w.begin(W, H);
    for (int i = 0; i < 300; ++i) {
        cleared(i);
        w.frameDone(20 * i);
    }
    CHECK(afterWake(w, cleared, 9000) == 0);

    /* Blacked once whole, then only words, all of them every frame. */
    w.begin(W, H);
    w.blacked(0, 0, W, H);
    auto words = [&](int) {
        w.drew(100, 40, 80, 16);
        w.drew(90, 120, 120, 16);
    };
    words(0);
    w.frameDone(0);
    CHECK(afterWake(w, words) == 0);

    /* Painted again a half at a time, each on black, and never after. */
    w.begin(W, H);
    w.drew(0, 0, W, H);
    w.frameDone(0);
    auto halves = [&](int i) {
        if (i > 1) return;
        w.blacked(i * W / 2, 0, W / 2, H);
        w.drew(i * W / 2 + 20, 20, 100, 100);
    };
    CHECK(afterWake(w, halves) == 0);
    /* And what it drew after that wake is missed at the next one. */
    CHECK(afterWake(w, nothing) == 1);

    /* Black does not hide a loss: a score drawn once beside the playfield,
     * and a menu on black drawn once, are still gone. */
    w.begin(W, H);
    w.blacked(0, 0, W, H);
    w.drew(4, 4, 60, 16);
    w.frameDone(0);
    CHECK(afterWake(w, field) == 1);
    w.begin(W, H);
    w.blacked(0, 0, W, H);
    w.drew(60, 60, 200, 40);
    w.frameDone(0);
    CHECK(afterWake(w, nothing) == 1);
    /* Nor does a black patch that covers no whole cell. */
    w.begin(W, H);
    w.drew(0, 0, W, H);
    w.frameDone(0);
    CHECK(afterWake(w, [&](int) { w.blacked(41, 27, 38, 25); }) == 1);

    /* A game that has drawn nothing has lost nothing. */
    w.begin(W, H);
    w.frameDone(0);
    CHECK(afterWake(w, nothing) == 0);

    /* The corners, on areas of an odd size and of a television's. */
    const int32_t sizes[][2] = {{320, 210}, {479, 291}, {3840, 2000}, {7, 5}};
    for (const auto& s : sizes) {
        w.begin(s[0], s[1]);
        w.drew(s[0] - 1, s[1] - 1, 1, 1);
        w.drew(0, 0, 1, 1);
        w.frameDone(0);
        CHECK(afterWake(w, [&](int) { w.drew(0, 0, 1, 1); }) == 1);
        CHECK(afterWake(w, [&](int) { w.drew(0, 0, s[0], s[1]); }) == 0);
        /* Black one pixel short of the area leaves the last corner; all of
         * it leaves nothing to miss. */
        w.begin(s[0], s[1]);
        w.drew(s[0] - 1, s[1] - 1, 1, 1);
        w.frameDone(0);
        w.blacked(0, 0, s[0] - 1, s[1] - 1);
        w.frameDone(20);
        CHECK(afterWake(w, nothing) == 1);
        w.blacked(0, 0, s[0], s[1]);
        w.frameDone(9000);
        CHECK(afterWake(w, nothing, 9020) == 0);
    }

    std::printf("%d checks, %d failures\n", checks, failures);
    return failures ? 1 : 0;
}
