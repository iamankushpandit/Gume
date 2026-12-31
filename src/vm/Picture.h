// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#pragma once

#include <cstring>

#include "vm/Pages.h"
#include "vm/Vm.h"

/* A picture of a game's, shown by the console straight from the game's file:
 * the game says which and where, and not a byte of it goes through the game's
 * window or its memory. Two forms, one head:
 *
 *   packed   up to 128 colours; a byte under 128 is one pixel of that
 *            colour, one of 128 and more is that many less 127 of the last
 *   drawing  the edges of filled shapes from the top down, at any size
 *
 * Both are read once, in order, and go to the panel row by row. One that
 * turns out damaged may have sent rows by then, so whoever asked paints over
 * the whole place (wasm/NoPicture.h). Whatever the file holds, nothing is
 * written outside what is taken here, and it comes to an end. */

namespace Vm {

/* What the game is told, as wasm/braino.h has it. */
enum class Shown : int8_t { Whole = 1, NoSuch = 0, Damaged = -1, NoMemory = -2 };

/* The pictures of the game that is open. read() gives bytes already held to
 * their sums, or answers false. */
struct Album : PieceSource {
    /* Where in the file the one of this size is, or else the drawing; 0 = none,
     * LOST = the list itself could not be read. */
    static constexpr uint32_t LOST = 0xFFFFFFFFu;
    virtual uint32_t find(int32_t number, int32_t w, int32_t h) = 0;
    virtual Env& env() = 0;
};

enum PictureForm : uint8_t { PICTURE_PACKED = 1, PICTURE_DRAWING = 2 };

struct PictureHead {
    static constexpr uint32_t MAGIC = 0x43495042;   // BPIC
    uint32_t magic;
    uint8_t form, colours;     // colours less one, of a packed one
    uint16_t w, h;             // pixels, or a drawing's own units
    uint16_t runs, layers;     // a drawing's: the most at once, and in one row
    uint16_t spare;
    uint32_t bytes;            // after this head and the colours
    uint32_t unused;           // 0: the file has a sum for every piece
};
static_assert(sizeof(PictureHead) == 24, "as the packer writes it");

/* Where pixels go: runs of them, row after row from the picture's top left. */
struct PictureSink {
    virtual ~PictureSink() = default;
    virtual void push(const uint16_t* p, uint32_t n) = 0;
};

class PictureShow {
public:
    static constexpr int32_t MOST_W = 480, MOST_H = 480;
    static constexpr uint32_t LONGEST_US = 2000000;   // reading and working out, all of it

    /* Number `number` at w by h: a packed one of exactly that size, or a
     * drawing made that size on `ground`. */
    Shown show(Album& from, int32_t number, PictureSink& to, int32_t w, int32_t h, uint16_t ground) {
        if (w <= 0 || h <= 0 || w > MOST_W || h > MOST_H) return Shown::NoSuch;
        const uint32_t at = from.find(number, w, h);
        if (!at) return Shown::NoSuch;
        if (at == Album::LOST) return Shown::Damaged;
        from_ = &from;
        env_ = &from.env();
        to_ = &to;
        blocks_ = 0;
        noMemory_ = over_ = false;
        began_ = env_->micros();
        const bool whole = one(at, w, h, ground);
        for (uint8_t i = blocks_; i--;) env_->give(block_[i]);
        return whole ? Shown::Whole : noMemory_ ? Shown::NoMemory : Shown::Damaged;
    }

private:
    static constexpr uint32_t STRIP = 480;     // pixels made up before they are sent

    template <typename T>
    T* take(uint32_t n) {
        void* p = blocks_ < sizeof(block_) / sizeof(block_[0]) ? env_->take(n * sizeof(T)) : nullptr;
        if (p) block_[blocks_++] = p;
        else noMemory_ = true;
        return static_cast<T*>(p);
    }
    bool late() const { return env_->micros() - began_ > LONGEST_US; }

    /* ---- the file, a few pieces at a time ---- */
    bool more() {
        if (!left_ || late() || !env_->keepGoing()) { left_ = 0; return false; }
        const uint32_t n = left_ < room_ ? left_ : room_;
        if (!from_->read(at_, buf_, (n + PIECE - 1) / PIECE * PIECE)) { left_ = 0; return false; }
        at_ += n;
        left_ -= n;
        next_ = buf_;
        end_ = buf_ + n;
        return true;
    }
    uint8_t byte() {
        if (next_ == end_ && !more()) { over_ = true; return 0; }
        return *next_++;
    }
    uint16_t word() { const uint8_t a = byte(); return static_cast<uint16_t>(a | byte() << 8); }

    bool one(uint32_t at, int32_t w, int32_t h, uint16_t ground) {
        /* Large reads are quicker; one piece is enough. */
        for (room_ = 4096; !(buf_ = take<uint8_t>(room_)) && room_ > PIECE;) room_ = PIECE;
        if (!buf_) return false;
        noMemory_ = false;
        at_ = at;
        left_ = PIECE;             // the head, before its length is known
        if (!more()) return false;
        PictureHead head;
        memcpy(&head, buf_, sizeof(head));
        const bool packed = head.form == PICTURE_PACKED;
        if (head.magic != PictureHead::MAGIC || (!packed && head.form != PICTURE_DRAWING) || !head.w || !head.h || head.bytes > 0x1000000) return false;
        if (packed && (head.w != w || head.h != h || head.colours > 127)) return false;
        uint16_t colours[128] = {};
        uint32_t begins = sizeof(head);
        if (packed) {
            const uint32_t n = (head.colours + 1u) * 2;   // with the head, inside the first piece
            memcpy(colours, buf_ + begins, n);
            begins += n;
        }
        const uint32_t all = begins + head.bytes;
        next_ = buf_ + begins;
        end_ = buf_ + (all < PIECE ? all : PIECE);
        left_ = all < PIECE ? 0 : all - PIECE;
        const uint32_t pixels = static_cast<uint32_t>(w) * static_cast<uint32_t>(h);
        if (packed) return unpack(colours, pixels) == pixels;
        return drawingBegin(head, w) && drawn(head, w, h, ground) == pixels && !over_;
    }

    uint32_t unpack(const uint16_t* colours, uint32_t pixels) {
        uint16_t* const strip = take<uint16_t>(STRIP);
        if (!strip) return 0;
        uint32_t sent = 0, n = 0;
        uint16_t c = colours[0];
        while (sent < pixels) {
            if (next_ == end_ && !more()) break;
            const uint8_t b = *next_++;
            uint32_t many = 1;
            if (b < 128) c = colours[b];
            else many = b - 127u;
            if (many > pixels - sent - n) many = pixels - sent - n;
            while (many) {
                const uint32_t k = many < STRIP - n ? many : STRIP - n;
                for (uint16_t *p = strip + n, *e = p + k; p != e;) *p++ = c;
                n += k;
                many -= k;
                if (n == STRIP) { to_->push(strip, n); sent += n; n = 0; }
            }
            if (sent + n == pixels) { to_->push(strip, n); sent += n; }
        }
        return sent;
    }

    /* ---- a drawing ---- */

    /* A run: a line that only goes down, a piece of it at a time. */
    struct Run {
        int32_t x, slope;      // at the sample line being drawn, and a line further: 1/65536 of a pixel
        uint16_t endX, endY;   // where its piece ends, in the drawing's units
        uint16_t layer;        // its place in layer_
        uint8_t down;
        bool used;
    };
    struct Layer {
        uint16_t z, runs;
        uint8_t r, g, b, alpha;
        uint16_t first;        // its crossings in this row
        bool evenodd;
    };
    static constexpr uint32_t ACROSS = 16, DOWN = 4;   // samples of a pixel
    static constexpr uint16_t NONE = 0xFFFF;

    bool drawingBegin(const PictureHead& head, int32_t w) {
        runRoom_ = head.runs;
        layerRoom_ = head.layers + 2u;
        if (!runRoom_ || runRoom_ > 4000 || layerRoom_ > 2000) return false;
        run_ = take<Run>(runRoom_);
        heap_ = take<uint16_t>(runRoom_);
        layer_ = take<Layer>(layerRoom_);
        cross_ = take<Cross>(runRoom_ * DOWN);
        sort_ = take<int32_t>(runRoom_);
        sum16_ = take<int16_t>(static_cast<uint32_t>(w) + 2);
        row_ = take<uint32_t>(static_cast<uint32_t>(w));
        if (!run_ || !heap_ || !layer_ || !cross_ || !sort_ || !sum16_ || !row_) return false;
        memset(static_cast<void*>(run_), 0, sizeof(Run) * runRoom_);
        memset(sum16_, 0, sizeof(int16_t) * (static_cast<uint32_t>(w) + 2));
        layers_ = 0;
        heaped_ = 0;
        crosses_ = 0;
        return true;
    }
    struct Cross { int16_t x; uint16_t next; uint8_t sub, down; };   // x in sixteenths of a pixel

    static bool sooner(const Run* r, uint16_t a, uint16_t b) { return r[a].endY != r[b].endY ? r[a].endY < r[b].endY : a < b; }
    void heapPut(uint16_t s) {
        uint16_t i = heaped_++;
        while (i && sooner(run_, s, heap_[(i - 1) / 2])) { heap_[i] = heap_[(i - 1) / 2]; i = static_cast<uint16_t>((i - 1) / 2); }
        heap_[i] = s;
    }
    /* The top one ends further down now, or is gone. */
    void heapSink(uint16_t s) {
        uint16_t i = 0;
        for (;;) {
            uint32_t k = i * 2u + 1;
            if (k >= heaped_) break;
            if (k + 1 < heaped_ && sooner(run_, heap_[k + 1], heap_[k])) ++k;
            if (!sooner(run_, heap_[k], s)) break;
            heap_[i] = heap_[k];
            i = static_cast<uint16_t>(k);
        }
        heap_[i] = s;
    }

    /* A run's next piece. False: it has ended. */
    bool pull(Run& r, const PictureHead& head, int32_t w, int32_t h) {
        for (;;) {
            uint32_t dy = byte();
            if (dy == 255 || over_) return false;
            if (dy == 254) dy = word();
            int32_t dx = static_cast<int8_t>(byte());
            if (dx == -128) dx = static_cast<int16_t>(word());
            const int32_t x0 = r.endX, y0 = r.endY, x1 = x0 + dx;
            const uint32_t y1 = static_cast<uint32_t>(y0) + dy;
            if (x1 < 0 || x1 > head.w || y1 > head.h) { over_ = true; return false; }
            r.endX = static_cast<uint16_t>(x1);
            r.endY = static_cast<uint16_t>(y1);
            if (!dy) continue;
            /* Its place at the first sample line it reaches. */
            const int64_t wide = (static_cast<int64_t>(w) << 16) / head.w;
            r.slope = static_cast<int32_t>(static_cast<int64_t>(dx) * wide / static_cast<int32_t>(dy) * head.h / (h * static_cast<int32_t>(DOWN)));
            const int32_t first = lineAt(static_cast<uint32_t>(y0), head, h);
            /* From the line's start to that sample, in 1/256 of a line. */
            const int64_t past = ((static_cast<int64_t>(first) * 2 + 1) << 7) - ((static_cast<int64_t>(y0) * h * DOWN) << 8) / head.h;
            r.x = static_cast<int32_t>(static_cast<int64_t>(x0) * wide + ((static_cast<int64_t>(r.slope) * past) >> 8));
            r.x += r.slope * (line_ - first);
            return true;
        }
    }
    /* The first sample line at or under a height; lines lie at the middle of
     * a quarter of a pixel. */
    static int32_t lineAt(uint32_t y, const PictureHead& head, int32_t h) {
        return static_cast<int32_t>((static_cast<uint64_t>(y) * static_cast<uint32_t>(h) * DOWN * 2 + head.h) / (2u * head.h));
    }

    uint32_t drawn(const PictureHead& head, int32_t w, int32_t h, uint32_t ground) {
        struct Told { uint32_t y; uint16_t x, z; uint8_t how, r, g, b, alpha; } next{0, 0, 0, 0, 0, 0, 0, 0};
        const auto tell = [&] {
            next.how = byte();
            if (over_ || next.how & 0x80) { next.how = 0x80; return; }
            next.y += word();
            next.x = word();
            if (next.how & 2) { next.z = word(); next.r = byte(); next.g = byte(); next.b = byte(); next.alpha = byte(); }
            if (over_ || next.y > head.h || next.x > head.w) { over_ = true; next.how = 0x80; }
        };
        uint16_t* out = reinterpret_cast<uint16_t*>(row_);
        const uint32_t paper = (ground >> 11 & 31) * 255 / 31 << 16 | (ground >> 5 & 63) * 255 / 63 << 8 | (ground & 31) * 255 / 31;
        uint16_t lowest = 0;       // no free place under it
        line_ = 0;
        tell();
        for (int32_t y = 0; y < h; ++y) {
            for (int32_t i = 0; i < w; ++i) row_[i] = paper;
            crosses_ = 0;
            for (uint32_t sub = 0; sub < DOWN; ++sub, ++line_) {
                /* All that happens above this line, in the file's order. */
                for (;;) {
                    const bool begins = !(next.how & 0x80) && (!heaped_ || next.y <= run_[heap_[0]].endY);
                    if (begins) {
                        if (lineAt(next.y, head, h) > line_) break;
                        uint16_t s = lowest;
                        while (s < runRoom_ && run_[s].used) ++s;
                        const uint16_t l = layerOf(next.z);
                        if (s == runRoom_ || l == NONE) { over_ = true; return static_cast<uint32_t>(y) * static_cast<uint32_t>(w); }
                        lowest = static_cast<uint16_t>(s + 1);
                        Layer& in = layer_[l];
                        in.evenodd = (next.how & 4) != 0;
                        in.r = next.r; in.g = next.g; in.b = next.b; in.alpha = next.alpha;
                        ++in.runs;
                        Run& r = run_[s];
                        r.used = true;
                        r.layer = l;
                        r.down = next.how & 1;
                        r.endX = next.x;
                        r.endY = static_cast<uint16_t>(next.y);
                        tell();
                        if (pull(r, head, w, h)) heapPut(s);
                        else end(s, lowest);
                    } else {
                        if (!heaped_ || lineAt(run_[heap_[0]].endY, head, h) > line_) break;
                        const uint16_t s = heap_[0];
                        if (pull(run_[s], head, w, h)) {
                            heapSink(s);
                        } else {
                            const uint16_t last = heap_[--heaped_];
                            if (heaped_) heapSink(last);
                            end(s, lowest);
                        }
                    }
                    if (over_) return static_cast<uint32_t>(y) * static_cast<uint32_t>(w);
                }
                for (uint16_t i = 0; i < heaped_; ++i) {
                    Run& r = run_[heap_[i]];
                    int32_t x = r.x >> 12;
                    x = x < 0 ? 0 : x > w * static_cast<int32_t>(ACROSS) ? w * static_cast<int32_t>(ACROSS) : x;
                    Layer& l = layer_[r.layer];
                    cross_[crosses_] = {static_cast<int16_t>(x), l.first, static_cast<uint8_t>(sub), r.down};
                    l.first = static_cast<uint16_t>(crosses_++);
                    r.x += r.slope;
                }
            }
            paint(w);
            for (int32_t i = 0; i < w; ++i) {
                const uint32_t c = row_[i];
                out[i] = static_cast<uint16_t>((c >> 8 & 0xF800) | (c >> 5 & 0x07E0) | (c >> 3 & 0x1F));
            }
            to_->push(out, static_cast<uint32_t>(w));
            if ((y & 15) == 15 && !env_->keepGoing()) return 0;
            if (late()) return 0;
        }
        return static_cast<uint32_t>(w) * static_cast<uint32_t>(h);
    }

    void end(uint16_t s, uint16_t& lowest) {
        run_[s].used = false;
        --layer_[run_[s].layer].runs;
        if (s < lowest) lowest = s;
    }
    /* A layer's place, a new one if it is not there. Places are never moved,
     * because runs point at them; paint() looks for the order. */
    uint16_t layerOf(uint16_t z) {
        uint16_t empty = NONE;
        for (uint16_t at = 0; at < layers_; ++at) {
            if (layer_[at].z == z) return at;
            if (layer_[at].z == NONE && empty == NONE) empty = at;
        }
        if (empty == NONE) {
            if (layers_ == layerRoom_) return NONE;
            empty = layers_++;
        }
        layer_[empty] = {z, 0, 0, 0, 0, 0, NONE, false};
        return empty;
    }

    void paint(int32_t w) {
        for (int32_t below = -1;;) {
            uint16_t at = NONE;
            for (uint16_t i = 0; i < layers_; ++i)
                if (layer_[i].z != NONE && static_cast<int32_t>(layer_[i].z) > below && (at == NONE || layer_[i].z < layer_[at].z)) at = i;
            if (at == NONE) return;
            Layer& l = layer_[at];
            below = l.z;
            if (l.first != NONE) fill(l, w);
            l.first = NONE;
            if (!l.runs) l.z = NONE;
        }
    }

    void fill(const Layer& l, int32_t w) {
        int32_t left = w, right = -1;
        const auto edge = [&](int32_t x, int32_t sign) {
            const int32_t i = x / static_cast<int32_t>(ACROSS), part = x & (ACROSS - 1);
            sum16_[i] = static_cast<int16_t>(sum16_[i] + sign * (static_cast<int32_t>(ACROSS) - part));
            sum16_[i + 1] = static_cast<int16_t>(sum16_[i + 1] + sign * part);
            if (i < left) left = i;
            if (i > right) right = i;
        };
        uint16_t c = l.first;      // the last sample line's come first
        while (c != NONE) {
            const uint8_t sub = cross_[c].sub;
            uint32_t n = 0;
            for (; c != NONE && cross_[c].sub == sub; c = cross_[c].next) {
                const int32_t v = cross_[c].x * 2 + cross_[c].down;
                uint32_t k = n++;
                for (; k && sort_[k - 1] > v; --k) sort_[k] = sort_[k - 1];
                sort_[k] = v;
            }
            int32_t wind = 0;
            for (uint32_t k = 0; k < n; ++k) {
                const int32_t was = wind;
                wind = l.evenodd ? !wind : wind + (sort_[k] & 1 ? 1 : -1);
                if (!was && wind) edge(sort_[k] >> 1, 1);
                else if (was && !wind) edge(sort_[k] >> 1, -1);
            }
            if (wind) edge(w * static_cast<int32_t>(ACROSS), -1);
        }
        const uint32_t ink = static_cast<uint32_t>(l.r) << 16 | static_cast<uint32_t>(l.g) << 8 | l.b;
        int32_t cover = 0;
        for (int32_t i = left; i <= right + 1 && i <= w + 1; ++i) {
            cover += sum16_[i];
            sum16_[i] = 0;
            if (cover <= 0 || i >= w) continue;
            if (cover >= static_cast<int32_t>(ACROSS * DOWN) && l.alpha == 255) { row_[i] = ink; continue; }
            const uint32_t a = static_cast<uint32_t>(cover) * (l.alpha + 1u) / (ACROSS * DOWN), b = 256 - a, under = row_[i];
            row_[i] = (((ink & 0xFF00FF) * a + (under & 0xFF00FF) * b) >> 8 & 0xFF00FF) | (((ink & 0x00FF00) * a + (under & 0x00FF00) * b) >> 8 & 0x00FF00);
        }
    }

    Album* from_ = nullptr;
    Env* env_ = nullptr;
    PictureSink* to_ = nullptr;
    void* block_[12];
    uint8_t blocks_ = 0;
    uint32_t room_ = 0, began_ = 0;
    bool noMemory_ = false, over_ = false;
    uint8_t* buf_ = nullptr;
    const uint8_t* next_ = nullptr;
    const uint8_t* end_ = nullptr;
    uint32_t at_ = 0, left_ = 0;
    Run* run_ = nullptr;
    uint16_t* heap_ = nullptr;
    Layer* layer_ = nullptr;
    Cross* cross_ = nullptr;
    int32_t* sort_ = nullptr;
    int16_t* sum16_ = nullptr;
    uint32_t* row_ = nullptr;
    uint32_t runRoom_ = 0, layerRoom_ = 0, crosses_ = 0;
    uint16_t layers_ = 0, heaped_ = 0;
    int32_t line_ = 0;
};

}  // namespace Vm
