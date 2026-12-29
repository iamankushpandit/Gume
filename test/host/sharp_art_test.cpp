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
// short, too long, and with each byte of a small one changed in turn.
//
//   g++ -std=c++17 -O1 -g -Wall -Wextra -fsanitize=address,undefined -Ihost/src -Isrc -Iinclude test/host/sharp_art_test.cpp host/src/HostFlagArt.cpp host/src/HostFlagFile.cpp host/src/HostStateMapArt.cpp src/games/CountryDataTable.cpp src/games/StateData.cpp -o sharp_art_test && ./sharp_art_test

#include <cstdio>
#include <cstring>
#include <set>
#include <string>
#include <vector>

#include "HostFlagArt.h"
#include "HostInflate.h"
#include "HostPictureArt.h"
#include "games/CountryData.h"
#include "games/StateData.h"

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

static std::set<uint32_t> colours(const std::vector<uint32_t>& px) { return {px.begin(), px.end()}; }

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
    check(colours(large).size() >= 2, what + " is more than one colour");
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

int main() {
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
        for (size_t at = 0; at < hurt.size(); ++at) {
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
