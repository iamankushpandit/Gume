// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

// What a card game sees when it asks the console for a picture or a list of
// shapes (src/vm/Picture.h, src/vm/Shapes.h, src/wasm/NoPicture.h).
//
// A picture is on the panel whole, pixel for pixel, or the whole of its place
// is the console's "Picture not found": missing, damaged anywhere, or with no
// memory for it, not one pixel of the picture before and not one of the half
// that came. Nothing beside the place is touched. And neither a damaged
// picture nor a list of shapes made to do harm goes on for long.
//
//   g++ -std=c++17 -O2 -Wall -Wextra -fsanitize=address,undefined -Isrc -Iinclude -Ihost -Ihost/shim -DGUME_BOARD_HEADER='"boards/host.h"' test/host/card_picture_test.cpp src/ui/WrapLines.cpp src/ui/LangText.cpp src/ui/LangGlyphs.cpp -o /tmp/card_picture && /tmp/card_picture

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
#include <vector>

#include "PanelPixels.h"
#include "vm/Picture.h"
#include "vm/Shapes.h"
#include "wasm/NoPicture.h"

using Bytes = std::vector<uint8_t>;

static int checks = 0, failures = 0;
#define CHECK(cond) do { ++checks; if (!(cond)) { if (++failures < 30) std::printf("FAILED line %d: %s\n", __LINE__, #cond); } } while (0)

constexpr uint16_t BEFORE = 0xF81F, BESIDE = 0x07E0;
constexpr NoPicture::Colours COLOURS{0x18E3, 0x8410, 0x8410, 0xFFFF};
constexpr const char* WORDS = "Picture not found";

struct Lent : Vm::Env {
    std::map<void*, size_t> held;
    size_t now = 0, room = 1 << 20;
    uint32_t clock = 0, tick = 1;
    void* take(size_t n) override {
        if (now + n > room) return nullptr;
        void* p = malloc(n);
        held[p] = n;
        now += n;
        return p;
    }
    void give(void* p) override { now -= held[p]; held.erase(p); free(p); }
    uint32_t micros() override { return clock += tick; }
    bool keepGoing() override { return true; }
};

/* A file whose pictures begin at 512; every piece is held to its sum, but
 * where `trust` says the damage is to get through. */
struct Book : Vm::Album {
    Lent lent;
    Bytes good, now;
    bool trust = false, any = true;
    void hold(const Bytes& picture) {
        good.assign(Vm::PIECE, 0);
        good.insert(good.end(), picture.begin(), picture.end());
        good.resize((good.size() + Vm::PIECE - 1) / Vm::PIECE * Vm::PIECE);
        now = good;
    }
    uint32_t find(int32_t number, int32_t, int32_t) override { return any && number == 7 ? Vm::PIECE : 0; }
    Vm::Env& env() override { return lent; }
    bool read(uint32_t at, uint8_t* to, uint32_t n) override {
        CHECK(at % Vm::PIECE == 0 && n % Vm::PIECE == 0);
        if (at > now.size() || n > now.size() - at) return false;
        if (!trust && memcmp(&now[at], &good[at], n) != 0) return false;
        memcpy(to, &now[at], n);
        return true;
    }
};

struct OnPanel : Vm::PictureSink {
    PanelPixels& p;
    int32_t x, y, w;
    uint32_t n = 0;
    OnPanel(PanelPixels& panel, int32_t ax, int32_t ay, int32_t aw) : p(panel), x(ax), y(ay), w(aw) {}
    void push(const uint16_t* px, uint32_t many) override {
        for (uint32_t i = 0; i < many; ++i, ++n) p.drawPixel(x + static_cast<int32_t>(n) % w, y + static_cast<int32_t>(n) / w, px[i]);
    }
};

static Bytes made(uint8_t form, uint8_t colours, uint16_t w, uint16_t h, const Bytes& palette, const Bytes& body, uint16_t runs = 0, uint16_t layers = 0) {
    const Vm::PictureHead head{Vm::PictureHead::MAGIC, form, colours, w, h, runs, layers, 0, static_cast<uint32_t>(body.size()), 0};
    Bytes out(sizeof(head));
    memcpy(out.data(), &head, sizeof(head));
    out.insert(out.end(), palette.begin(), palette.end());
    out.insert(out.end(), body.begin(), body.end());
    return out;
}

/* W by H in no order anybody could guess, so that it is several pieces long. */
constexpr int32_t W = 60, H = 50, X = 9, Y = 7;
static std::vector<uint16_t> wanted;
static Bytes packed() {
    Bytes palette, body;
    for (int i = 0; i < 128; ++i) { palette.push_back(static_cast<uint8_t>(i * 7)); palette.push_back(static_cast<uint8_t>(i)); }
    wanted.clear();
    srand(3);
    while (wanted.size() < static_cast<size_t>(W * H)) {
        const int c = rand() % 128;
        const auto colour = static_cast<uint16_t>(static_cast<uint8_t>(c * 7) | c << 8);
        body.push_back(static_cast<uint8_t>(c));
        wanted.push_back(colour);
        if (rand() % 3 == 0) {
            const size_t left = static_cast<size_t>(W * H) - wanted.size();
            size_t more = static_cast<size_t>(1 + rand() % 9);
            if (more > left) more = left;
            if (more) body.push_back(static_cast<uint8_t>(127 + more));
            wanted.insert(wanted.end(), more, colour);
        }
    }
    return made(Vm::PICTURE_PACKED, 127, W, H, palette, body);
}

/* A red box in the middle half, of 40 by 40. */
static Bytes drawing() {
    return made(Vm::PICTURE_DRAWING, 0, 40, 40, {}, {3, 10, 0, 10, 0, 5, 0, 255, 0, 0, 255, 0, 0, 0, 30, 0, 20, 0, 0x80, 20, 0, 255, 255}, 2, 1);
}

struct Seen {
    PanelPixels panel{80, 64, BESIDE};
    Vm::Shown said;
};

/* As WasmDraw.cpp asks for one. */
static Seen ask(Book& book, int32_t number, int32_t w = W, int32_t h = H) {
    Seen s;
    s.panel.fillRect(X, Y, w, h, BEFORE);
    OnPanel to(s.panel, X, Y, w);
    Vm::PictureShow show;
    s.said = show.show(book, number, to, w, h, 0xFFFF);
    CHECK(book.lent.now == 0);
    CHECK(to.n <= static_cast<uint32_t>(w * h));
    if (s.said != Vm::Shown::Whole) NoPicture::draw(s.panel, X, Y, w, h, WORDS, 16, 0, COLOURS);
    CHECK(s.panel.outside == 0);
    for (int y = 0; y < 64; ++y)
        for (int x = 0; x < 80; ++x)
            if (x < X || y < Y || x >= X + w || y >= Y + h) { if (s.panel.at(x, y) != BESIDE) { CHECK(!"beside the picture"); return s; } }
    return s;
}

static bool whole(const Seen& s) {
    for (int32_t i = 0; i < W * H; ++i) if (s.panel.at(X + i % W, Y + i / W) != wanted[static_cast<size_t>(i)]) return false;
    return s.said == Vm::Shown::Whole;
}
/* The place, exactly as the console draws it over nothing at all. */
static bool notFound(const Seen& s, int32_t w = W, int32_t h = H) {
    PanelPixels one(80, 64, 0x1234);
    NoPicture::draw(one, X, Y, w, h, WORDS, 16, 0, COLOURS);
    for (int32_t y = Y; y < Y + h; ++y)
        for (int32_t x = X; x < X + w; ++x)
            if (s.panel.at(x, y) != one.at(x, y) || s.panel.at(x, y) == BEFORE || s.panel.at(x, y) == 0x1234) return false;
    return true;
}

static void pictures() {
    Book book;
    book.hold(packed());
    CHECK(book.good.size() > 3 * Vm::PIECE);
    CHECK(whole(ask(book, 7)));

    /* Missing. */
    Seen s = ask(book, 8);
    CHECK(s.said == Vm::Shown::NoSuch && notFound(s));

    /* Damaged: one byte, in every piece of it, the last included. */
    for (size_t at = Vm::PIECE; at < book.good.size(); at += 97) {
        book.now = book.good;
        book.now[at] ^= 0x10;
        s = ask(book, 7);
        CHECK(s.said == Vm::Shown::Damaged && notFound(s));
        if (s.said != Vm::Shown::Damaged) std::printf("  at %zu of %zu\n", at, book.good.size());
    }
    book.now = book.good;
    book.now.resize(book.now.size() - Vm::PIECE);   // the file stops short
    s = ask(book, 7);
    CHECK(s.said == Vm::Shown::Damaged && notFound(s));
    book.now = book.good;

    /* No memory, from none at all to one byte too few. */
    for (size_t room : {size_t(0), size_t(511), size_t(512), size_t(1471)}) {
        book.lent.room = room;
        s = ask(book, 7);
        CHECK(s.said == Vm::Shown::NoMemory && notFound(s));
    }
    book.lent.room = 1472;                          // one piece and one strip are enough
    CHECK(whole(ask(book, 7)));
    book.lent.room = 1 << 20;

    /* A card so slow that the picture would hold the game up. */
    book.lent.tick = 1500000;
    s = ask(book, 7);
    CHECK(s.said == Vm::Shown::Damaged && notFound(s));
    book.lent.tick = 1;

    /* A drawing, at two sizes; and no memory in the middle of taking it. */
    book.hold(drawing());
    for (int32_t size : {40, 20}) {
        s = ask(book, 7, size, size);
        CHECK(s.said == Vm::Shown::Whole);
        for (int32_t y = 0; y < size; ++y)
            for (int32_t x = 0; x < size; ++x)
                CHECK(s.panel.at(X + x, Y + y) == (x >= size / 4 && x < size * 3 / 4 && y >= size / 4 && y < size * 3 / 4 ? 0xF800 : 0xFFFF));
    }
    for (size_t room = 512; room < 1100; room += 20) {
        book.lent.room = room;
        s = ask(book, 7, 40, 40);
        CHECK(s.said == Vm::Shown::Whole || (s.said == Vm::Shown::NoMemory && notFound(s, 40, 40)));
    }
    book.lent.room = 1 << 20;

    /* Made to do harm: its sums are right and what it says is not. */
    const Bytes flatOne = packed(), drawnOne = drawing();
    book.trust = true;
    srand(1);
    int came = 0;
    for (int n = 0; n < 8000; ++n) {
        const bool flat = n % 3 == 0;
        book.hold(flat ? flatOne : drawnOne);
        const size_t end = Vm::PIECE + (flat ? 1200 : 60);
        for (int k = rand() % 20; k >= 0; --k) book.now[Vm::PIECE + 5 + static_cast<size_t>(rand()) % (end - Vm::PIECE - 5)] = static_cast<uint8_t>(rand());
        if (n % 5) for (int k = 5; k < 16; ++k) book.now[Vm::PIECE + static_cast<size_t>(k)] = book.good[Vm::PIECE + static_cast<size_t>(k)];
        if (n % 7) { const uint32_t bytes = static_cast<uint32_t>(rand() % 2000); memcpy(&book.now[Vm::PIECE + 16], &bytes, 4); }
        const int32_t w = flat ? W : 40, h = flat ? H : 40;
        s = ask(book, 7, w, h);
        came += s.said == Vm::Shown::Whole;
        if (s.said != Vm::Shown::Whole) CHECK(notFound(s, w, h));
    }
    std::printf("made-up pictures: %d of 8000 were pictures all the same\n", came);
}

/* The words are whole or not there, the sign is inside, at every size. */
static void theFrame() {
    int withWords = 0;
    for (int32_t w = 1; w <= 200; w += w < 40 ? 1 : 7)
        for (int32_t h = 1; h <= 160; h += h < 40 ? 1 : 5) {
            PanelPixels p(210, 170, BESIDE);
            NoPicture::draw(p, 5, 5, w, h, WORDS, 16, 0, COLOURS);
            CHECK(p.outside == 0);
            bool words = false, right = true;
            for (int y = 0; y < 170; ++y)
                for (int x = 0; x < 210; ++x) {
                    const bool in = x >= 5 && y >= 5 && x < 5 + w && y < 5 + h;
                    if (in == (p.at(x, y) == BESIDE)) right = false;
                    words |= p.at(x, y) == COLOURS.words;
                    /* The outline is whole: nothing in the place reaches it. */
                    if (in && w > 2 && h > 2 && (x == 5 || y == 5 || x == 4 + w || y == 4 + h) && p.at(x, y) != COLOURS.edge) right = false;
                }
            CHECK(right);
            withWords += words;
            /* One word of it alone is wider than this. */
            if (w < 7 * 6 + 2 * NoPicture::AIR || h < 40) CHECK(!words);
            if (w >= 120 && h >= 60) CHECK(words);
        }
    CHECK(withWords > 50);
}

/* ---- shapes ---- */

struct Rows {
    PanelPixels& p;
    int runs = 0;
    void run(int x, int y, int w, int h, uint16_t c) { ++runs; CHECK(w > 0 && h > 0); p.fillRect(x, y, w, h, c); }
};
static PanelPixels list(const std::vector<Vm::Shape>& l, int* runs = nullptr) {
    PanelPixels p(100, 80, 0);
    Rows rows{p};
    size_t i = 0;
    Vm::drawShapes(100, 80, rows, [&](Vm::Shape& s) { if (i == l.size()) return false; s = l[i++]; return true; });
    CHECK(p.outside == 0);
    if (runs) *runs = rows.runs;
    return p;
}
static int lit(const PanelPixels& p) {
    int n = 0;
    for (int y = 0; y < 80; ++y) for (int x = 0; x < 100; ++x) n += p.at(x, y) != 0;
    return n;
}

static void shapes() {
    CHECK(lit(list({{10, 10, 5, 4, 1, Vm::SHAPE_RECT}})) == 20);
    CHECK(lit(list({{-5, -5, 10, 10, 1, Vm::SHAPE_RECT}})) == 25);
    CHECK(lit(list({{10, 10, 5, 4, 1, Vm::SHAPE_FRAME}})) == 14);
    CHECK(lit(list({{10, 10, 5, 5, 0, Vm::SHAPE_CLIP}, {0, 0, 99, 79, 1, Vm::SHAPE_RECT}})) == 25);
    CHECK(lit(list({{-9, -9, 300, 300, 0, Vm::SHAPE_CLIP}, {-50, -50, 300, 300, 1, Vm::SHAPE_RECT}})) == 8000);   // the area is the most
    CHECK(lit(list({{10, 10, 19, 10, 1, Vm::SHAPE_LINE}})) == 10 && lit(list({{19, 19, 10, 10, 1, Vm::SHAPE_LINE}})) == 10);
    CHECK(lit(list({{10, 10, 10, 19, 1, Vm::SHAPE_WIDE}})) == 20 && lit(list({{10, 10, 10, 19, 1, Vm::SHAPE_WIDE_DOWN}})) == 22);
    const PanelPixels disc = list({{50, 40, 10, 0, 1, Vm::SHAPE_DISC}}), ring = list({{50, 40, 10, 8, 1, Vm::SHAPE_RING}});
    CHECK(disc.at(50, 40) && disc.at(40, 40) && disc.at(60, 40) && disc.at(50, 30) && !disc.at(41, 31));
    CHECK(!ring.at(50, 40) && !ring.at(50, 33) && ring.at(40, 40) && ring.at(50, 50));
    const PanelPixels three = list({{10, 10, 30, 10, 1, Vm::SHAPE_TRIANGLE}, {10, 30, 0, 0, 0, 0}});
    CHECK(three.at(10, 10) && three.at(30, 10) && three.at(10, 30) && !three.at(30, 30));
    CHECK(lit(list({{10, 10, 30, 10, 1, Vm::SHAPE_TRIANGLE}})) == 0);       // its third corner is not there
    CHECK(lit(list({{10, 10, 30, 10, 1, Vm::SHAPE_KINDS}, {0, 0, 9, 9, 1, 65535}})) == 0);
    CHECK(lit(list({{10, 10, -5, -3, 1, Vm::SHAPE_RECT}, {10, 10, -5, -3, 1, Vm::SHAPE_FRAME}, {10, 10, -5, 0, 1, Vm::SHAPE_DISC}})) == 0);

    /* A list made to hold the console up spends what it may, and no more. */
    int runs = 0;
    for (uint16_t kind = 0; kind < Vm::SHAPE_KINDS; ++kind) {
        list(std::vector<Vm::Shape>(4096, Vm::Shape{0, 0, 100, 80, 1, kind}), &runs);
        CHECK(runs <= 4 * 100 * 80 / 16);
        list(std::vector<Vm::Shape>(4096, Vm::Shape{-32768, -32768, 32767, 32767, 1, kind}), &runs);
        CHECK(runs <= 4 * 100 * 80 / 16);
    }
    /* And where nothing of it is on the panel: a step of a line, a row of a disc
     * and a row of a triangle are spent as well, and it stops there. */
    for (int off : {-32768, 200}) {
        PanelPixels p(100, 80, 0);
        Rows rows{p};
        const auto spent = [&](auto draw) { Vm::Pen<Rows> pen{rows, 0, 0, 100, 80, 50}; draw(pen); return pen.left_; };
        for (int lean : {0, 9, 20000})
            for (int thick : {1, 2}) {
                CHECK(spent([&](auto& pen) { pen.stroke(-32768, off, 32767, off + lean, thick, thick, 1); }) >= -2);
                CHECK(spent([&](auto& pen) { pen.stroke(off, -32768, off + lean, 32767, thick, thick, 1); }) >= -2);
            }
        CHECK(spent([&](auto& pen) { pen.disc(off, off, 32767, 32766, 1); }) >= -60);
        CHECK(spent([&](auto& pen) { pen.triangle(200, -32768, 300, 0, 200, 32767, 1); }) >= -2);
        CHECK(rows.runs == 0 || off < 0);
        CHECK(p.outside == 0);
    }
    srand(9);
    for (int n = 0; n < 4000; ++n) {
        std::vector<Vm::Shape> l(static_cast<size_t>(1 + rand() % 30));
        for (auto& s : l) {
            const auto any = [&] { return static_cast<int16_t>(n % 2 ? rand() : rand() % 140 - 20); };
            s = {any(), any(), any(), any(), 1, static_cast<uint16_t>(rand() % 10)};
        }
        list(l);
    }
}

int main() {
    pictures();
    theFrame();
    shapes();
    std::printf("card_picture_test: %d checks, %d failures\n", checks, failures);
    return failures ? 1 : 0;
}
