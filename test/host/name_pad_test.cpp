// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.


// Host-side test of the two pages a console nearby is named on (issue 283):
// where every control stands on every panel, which key a press lands on, and
// how the d-pad's selector goes about the keyboard -- round its edges, with
// every letter and digit in reach, and in how many presses.
//
//   g++ -std=c++17 -Wall -Wextra -Isrc test/host/name_pad_test.cpp -o /tmp/name_pad && /tmp/name_pad

#include <cstdio>
#include <cstring>
#include <queue>
#include <string>
#include <vector>

#include "engine/PeerNames.h"
#include "ui/NamePad.h"

namespace Pad = Ui::NamePad;
using FocusMath::Box;

/* A language for the test: only Fox has a translation. */
namespace Lang {
const char* tr(const char* english) { return std::strcmp(english, "Fox") == 0 ? "Zorro" : english; }
}

static int checks = 0, failures = 0;
#define CHECK(cond, ...)                                \
    do {                                                \
        ++checks;                                       \
        if (!(cond)) {                                  \
            ++failures;                                 \
            std::printf("FAILED line %d: ", __LINE__);  \
            std::printf(__VA_ARGS__);                   \
            std::printf("\n");                          \
        }                                               \
    } while (0)

static const int16_t PANELS[][2] = {{320, 240}, {240, 320}, {480, 320}, {320, 480}, {512, 384},
                                    {384, 512}, {640, 360}, {360, 640}, {640, 480}};

static bool apart(const Pad::Box& a, const Pad::Box& b) {
    return a.x + a.w <= b.x || b.x + b.w <= a.x || a.y + a.h <= b.y || b.y + b.h <= a.y;
}

static void placed(const std::vector<Pad::Box>& all, int16_t w, int16_t h, int16_t top, const char* what) {
    for (size_t i = 0; i < all.size(); ++i) {
        const Pad::Box& b = all[i];
        CHECK(b.w >= 18 && b.h >= 26 && b.x >= 0 && b.y >= top && b.x + b.w <= w && b.y + b.h <= h,
              "%s %zu is off the panel or too small at %dx%d", what, i, w, h);
        for (size_t j = 0; j < i; ++j) {
            CHECK(apart(b, all[j]), "%s %zu lies on %zu at %dx%d", what, i, j, w, h);
        }
    }
}

struct Keys {
    std::vector<Box> stops;
    std::string chars;
    int find(char c) const { return static_cast<int>(chars.find(c)); }
};
static Keys keys(int16_t w, int16_t h, Pad::Layer layer) {
    Keys k;
    for (uint8_t r = 0; r < Pad::ROWS; ++r) {
        for (uint8_t c = 0; c < Pad::columns(r); ++c) {
            k.stops.push_back(Pad::stop(Pad::keyBox(r, c, w, h)));
            k.chars += Pad::keyAt(r, c, layer);
        }
    }
    return k;
}
static int go(const Keys& k, int from, int way) {
    static const int DX[] = {0, 0, -1, 1}, DY[] = {-1, 1, 0, 0};
    return FocusMath::stepOrRound(k.stops.data(), static_cast<int>(k.stops.size()), k.stops[from],
                                  DX[way], DY[way], true);
}
/* Fewest arrows from one key to another; -1 where there is no way. */
static int presses(const Keys& k, int from, int to) {
    std::vector<int> far(k.stops.size(), -1);
    std::queue<int> q;
    far[from] = 0;
    q.push(from);
    while (!q.empty()) {
        const int at = q.front();
        q.pop();
        if (at == to) return far[at];
        for (int way = 0; way < 4; ++way) {
            const int n = go(k, at, way);
            if (n >= 0 && far[n] < 0) {
                far[n] = far[at] + 1;
                q.push(n);
            }
        }
    }
    return -1;
}
static int toType(const Keys& k, const char* name) {
    int at = 0, total = 0;
    for (const char* c = name;; ++c) {
        const int to = k.find(*c ? *c : Pad::ACCEPT);
        total += presses(k, at, to) + 1;
        at = to;
        if (*c == 0) return total;
    }
}

int main() {
    for (const auto& p : PANELS) {
        const int16_t w = p[0], h = p[1];
        std::vector<Pad::Box> page;
        for (uint8_t i = 0; i < Pad::NAME_CELLS; ++i) page.push_back(Pad::nameCell(i, w, h));
        page.push_back(Pad::typeButton(w, h));
        page.push_back(Pad::cancelButton(w, h));
        placed(page, w, h, Pad::NAMES_TOP, "name");

        std::vector<Pad::Box> board;
        for (uint8_t r = 0; r < Pad::ROWS; ++r) {
            for (uint8_t c = 0; c < Pad::columns(r); ++c) board.push_back(Pad::keyBox(r, c, w, h));
            /* Every row is the full width, so round the edge is in line. */
            const Pad::Box first = Pad::keyBox(r, 0, w, h), last = Pad::keyBox(r, Pad::columns(r) - 1, w, h);
            const Pad::Box top0 = Pad::keyBox(0, 0, w, h), top9 = Pad::keyBox(0, 9, w, h);
            CHECK(first.x == top0.x && last.x + last.w == top9.x + top9.w, "row %d is not the full width", r);
        }
        placed(board, w, h, Pad::KEYS_TOP, "key");

        const Keys k = keys(w, h, Pad::Layer{true, false});
        const int n = static_cast<int>(k.stops.size());
        for (int from = 0; from < n; ++from) {
            for (int way = 0; way < 4; ++way) {
                CHECK(go(k, from, way) >= 0, "an arrow does nothing on '%c' at %dx%d", k.chars[from], w, h);
            }
            for (int to = 0; to < n; ++to) {
                CHECK(presses(k, from, to) >= 0, "'%c' is out of reach of '%c'", k.chars[to], k.chars[from]);
            }
        }
        CHECK(k.chars[go(k, k.find('q'), 2)] == 'p' && k.chars[go(k, k.find('p'), 3)] == 'q',
              "the top row does not go round at %dx%d", w, h);
        CHECK(k.chars[go(k, k.find('a'), 2)] == Pad::BACKSPACE, "left of a is not Delete");
        CHECK(k.chars[go(k, k.find('z'), 2)] == Pad::SHIFT && k.chars[go(k, k.find(Pad::SHIFT), 2)] == Pad::ACCEPT,
              "left of Shift is not OK");
        CHECK(k.chars[go(k, k.find('q'), 0)] == Pad::DIGITS && k.chars[go(k, k.find('p'), 0)] == Pad::CANCEL,
              "up from the top row is not the foot at %dx%d", w, h);

        /* The first letter is a capital, so the name is typed on that layer. */
        const int panda = toType(k, "panda"), kitchen = toType(k, "kitchen"), sam = toType(k, "sam");
        CHECK(panda <= 24 && kitchen <= 34 && sam <= 12, "%dx%d: panda %d, kitchen %d, sam %d presses", w, h,
              panda, kitchen, sam);
        if (w == 320 && h == 240) std::printf("panda %d, kitchen %d, sam %d presses\n", panda, kitchen, sam);

        /* A press in the middle of a key is that key, and so is one in the
         * gap beside it that is nearer to it than to any other. */
        for (uint8_t r = 0; r < Pad::ROWS; ++r) {
            for (uint8_t c = 0; c < Pad::columns(r); ++c) {
                const Pad::Box b = Pad::keyBox(r, c, w, h);
                const Pad::Layer small{true, false};
                const char is = Pad::keyAt(r, c, small);
                CHECK(Pad::hit(b.x + b.w / 2, b.y + b.h / 2, w, h, small) == is, "the middle of '%c'", is);
                CHECK(Pad::hit(b.x, b.y, w, h, small) == is &&
                          Pad::hit(b.x + b.w - 1, b.y + b.h - 1, w, h, small) == is, "the corners of '%c'", is);
            }
        }
    }

    /* Everything a name may hold is on one of the layers: nothing the old
     * keyboard typed was lost with its row of digits. */
    std::string all;
    for (int l = 0; l < 4; ++l) all += keys(320, 240, Pad::Layer{(l & 1) != 0, (l & 2) != 0}).chars;
    for (const char* c = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789 "; *c; ++c) {
        CHECK(all.find(*c) != std::string::npos, "'%c' cannot be typed", *c);
    }

    /* A screen that does not go round is as it was. */
    const Keys k = keys(320, 240, Pad::Layer{});
    CHECK(FocusMath::stepOrRound(k.stops.data(), static_cast<int>(k.stops.size()), k.stops[0], -1, 0, false) < 0,
          "a screen that does not go round went round");

    /* The names: whole in storage, each once, drawn in the language up. */
    for (uint8_t i = 0; i < PeerNames::COUNT; ++i) {
        CHECK(std::strlen(PeerNames::READY[i]) <= 10, "%s is too long to keep", PeerNames::READY[i]);
        CHECK(PeerNames::indexOf(PeerNames::READY[i]) == i, "%s is there twice", PeerNames::READY[i]);
    }
    CHECK(PeerNames::COUNT == Pad::NAME_CELLS, "%d names for %d places", PeerNames::COUNT, Pad::NAME_CELLS);
    CHECK(std::strcmp(PeerNames::of("Fox", "A4F2"), "Zorro") == 0, "a ready-made name is not translated");
    CHECK(std::strcmp(PeerNames::of("Foxy", "A4F2"), "Foxy") == 0, "a typed name was changed");
    CHECK(std::strcmp(PeerNames::of("", "A4F2"), "A4F2") == 0 && std::strcmp(PeerNames::of(nullptr, "A4F2"), "A4F2") == 0,
          "a console with no name is not its tag");
    CHECK(PeerNames::shown(nullptr) == nullptr, "no name became one");

    std::printf("%d checks, %d failures\n", checks, failures);
    return failures == 0 ? 0 : 1;
}
