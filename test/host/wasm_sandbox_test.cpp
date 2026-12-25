// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

// Host-side test of what a game from a card may make the console do beyond
// its own area and its own folder: the log it can cause to be written
// (src/wasm/WasmLog.h), where its drawing can land (src/wasm/WasmClip.h) and
// which files are listed and run at all (src/wasm/CardBench.h).
//
//   * a game that logs every frame for an hour: on a product nothing is
//     written; on a bench the file never passes WasmLog::FILE_MAX and is
//     never written two frames running;
//   * a blit, sprite or button whose numbers overflow 32 bits when added:
//     refused, or every pixel of it inside the area and inside the image;
//   * a bare <name>.wasm: neither listed nor run on a product.
//
// wasm/sandbox/make.py writes small hand-made modules that do the same three
// things to the real runtime on the PC build, and wasm/sandbox/check.py runs
// them there.
//
//   g++ -std=c++17 -Wall -Wextra -Isrc test/host/wasm_sandbox_test.cpp -o /tmp/wasm_sandbox && /tmp/wasm_sandbox

#include <cstdint>
#include <cstdio>
#include <cstring>

#include "wasm/CardBench.h"
#include "wasm/WasmClip.h"
#include "wasm/WasmLog.h"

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

constexpr int32_t AW = 320, AH = 210;   // the 2.8-inch board's area below the top bar
constexpr int32_t BIG = 2147483647;
constexpr int32_t SMALL = -2147483647 - 1;

/* ---- the log ------------------------------------------------------------ */

/* A file and the frames it was written in, as WasmApp.cpp writes it. */
struct FakeFile {
    size_t bytes = 0;
    uint32_t writes = 0;
    uint32_t lastFrame = 0xFFFFFFFF;
    bool twoFramesRunning = false;
};

template <size_t CAP>
void writeIfDue(WasmLog::Book<CAP>& book, FakeFile& f, uint32_t now, uint32_t frame, bool playing) {
    if (!book.due(now, playing)) return;
    f.bytes += book.size();
    ++f.writes;
    if (playing && f.lastFrame != 0xFFFFFFFF && frame == f.lastFrame + 1) f.twoFramesRunning = true;
    f.lastFrame = frame;
    book.written(now);
}

/* One hour at 50 frames a second, the game logging a line every frame, and
 * the console logging its own line now and then (a mark). */
template <size_t CAP>
FakeFile flood(bool keep, uint32_t& heard) {
    WasmLog::Book<CAP> book;
    FakeFile f;
    uint32_t now = 0;
    book.begin(keep, now);
    const char load[] = "       0 load: file=1234 B read=1.0ms ...\n";
    for (int i = 0; i < 12; ++i) book.add(load, sizeof(load) - 1);
    writeIfDue(book, f, now, 0, false);   // the end of loading
    heard = 0;
    const char line[] = "   12345 app: frame 123456 says hello to the log\n";
    for (uint32_t frame = 1; frame <= 50u * 3600u; ++frame) {
        now += 20;
        if (book.admitApp(now)) {
            ++heard;
            book.add(line, sizeof(line) - 1);
        }
        if (frame % 500 == 0) book.add(line, sizeof(line) - 1);   // a mark
        writeIfDue(book, f, now, frame, true);
    }
    char last[WasmLog::LAST_LINE_MAX];
    const int n = std::snprintf(last, sizeof(last), "%8lu log: %lu lines not kept\n", 0ul,
                                static_cast<unsigned long>(book.notKept()));
    book.add(last, static_cast<size_t>(n), true);
    writeIfDue(book, f, now, 0, false);   // the close
    return f;
}

static void testLog() {
    /* A product: the buffer is one byte, and nothing is ever written. */
    uint32_t heard = 0;
    const FakeFile product = flood<1>(false, heard);
    CHECK(product.writes == 0);
    CHECK(product.bytes == 0);
    /* Even asked to keep one, a one-byte buffer keeps nothing. */
    const FakeFile oneByte = flood<1>(true, heard);
    CHECK(oneByte.writes == 0);

    /* The game is heard four times a second, not fifty. */
    CHECK(heard <= 3600u * WasmLog::APP_LINES_PER_SECOND + WasmLog::APP_LINES_PER_SECOND);
    CHECK(heard >= 3600u * WasmLog::APP_LINES_PER_SECOND - WasmLog::APP_LINES_PER_SECOND);

    /* A bench: bounded, and never a write in two frames running. */
    const FakeFile bench = flood<576>(true, heard);
    CHECK(bench.bytes > 0);
    CHECK(bench.bytes <= WasmLog::FILE_MAX);
    CHECK(!bench.twoFramesRunning);
    /* At most one write in WRITE_GAP_MS while playing, plus load and close;
     * and since the file stops at FILE_MAX, far fewer than that. */
    CHECK(bench.writes <= 2 + 3600u * 1000u / WasmLog::WRITE_GAP_MS);
    CHECK(bench.writes <= 2 + WasmLog::FILE_MAX / (576 / 2));

    /* The last line fits in the room kept back for it, even with the file
     * otherwise full. */
    WasmLog::Book<576> book;
    book.begin(true, 0);
    char line[100];
    std::memset(line, 'x', sizeof(line));
    size_t total = 0;
    for (int i = 0; i < 1000; ++i) {
        if (book.add(line, sizeof(line))) total += sizeof(line);
        if (book.due(0, false)) book.written(0);
    }
    CHECK(total <= WasmLog::FILE_MAX - WasmLog::LAST_LINE_MAX);
    CHECK(book.notKept() > 0);
    CHECK(book.add(line, WasmLog::LAST_LINE_MAX - 1, true));
    CHECK(book.fileBytes() + book.size() <= WasmLog::FILE_MAX);

    /* Playing, a half-empty buffer is not written, nor one written a
     * moment ago; one half full, after the gap, is. */
    WasmLog::Book<576> b2;
    b2.begin(true, 1000);
    b2.add(line, 100);
    CHECK(!b2.due(1000 + WasmLog::WRITE_GAP_MS, true));
    CHECK(b2.due(1000, false));
    b2.add(line, 100);
    b2.add(line, 100);
    CHECK(!b2.due(1000 + WasmLog::WRITE_GAP_MS - 1, true));
    CHECK(b2.due(1000 + WasmLog::WRITE_GAP_MS, true));

    /* An overlong line is not kept, and nothing is cut in two. */
    WasmLog::Book<64> small;
    small.begin(true, 0);
    CHECK(!small.add(line, 65));
    CHECK(small.size() == 0);
}

/* ---- drawing ----------------------------------------------------------- */

static bool inside(int32_t x, int32_t y, int32_t w, int32_t h) {
    return x >= 0 && y >= 0 && w > 0 && h > 0 && static_cast<int64_t>(x) + w <= AW &&
           static_cast<int64_t>(y) + h <= AH;
}

/* What a game logs is one line, whatever it holds: a break in it would let
 * the game write a line that starts like the console's own reply. */
static void testWords() {
    const char said[] = "\r\nok v=\"1\"\x1b[2J\x00\x7f\xc3\xa9~";
    char out[sizeof(said)] = {};
    WasmLog::copyPrintable(out, said, sizeof(said) - 1);
    CHECK(memcmp(out, "..ok v=\"1\".[2J....~", sizeof(said) - 1) == 0);
}

static void testSane() {
    CHECK(WasmClip::sane(0));
    CHECK(WasmClip::sane(-32768));
    CHECK(WasmClip::sane(32767));
    CHECK(!WasmClip::sane(32768));
    CHECK(!WasmClip::sane(-32769));
    CHECK(!WasmClip::sane(BIG));
    CHECK(!WasmClip::sane(SMALL));
    CHECK(WasmClip::sane(1, 2, 3, 4));
    CHECK(!WasmClip::sane(1, 2, 3, BIG));
    CHECK(!WasmClip::sane(SMALL, 2, 3));
    /* What sane() buys: any two sane numbers, and the largest panel origin
     * any console has, add up without wrapping. */
    CHECK(static_cast<int64_t>(WasmClip::COORD_MAX) * 3 < INT32_MAX);
}

static void testButton() {
    const int32_t cases[][4] = {
        {100, 10, BIG, 20},            // x + w wraps negative in 32 bits
        {100, 10, 20, BIG},
        {10, 100, BIG - 50, 2},
        {BIG, BIG, 10, 10},
        {SMALL, 0, BIG, 50},
        {-100, -100, 100000, 100000},  // covers the area, numbers out of range
        {40000, 0, 10, 10},
        {0, -40000, 10, 50000},
    };
    for (const auto& c : cases) {
        int32_t x = c[0], y = c[1], w = c[2], h = c[3];
        const WasmClip::Button b = WasmClip::button(x, y, w, h, AW, AH);
        CHECK(b == WasmClip::Button::Nothing);
    }
    /* Sane numbers: framed when wholly inside, else cut to the area. */
    int32_t x = 10, y = 10, w = 50, h = 20;
    CHECK(WasmClip::button(x, y, w, h, AW, AH) == WasmClip::Button::Framed);
    CHECK(x == 10 && y == 10 && w == 50 && h == 20);
    x = 300, y = 200, w = 30000, h = 30000;
    CHECK(WasmClip::button(x, y, w, h, AW, AH) == WasmClip::Button::Clipped);
    CHECK(inside(x, y, w, h));
    x = -30000, y = -30000, w = 32767, h = 32767;
    CHECK(WasmClip::button(x, y, w, h, AW, AH) == WasmClip::Button::Clipped);
    CHECK(inside(x, y, w, h));
    x = 400, y = 0, w = 10, h = 10;
    CHECK(WasmClip::button(x, y, w, h, AW, AH) == WasmClip::Button::Nothing);
}

static void testImage() {
    /* The blit and sprite cases: the window must be inside the area, and
     * every pixel read from inside the w x h image. */
    const int32_t cases[][4] = {
        {BIG, 0, 16, 16},
        {0, BIG, 16, 16},
        {SMALL, SMALL, 16, 16},
        {BIG - 8, 5, 16, 16},
        {-16, -16, 16, 16},            // just off the top-left
        {-15, -15, 16, 16},            // one pixel showing
        {AW - 1, AH - 1, 1024, 1024},  // one pixel showing
        {-1000, -1000, 1024, 1024},
        {100, 100, 1025, 4},           // too wide
        {100, 100, 0, 4},
        {100, 100, 4, -4},
        {40000, 10, 4, 4},
        {10, -40000, 4, 4},
        {5, 7, 30, 20},
    };
    for (const auto& c : cases) {
        WasmClip::Window win{};
        const int32_t x = c[0], y = c[1], w = c[2], h = c[3];
        if (!WasmClip::image(x, y, w, h, AW, AH, win)) continue;
        CHECK(WasmClip::sane(x, y));
        CHECK(inside(win.x, win.y, win.w, win.h));
        CHECK(win.w <= w && win.h <= h);
        /* The last pixel the window reads is inside the image. */
        const uint64_t lastRead = win.skip + static_cast<uint64_t>(win.h - 1) * w + (win.w - 1);
        CHECK(lastRead < static_cast<uint64_t>(w) * h);
    }
    WasmClip::Window win{};
    CHECK(!WasmClip::image(BIG, 0, 16, 16, AW, AH, win));
    CHECK(!WasmClip::image(SMALL, SMALL, 16, 16, AW, AH, win));
    CHECK(!WasmClip::image(-16, -16, 16, 16, AW, AH, win));
    CHECK(WasmClip::image(-15, -15, 16, 16, AW, AH, win));
    CHECK(win.x == 0 && win.y == 0 && win.w == 1 && win.h == 1 && win.skip == 15u * 16u + 15u);
    CHECK(WasmClip::image(5, 7, 30, 20, AW, AH, win));
    CHECK(win.x == 5 && win.y == 7 && win.w == 30 && win.h == 20 && win.skip == 0);
}

/* ---- which files are games --------------------------------------------- */

static void testBench() {
    /* A product: only a game in a folder (whose listing is then judged). */
    CHECK(CardBench::lists(true, false));
    CHECK(!CardBench::lists(false, false));
    CHECK(!CardBench::keepsLog(false));
    CHECK(!CardBench::takesPut(false));
    /* A bench: the bare file, the cable and the log as well. */
    CHECK(CardBench::lists(true, true));
    CHECK(CardBench::lists(false, true));
    CHECK(CardBench::keepsLog(true));
    CHECK(CardBench::takesPut(true));

    /* A board takes cards by its slot; one without takes none, but on a
     * bench, which has the cable. */
    CHECK(CardBench::takesCards(true, false));
    CHECK(!CardBench::takesCards(false, false));
    CHECK(CardBench::takesCards(false, true));
    /* This test is built as every product is: with nothing said, the
     * switch is off. */
    CHECK(!CardBench::ON);
    CHECK(!CardBench::lists(false));
}

int main() {
    testLog();
    testWords();
    testSane();
    testButton();
    testImage();
    testBench();
    std::printf("%d checks, %d failed\n", checks, failures);
    return failures == 0 ? 0 : 1;
}
