// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

// Every flag and every state's outline a game asks for has its large drawing
// in Linux's and Android's program, and each comes out whole.
//
// The boards draw map-n-flag's small pictures; the larger consoles draw the
// same ones from the originals (host/src/HostFlagArt.h). A country added to
// the games without its flag would quietly be the small one again in the solo
// games and nothing at all in the group games' quiz, so every code the games
// hold is asked for here, unpacked and drawn. The unpacker (HostInflate.h) is
// our own, so it is also handed every damaged stream it could meet: cut
// short, too long, and with each byte of a small one changed in turn. So is
// the file's index. And the outlines are filled a second way, the plain one.
//
//   g++ -std=c++17 -O2 -g -Wall -Wextra -fsanitize=address,undefined -Ihost/src -Ihost/shim -Isrc -Iinclude test/host/sharp_art_test.cpp host/src/HostFlagArt.cpp host/src/HostFlagFile.cpp host/src/HostStateMapArt.cpp src/games/CountryDataTable.cpp src/games/StateData.cpp -o sharp_art_test && ./sharp_art_test

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

#include "HostFlagArt.h"
#include "HostInflate.h"
#include "HostPictureArt.h"
#include "games/CountryData.h"
#include "games/StateData.h"
#include "small_flags.h"

static int failures = 0;

static void check(bool ok, const std::string& what) {
    if (ok) return;
    ++failures;
    std::printf("FAIL %s\n", what.c_str());
}

using HostFlagArt::Kind;

static std::vector<uint32_t> drawn(Kind kind, const char* code, int w, int h, uint32_t ground, uint32_t ink) {
    std::vector<uint32_t> out;
    int next = 0;
    const bool ok = HostFlagArt::draw(kind, code, w, h, ground, ink, [&](int y, const uint32_t* c) {
        if (y == next) out.insert(out.end(), c, c + w);
        ++next;
    });
    if (!ok || next != h) out.clear();
    return out;
}

/* One picture: it fits a box with its shape kept, and every row of it comes. */
static void picture(Kind kind, const char* code) {
    static const char* const NAMES[] = {"the flag of ", "the state flag of ", "the outline of "};
    const std::string what = NAMES[kind] + std::string(code);
    int w = 0, h = 0;
    if (!HostFlagArt::fit(kind, code, 640, 480, w, h)) {
        check(false, what + " is not there");
        return;
    }
    if (kind == HostFlagArt::STATE_MAP) {
        check(w <= 640 && h <= 480 && (w == 640 || h == 480), what + " fills its box one way");
    } else {
        check(w == 640 && h == 480, what + " is 4:3");
    }
    const auto large = drawn(kind, code, w, h, 0x102030, 0x2484CC);
    check(large.size() == static_cast<size_t>(w) * h, what + " unpacks to its size");
    check(std::any_of(large.begin(), large.end(), [&](uint32_t c) { return c != large.front(); }), what + " is more than one colour");
    if (kind == HostFlagArt::STATE_MAP) {
        /* It touches all four sides of its box, as the small one does. */
        bool top = false, foot = false, left = false, right = false;
        for (int x = 0; x < w; ++x) {
            top = top || large[x] != 0x102030;
            foot = foot || large[static_cast<size_t>(h - 1) * w + x] != 0x102030;
        }
        for (int y = 0; y < h; ++y) {
            left = left || large[static_cast<size_t>(y) * w] != 0x102030;
            right = right || large[static_cast<size_t>(y) * w + w - 1] != 0x102030;
        }
        check(top && foot && left && right, what + " reaches every side of its box");
    }
}

/* No two flags are under each other's codes, and none is there twice: of
 * every two, the large ones must fit map-n-flag's small ones better by their
 * own names than the other way round. The small ones were read from the
 * library by its names (test/host/small_flags.h), so a slip in making the
 * large ones is not in both. Two at a time, because some shades differ: the
 * large drawings are newer. Three have no small one like them and are held to
 * their own colours: Honduras, navy blue again since January 2026 and
 * turquoise there, and the two of HostFlagArt::newer(). */
static void swapped() {
    constexpr int CELLS = SMALL_ACROSS * SMALL_DOWN;
    auto small = [](const SmallFlag& f, int i) {
        return static_cast<uint32_t>(std::stoul(std::string(f.colours + i * 6, 6), nullptr, 16));
    };
    auto apart = [&](const std::vector<uint32_t>& large, const SmallFlag& f) {
        long sum = 0;
        for (int i = 0; i < CELLS; ++i) {
            const uint32_t a = large[static_cast<size_t>(i)], b = small(f, i);
            for (int sh = 0; sh <= 16; sh += 8) {
                const int d = static_cast<int>(a >> sh & 255u) - static_cast<int>(b >> sh & 255u);
                sum += d * d;
            }
        }
        return sum;
    };
    struct Held {
        const SmallFlag* own;
        std::vector<uint32_t> large;
        long mine;
    };
    std::vector<Held> held;
    for (const SmallFlag& own : SMALL_FLAGS) {
        const Kind kind = static_cast<Kind>(own.kind);
        const std::string name = std::string(own.kind == 0 ? "the flag of " : "the state flag of ") + own.code;
        const auto large = drawn(kind, own.code, SMALL_ACROSS, SMALL_DOWN, 0xFFFFFF, 0);
        if (large.size() != CELLS) {
            check(false, name + " cannot be compared");
            continue;
        }
        const long mine = apart(large, own);
        if (HostFlagArt::newer(kind, own.code)) {
            check(mine > 100L * CELLS * 3, name + " is map-n-flag's again: take it out of HostFlagArt::newer()");
            continue;
        }
        if (own.kind == 0 && std::string(own.code) == "HN") continue;
        for (const Held& other : held) {
            if (other.own->kind != own.kind) continue;
            const long kept = mine + other.mine, turned = apart(large, *other.own) + apart(other.large, own);
            check(kept < turned, name + " and that of " + other.own->code + " are the wrong way round: " +
                                     std::to_string(kept) + " as they are, " + std::to_string(turned) + " turned");
        }
        held.push_back({&own, large, mine});
    }
    check(held.size() == sizeof SMALL_FLAGS / sizeof SMALL_FLAGS[0] - 3, "every flag but three is compared");

    auto near = [](uint32_t got, uint32_t want) {        // 64 colours a flag, so not to the last bit
        for (int sh = 0; sh <= 16; sh += 8) {
            if (std::abs(static_cast<int>(got >> sh & 255u) - static_cast<int>(want >> sh & 255u)) > 4) return false;
        }
        return true;
    };
    const auto hn = drawn(HostFlagArt::COUNTRY_FLAG, "HN", 40, 30, 0, 0);
    check(hn.size() == 1200 && near(hn[1 * 40 + 1], 0x0D3B99) && near(hn[15 * 40 + 1], 0xFFFFFF) &&
              near(hn[28 * 40 + 1], 0x0D3B99), "Honduras is navy blue, white and navy blue");
    const auto mn = drawn(HostFlagArt::STATE_FLAG, "MN", 40, 30, 0, 0);
    check(mn.size() == 1200 && near(mn[15 * 40 + 1], 0x002D5D) &&
              near(mn[15 * 40 + 38], 0x52C9E8) && near(mn[15 * 40 + 8], 0xFFFFFF),
          "Minnesota is a white star on dark blue, and light blue beside it");
    const auto ut = drawn(HostFlagArt::STATE_FLAG, "UT", 40, 30, 0, 0);
    check(ut.size() == 1200 && near(ut[1 * 40 + 1], 0x071D49) &&
              near(ut[15 * 40 + 1], 0xFFFFFF) && near(ut[28 * 40 + 1], 0xAA0200),
          "Utah is blue over white over red");
}

/* Packed with Python's zlib, level 9: `words` below by the fixed codes, and
 * `numbers` by codes of their own. */
static const uint8_t FIXED_CODES[] = {
    0x2B, 0xCE, 0x48, 0x2C, 0x2A, 0x50, 0x48, 0xCB, 0x49, 0x4C, 0x2F, 0x56, 0x28, 0x1E, 0x04, 0x6C,
    0x00};
static const uint8_t OWN_CODES[] = {
    0xBD, 0x8D, 0x41, 0x0A, 0x04, 0x31, 0x08, 0xC0, 0xAC, 0x5A, 0xAD, 0x22, 0x2D, 0x48, 0x3D, 0x15,
    0xFA, 0xFF, 0x67, 0xEE, 0xEC, 0x3C, 0x62, 0x92, 0x73, 0x08, 0x00, 0xB4, 0x86, 0xDC, 0xD5, 0x00,
    0xBB, 0x3A, 0x89, 0x93, 0x42, 0x37, 0x7A, 0x64, 0xEF, 0x4D, 0x09, 0x94, 0x9B, 0x09, 0x37, 0x37,
    0x95, 0xCE, 0x44, 0x88, 0x44, 0xDC, 0x45, 0xCD, 0x1B, 0x8B, 0x35, 0x56, 0x20, 0x6D, 0xDD, 0xF9,
    0x4D, 0x3A, 0x28, 0xB9, 0x90, 0x6B, 0x47, 0x30, 0xED, 0x8C, 0xAD, 0xC1, 0x9F, 0x0F, 0x16, 0x88,
    0x3C, 0x7C, 0x26, 0xB0, 0xCF, 0x2D, 0xB1, 0x65, 0x82, 0xA7, 0x3C, 0x8E, 0xED, 0x38, 0x05, 0xE6,
    0xC0, 0x8C, 0x81, 0x3B, 0x67, 0xF8, 0x10, 0x61, 0x16, 0x19, 0x1E, 0x33, 0x37, 0x8E, 0x48, 0x1C,
    0x13, 0x64, 0xA2, 0xEF, 0xF1, 0x26, 0x0E, 0x53, 0x76, 0xC8, 0x9E, 0xCE, 0x90, 0xD3, 0x07, 0x23,
    0x7E, 0xB6, 0x20, 0x89, 0x55, 0x07, 0x64, 0xD5, 0xB5, 0xBC, 0x56, 0xB0, 0x8E, 0x3D, 0xC6, 0x5D,
    0x54, 0x06, 0x15, 0x74, 0x32, 0xE8, 0x9E, 0xCA, 0x15, 0x66, 0x22, 0x66, 0xB1, 0xB2, 0xCE, 0xA5,
    0xC8, 0x43, 0x51, 0x60, 0x45, 0xEB, 0xC6, 0x9B, 0x2C, 0x28, 0xBB, 0x69, 0xB7, 0x96, 0xC0, 0xA9,
    0x15, 0x42, 0xF4, 0x2E, 0xE8, 0x93, 0xC5, 0x0F};

/* A file of two flags, 4x2, as tools/gen_sharp_art.py lays one out, and what
 * finding a flag in a damaged one may do: refuse, or stay inside the bytes. */
static void damagedFiles() {
    std::vector<uint8_t> file = {'B', 'F', 'L', 'G', 0, 0, 0, 0, 2, 0, 4, 0, 2, 0, 3, 0, 'a', 'b', 'c'};
    const uint8_t pixels[] = {0x01, 0x08, 0x00, 0xF7, 0xFF, 0, 1, 0, 1, 1, 0, 1, 0};   // stored
    const uint8_t two[] = {1, 2, 3, 255, 9, 8, 7, 255};
    const size_t blob = sizeof two + sizeof pixels, first = file.size() + 24;
    for (int i = 0; i < 2; ++i) {
        file.insert(file.end(), {0, 'A', static_cast<uint8_t>('A' + i), 1});
        file.insert(file.end(), {static_cast<uint8_t>(first + i * blob), 0, 0, 0});
        file.insert(file.end(), {sizeof pixels, 0, 0, 0});
    }
    for (int i = 0; i < 2; ++i) {
        file.insert(file.end(), two, two + sizeof two);
        file.insert(file.end(), pixels, pixels + sizeof pixels);
    }
    file[4] = static_cast<uint8_t>(file.size());

    auto look = [](const std::vector<uint8_t>& f, const char* code) {
        HostFlagArt::Flag flag;
        if (!HostFlagArt::find(f.data(), f.size(), HostFlagArt::COUNTRY_FLAG, code, flag)) return false;
        const uint8_t* end = f.data() + f.size();
        check(flag.colours >= f.data() && flag.colours + flag.count * 4 <= end && flag.packed >= f.data() &&
                  flag.packed + flag.size <= end, "a damaged file's flag is inside it");
        check(flag.w >= 1 && flag.h >= 1 && flag.w <= 4096 && flag.h <= 4096, "a damaged file's flag has a size");
        std::vector<uint8_t> out(static_cast<size_t>(flag.w) * flag.h);
        return HostInflate::inflate(flag.packed, flag.size, out.data(), out.size());
    };
    check(look(file, "AA") && look(file, "AB") && !look(file, "AC"), "the small file is whole");
    for (size_t cut = 0; cut < file.size(); ++cut) {
        check(!look({file.begin(), file.begin() + static_cast<long>(cut)}, "AB"),
              "a file cut to " + std::to_string(cut) + " is refused");
    }
    std::vector<uint8_t> hurt = file;
    for (size_t at = 0; at < first; ++at) {
        for (int v = 0; v < 256; ++v) {
            hurt[at] = static_cast<uint8_t>(v);
            look(hurt, "AA");
            look(hurt, "AB");
        }
        hurt[at] = file[at];
    }
}

/* fill(), against asking of each sixteenth of a pixel by itself whether it is
 * inside: every edge to its left turns the answer over. */
static void outlines() {
    using namespace HostPictureArt;
    constexpr int SIZE = 61;
    for (int i = 0; i < STATE_SHAPES_COUNT; ++i) {
        const Shape& s = STATE_SHAPES[i];
        const float k = 70.0f * UNIT / std::max(s.unitsW, s.unitsH), off = -3.3f;   // past all four sides
        const std::vector<float> got = fill(s, k, k, off, off, SIZE, SIZE);
        std::vector<int> want(SIZE * SIZE, 0);
        for (int row = 0; row < SIZE * 4; ++row) {
            std::vector<uint8_t> in(SIZE * 4, 0);
            for (int o = 0, from = 0; o < s.outlines; from = s.ends[o++]) {
                for (int a = from; a < s.ends[o]; ++a) {
                    const int b = a + 1 < s.ends[o] ? a + 1 : from;
                    auto at = [&](int p, int axis) { return (off + s.xy[p * 2 + axis] / float(UNIT) * k) * 4; };
                    const float y0 = at(a, 1), y1 = at(b, 1), y = row + 0.5f;
                    if ((y0 <= y) == (y1 <= y)) continue;
                    const float x = at(a, 0) + (at(b, 0) - at(a, 0)) * ((y - y0) / (y1 - y0));
                    for (int c = 0; c < SIZE * 4; ++c) in[c] ^= c + 0.5f >= x ? 1 : 0;
                }
            }
            for (int c = 0; c < SIZE * 4; ++c) want[row / 4 * SIZE + c / 4] += in[c];
        }
        int differ = 0;
        for (int p = 0; p < SIZE * SIZE; ++p) differ += std::abs(got[p] * 16 - want[p]) > 0.01f ? 1 : 0;
        check(differ == 0, std::string("the outline of ") + STATE_SHAPE_CODES[i * 2] + STATE_SHAPE_CODES[i * 2 + 1] +
                               " is filled where it is inside: " + std::to_string(differ) + " pixels are not");
    }
}

int main() {
    damagedFiles();
    outlines();
    swapped();
    for (uint16_t i = 0; i < COUNTRY_FACT_COUNT; ++i) picture(HostFlagArt::COUNTRY_FLAG, COUNTRY_FACTS[i].iso2);
    for (uint8_t i = 0; i < STATE_COUNT; ++i) {
        picture(HostFlagArt::STATE_FLAG, STATE_FACTS[i].code);
        picture(HostFlagArt::STATE_MAP, STATE_FACTS[i].code);
    }

    int w = 0, h = 0;
    check(!HostFlagArt::fit(HostFlagArt::COUNTRY_FLAG, "ZZ", 100, 100, w, h), "a flag nobody has is refused");
    check(!HostFlagArt::fit(HostFlagArt::COUNTRY_FLAG, nullptr, 100, 100, w, h), "no code is refused");
    check(!HostFlagArt::fit(HostFlagArt::STATE_MAP, "CA", 0, 100, w, h), "no room is refused");

    /* What shows through is the ground it is given: Nepal's flag is not a
     * rectangle, and its top right corner is nothing. */
    for (const uint32_t ground : {0xFFFFFFu, 0x102030u}) {
        const auto nepal = drawn(HostFlagArt::COUNTRY_FLAG, "NP", 200, 150, ground, 0);
        check(nepal.size() == 30000 && nepal[199] == ground, "Nepal's corner is the ground");
    }
    /* Made larger and smaller, a plain colour stays that colour, to the edges. */
    for (const int wide : {40, 159, 640, 1001}) {
        const auto france = drawn(HostFlagArt::COUNTRY_FLAG, "FR", wide, wide * 3 / 4, 0, 0);
        const auto large = drawn(HostFlagArt::COUNTRY_FLAG, "FR", 640, 480, 0, 0);
        check(!france.empty() && france.front() == large.front() && france.back() == large.back() &&
                  france[wide / 2] == 0xFFFFFF, "France keeps its colours " + std::to_string(wide) + " wide");
    }

    /* The picture kept is given for itself alone. */
    const auto one = drawn(HostFlagArt::STATE_MAP, "OH", 90, 96, 0x102030, 0x2484CC);
    check(one == drawn(HostFlagArt::STATE_MAP, "OH", 90, 96, 0x102030, 0x2484CC), "Ohio again is Ohio");
    check(one != drawn(HostFlagArt::STATE_MAP, "OH", 90, 96, 0xFFFFFF, 0x2484CC), "on another ground it is not");
    check(one != drawn(HostFlagArt::STATE_MAP, "OH", 90, 96, 0x102030, 0xFF0000), "nor in another ink");
    check(one != drawn(HostFlagArt::STATE_FLAG, "OH", 90, 96, 0x102030, 0x2484CC), "nor is its flag");

    /* The unpacker. */
    std::vector<uint8_t> words, numbers;
    for (int i = 0; i < 12; ++i) {
        for (const char* p = "sharp flags "; *p; ++p) words.push_back(static_cast<uint8_t>(*p));
    }
    for (int i = 0; i < 600; ++i) numbers.push_back(static_cast<uint8_t>(i * i / 9 % 11 * (1 + i / 200)));
    std::vector<uint8_t> stored = {0x01, 0x58, 0x02, 0xA7, 0xFD};   // 600, and its complement
    stored.insert(stored.end(), numbers.begin(), numbers.end());
    const struct {
        const uint8_t* in;
        size_t size;
        const std::vector<uint8_t>& want;
        const char* name;
    } STREAMS[] = {{FIXED_CODES, sizeof FIXED_CODES, words, "fixed codes"},
                   {OWN_CODES, sizeof OWN_CODES, numbers, "codes of its own"},
                   {stored.data(), stored.size(), numbers, "stored"}};
    for (const auto& s : STREAMS) {
        const std::string name = s.name;
        std::vector<uint8_t> out(s.want.size());
        check(HostInflate::inflate(s.in, s.size, out.data(), out.size()) && out == s.want, name + " unpacks");
        std::vector<uint8_t> small(s.want.size() - 1), big(s.want.size() + 1);
        check(!HostInflate::inflate(s.in, s.size, small.data(), small.size()), name + ": too much is refused");
        check(!HostInflate::inflate(s.in, s.size, big.data(), big.size()), name + ": too little is refused");
        for (size_t cut = 0; cut < s.size; ++cut) {
            const std::vector<uint8_t> part(s.in, s.in + cut);   // so a read past it is caught
            check(!HostInflate::inflate(part.data(), part.size(), out.data(), out.size()),
                  name + " cut to " + std::to_string(cut) + " is refused");
        }
        /* Changed bytes may still unpack, to something else; what is held is
         * that nothing is read or written outside (the sanitizers say). */
        std::vector<uint8_t> hurt(s.in, s.in + s.size);
        const size_t codes = s.in == stored.data() ? 8 : hurt.size();   // then only bytes to copy
        for (size_t at = 0; at < codes; ++at) {
            for (int v = 0; v < 256; ++v) {
                hurt[at] = static_cast<uint8_t>(v);
                HostInflate::inflate(hurt.data(), hurt.size(), out.data(), out.size());
            }
            hurt[at] = s.in[at];
        }
    }

    if (failures == 0) std::printf("sharp_art: %u country flags, %u state flags and outlines, all ok\n",
                                   static_cast<unsigned>(COUNTRY_FACT_COUNT), static_cast<unsigned>(STATE_COUNT));
    return failures == 0 ? 0 : 1;
}
