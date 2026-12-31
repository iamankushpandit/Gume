// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

/* One game of the engine's, played again from a record of every frame by two
 * ways of running it, and what each asked of the console held against the
 * other: a .wasm in wasm3, whole, and a .cart in the paged RISC-V loop, at
 * each window it is told. carts.py builds it, writes the record and reads the
 * answers. The two ways are the card stress firmware's own (src/stress/), so
 * it needs that folder; it says nothing about how long anything takes. */
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

#include "stress/StressCalls.h"
#include "stress/StressPager.h"
#include "stress/StressRv32Fast.h"
#include "stress/StressWasm3.h"

using namespace Stress;

namespace {

struct Seen { int32_t down, x, y, now; };
struct Record {
    int32_t w, h, best;
    uint32_t seed;
    std::vector<Seen> frames;
};

/* The console of rig.c, as far as the engine asks it anything. Everything a
 * call says is folded into `said`, what its pointers lead to and not the
 * pointers, which differ between the two. */
struct Console : HostCalls {
    const Record& r;
    size_t at = 0;
    int32_t best;
    uint32_t seed, said = 2166136261u, calls = 0, outside = 0;
    std::string sounds;
    explicit Console(const Record& rec) : r(rec), best(rec.best), seed(rec.seed) {}
    void mix(uint32_t v) { said = (said ^ v) * 16777619u; }
    int32_t call(uint16_t id, const int32_t* a, uint8_t, Way& way) override {
        ++calls;
        mix(id);
        const char* shape = CALLS[id].shape + 2;
        for (int i = 0; shape[i] != ')'; ++i)
            if (shape[i] == 'i') mix(static_cast<uint32_t>(a[i]));
        switch (id) {
            case Call_screen_w: return r.w;
            case Call_screen_h: return r.h;
            case Call_text: {
                uint8_t s[256];
                if (a[3] < 0 || a[3] > 255 || !way.read(static_cast<uint32_t>(a[2]), s, static_cast<uint32_t>(a[3]))) { ++outside; return 0; }
                for (int32_t i = 0; i < a[3]; ++i) mix(s[i]);
                return 0;
            }
            case Call_touch: {
                const Seen& f = r.frames[at];
                const int32_t t[3] = {f.down, f.x, f.y};
                if (!way.write(static_cast<uint32_t>(a[0]), t, sizeof(t))) ++outside;
                return f.down;
            }
            case Call_random:
                seed = seed * 1664525u + 1013904223u;
                return a[0] < 2 ? 0 : static_cast<int32_t>((seed >> 8) % static_cast<uint32_t>(a[0]));
            case Call_sound: sounds += std::to_string(a[0]) + ","; return 0;
            case Call_score_get: return best;
            case Call_score_best:
                if (a[0] <= best) return 0;
                best = a[0];
                return 1;
            case Call_fill_rect: case Call_button: case Call_fill_circle: case Call_go_home: return 0;
            default:
                std::printf("error=the engine asked for %s, which this does not answer\n", CALLS[id].name);
                std::exit(1);
        }
    }
};

struct Pc : Env {
    std::vector<uint8_t> file;
    uint32_t held = 0;
    void* take(size_t n) override { held += static_cast<uint32_t>(n); return std::calloc(1, n); }
    void give(void* p) override { std::free(p); }
    uint32_t micros() override { return 0; }
    bool keepGoing() override { return true; }
    bool readProgram(uint32_t at, void* dst, uint32_t n) override {
        if (at > file.size() || n > file.size() - at) return false;
        std::memcpy(dst, file.data() + at, n);
        return true;
    }
};
struct FileSource : PageSource {
    const std::vector<uint8_t>& f;
    explicit FileSource(const std::vector<uint8_t>& file) : f(file) {}
    bool read(uint32_t at, uint8_t* dst, uint32_t n) override {
        for (uint32_t i = 0; i < n; ++i) dst[i] = at + i < f.size() ? f[at + i] : 0xFF;
        return true;
    }
};

std::vector<uint8_t> whole(const char* path) {
    std::vector<uint8_t> out;
    FILE* f = std::fopen(path, "rb");
    if (!f) { std::printf("error=no file %s\n", path); std::exit(1); }
    uint8_t b[4096];
    for (size_t n; (n = std::fread(b, 1, sizeof(b), f));) out.insert(out.end(), b, b + n);
    std::fclose(f);
    return out;
}

constexpr uint32_t NOT_USED = 0xA5C3A5C3;

/* Every frame of the record. `folds` gets what had been asked by its end. */
void play(const Record& r, const char* path, uint32_t page, uint32_t window, std::vector<uint32_t>& folds, Console& console) {
    Pc pc;
    pc.file = whole(path);
    const bool cart = page != 0;
    FileSource source(pc.file);
    Pager pager;
    SameStack stack;
    Wasm3Knobs wk;
    Rv32Fast<true> rv;
    Wasm3Way wasm3(stack, wk);
    Way& way = cart ? static_cast<Way&>(rv) : wasm3;
    pc.host = &console;
    FastHead head{};
    char why[128] = "";
    if (cart) {
        PagerKnobs k;
        k.page = page;
        k.window = window;
        k.dataShare = 0;
        k.program = std::max<uint32_t>(page, static_cast<uint32_t>(pc.file.size()));
        const char* bad = nullptr;
        if (!pager.begin(k, source, pc, &bad)) { std::printf("error=%s\n", bad); std::exit(1); }
        pc.pages = &pager;
        std::memcpy(&head, pc.file.data(), sizeof(head));
    }
    Program p;
    p.bytes = static_cast<uint32_t>(pc.file.size());
    if (!way.open(p, pc, why, sizeof(why))) { std::printf("error=open: %s\n", why); std::exit(1); }
    /* What init() left below the end of the stack is not zero; what a frame
     * goes over from here on is seen by a mark. head.reserved[0] is where the
     * stack may begin (carts.py). */
    uint32_t deepest = 0;
    const uint32_t ram = Rv32Fast<true>::RAM;
    auto depth = [&](uint32_t empty) {
        for (uint32_t at = head.reserved[0]; at < head.ram; at += 4) {
            uint32_t v = empty;
            way.read(ram + at, &v, 4);
            if (v != empty) { deepest = std::max(deepest, head.ram - at); break; }
        }
    };
    if (cart) {
        depth(0);
        for (uint32_t at = head.reserved[0]; at < head.ram; at += 4) way.write(ram + at, &NOT_USED, 4);
    }
    const uint32_t opening = pager.counters().misses;
    std::vector<uint32_t> misses;
    uint32_t before = opening;
    uint64_t steps = way.counters().steps;
    uint32_t most = 0;
    for (console.at = 0; console.at < r.frames.size(); ++console.at) {
        if (!way.frame(static_cast<uint32_t>(r.frames[console.at].now), why, sizeof(why))) {
            std::printf("error=frame %zu: %s\n", console.at, why);
            std::exit(1);
        }
        folds.push_back(console.said);
        const uint32_t now = pager.counters().misses;
        misses.push_back(now - before);
        before = now;
        const uint64_t s = way.counters().steps;
        most = std::max(most, static_cast<uint32_t>(s - steps));
        steps = s;
    }
    std::printf("%s said=%08x calls=%u outside=%u best=%d sounds=%s", cart ? "cart" : "wasm", console.said, console.calls,
                console.outside, console.best, console.sounds.c_str());
    if (cart) {
        depth(NOT_USED);
        uint32_t used = 0;   // different pages of the program that a frame ever wanted, by an endless window
        uint64_t all = 0;
        const uint32_t first = misses.empty() ? 0 : misses[0];
        std::vector<uint32_t> rest(misses.begin() + 1, misses.end());
        uint32_t some = 0;
        for (uint32_t m : rest) { all += m; some += m != 0; }
        std::sort(rest.begin(), rest.end());
        const size_t n = rest.size();
        used = pager.counters().thrown ? 0 : pager.counters().misses;
        std::printf(" page=%u window=%u opening=%u first=%u mean=%.4f p99=%u worst=%u with=%.2f frames=%zu steps=%llu moststeps=%u"
                    " deepest=%u ram=%u held=%u pagesused=%u",
                    page, window, opening, first, static_cast<double>(all) / n, rest[n * 99 / 100], rest[n - 1],
                    100.0 * some / n, n + 1, static_cast<unsigned long long>(steps / (n + 1)), most, deepest, head.ram, pc.held, used);
    }
    std::printf("\n");
    way.close();
}

}  // namespace

int main(int argc, char** argv) {
    if (argc < 5) { std::puts("cart_run RECORD GAME.wasm GAME.cart PAGE:WINDOW ..."); return 1; }
    const std::vector<uint8_t> raw = whole(argv[1]);
    Record r{};
    std::memcpy(&r, raw.data(), 16);
    r.frames.resize((raw.size() - 16) / sizeof(Seen));
    std::memcpy(r.frames.data(), raw.data() + 16, r.frames.size() * sizeof(Seen));
    std::vector<uint32_t> want;
    Console first(r);
    play(r, argv[2], 0, 0, want, first);
    for (int i = 4; i < argc; ++i) {
        unsigned page = 0, window = 0;
        if (std::sscanf(argv[i], "%u:%u", &page, &window) != 2) return 1;
        std::vector<uint32_t> got;
        Console c(r);
        play(r, argv[3], page, window, got, c);
        for (size_t f = 0; f < want.size(); ++f)
            if (got[f] != want[f]) { std::printf("error=the two ways differ from frame %zu on\n", f); return 1; }
    }
    return 0;
}
