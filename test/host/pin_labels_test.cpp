// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

// Host-side test of host/src/PinLabels.h: where Pin drop puts each player's
// label when the pins are shown. However close the pins land -- all eight on
// one spot, along a coast, in a corner of the map -- no label may cover
// another, a pin or the target, and every label stays on the map. Run by CI
// through tools/run_host_tests.py; by hand:
//
//   g++ -std=c++17 -O2 -Wall -Wextra -I host/src test/host/pin_labels_test.cpp -o pin_labels_test && ./pin_labels_test
#include "PinLabels.h"

#include <cstdio>
#include <random>
#include <vector>

static int failures = 0, checks = 0;
#define CHECK(c)                                                         \
    do {                                                                 \
        ++checks;                                                        \
        if (!(c)) {                                                      \
            ++failures;                                                  \
            std::printf("FAIL line %d: %s\n", __LINE__, #c);             \
        }                                                                \
    } while (0)

using PinLabels::Box;
using PinLabels::Pin;
using PinLabels::Placed;

/* The map as HostPartyMap.cpp sizes it, for a stage of this height. */
struct Scene {
    Box frame;
    float r, cap, labelH, tr;
};
static Scene sceneFor(float stageW, float stageH) {
    const float h = stageH * 0.78f, promptH = h * 0.16f;
    float mh = h - promptH - h * 0.02f, mw = mh * 360.f / 142.f;
    if (mw > stageW) {
        mw = stageW;
        mh = mw * 142.f / 360.f;
    }
    const float cap = mh * 0.045f;
    return Scene{Box{(stageW - mw) / 2, promptH, mw, mh}, mh * 0.022f * 1.3f, cap, cap * 1.65f, mh * 0.042f};
}

/* A label as long as the longest a room makes: a ten-letter name, four
 * digits of km and a hundred points. */
static float labelW(const Scene& s, int seat) { return s.cap * (seat % 2 ? 13.5f : 9.f); }

static void checkLayout(const char* what, const Scene& s, const std::vector<Pin>& pins, float tx, float ty) {
    const std::vector<Placed> at = PinLabels::place(pins, s.r, tx, ty, s.tr, s.frame);
    CHECK(at.size() == pins.size());
    int bad = 0;
    for (size_t i = 0; i < at.size(); ++i) {
        const Box& b = at[i].box;
        if (!b.inside(s.frame)) ++bad;
        if (b.w != pins[i].w || b.h != pins[i].h) ++bad;
        for (size_t j = 0; j < at.size(); ++j) {
            if (j != i && b.overlaps(at[j].box, 0)) ++bad;
            const Box pin{pins[j].x - s.r, pins[j].y - s.r, 2 * s.r, 2 * s.r};
            if (b.overlaps(pin, 0)) ++bad;
        }
        if (b.overlaps(Box{tx - s.tr, ty - s.tr, 2 * s.tr, 2 * s.tr}, 0)) ++bad;
        /* A label with no leader line sits beside its own pin. */
        if (!at[i].leader) {
            float ex, ey;
            PinLabels::leaderEnd(b, pins[i].x, pins[i].y, ex, ey);
            if ((ex - pins[i].x) * (ex - pins[i].x) + (ey - pins[i].y) * (ey - pins[i].y) > 9 * s.r * s.r) ++bad;
        }
    }
    if (bad) std::printf("  %s: %d problem(s)\n", what, bad);
    CHECK(bad == 0);
}

static std::vector<Pin> cluster(const Scene& s, int n, float cx, float cy, float spread, std::mt19937& g) {
    std::uniform_real_distribution<float> d(-spread, spread);
    std::vector<Pin> pins;
    for (int i = 0; i < n; ++i) pins.push_back(Pin{cx + d(g), cy + d(g), labelW(s, i), s.labelH});
    return pins;
}

int main() {
    const Scene sizes[] = {sceneFor(1280, 720), sceneFor(1920, 1080), sceneFor(640, 480), sceneFor(320, 240)};
    std::mt19937 g(55);
    for (const Scene& s : sizes) {
        const float cx = s.frame.x + s.frame.w * 0.55f, cy = s.frame.y + s.frame.h * 0.4f;

        /* Eight pins on one spot, which is the round everybody got right. */
        std::vector<Pin> same;
        for (int i = 0; i < 8; ++i) same.push_back(Pin{cx, cy, labelW(s, i), s.labelH});
        checkLayout("eight on one spot", s, same, cx + s.r, cy);

        /* Eight within a pin's width of each other, and of the target. */
        checkLayout("eight close", s, cluster(s, 8, cx, cy, s.r * 1.5f, g), cx, cy);

        /* Along a coast: a row, a pin apart. */
        std::vector<Pin> row;
        for (int i = 0; i < 8; ++i) row.push_back(Pin{cx + i * s.r * 2, cy, labelW(s, i), s.labelH});
        checkLayout("a row", s, row, cx, cy + s.r * 3);

        /* In each corner of the map, where most places beside a pin are off it. */
        const float corners[4][2] = {{s.frame.x + 2, s.frame.y + 2},
                                     {s.frame.x + s.frame.w - 2, s.frame.y + 2},
                                     {s.frame.x + 2, s.frame.y + s.frame.h - 2},
                                     {s.frame.x + s.frame.w - 2, s.frame.y + s.frame.h - 2}};
        for (const auto& c : corners) {
            std::vector<Pin> pins = cluster(s, 8, c[0], c[1], s.r, g);
            for (Pin& p : pins) {
                p.x = std::clamp(p.x, s.frame.x, s.frame.x + s.frame.w);
                p.y = std::clamp(p.y, s.frame.y, s.frame.y + s.frame.h);
            }
            checkLayout("a corner", s, pins, c[0], c[1]);
        }

        /* Two pins far apart get the place beside them, with no leader. */
        std::vector<Pin> apart{Pin{s.frame.x + s.frame.w * 0.2f, cy, labelW(s, 0), s.labelH},
                               Pin{s.frame.x + s.frame.w * 0.7f, cy, labelW(s, 1), s.labelH}};
        const std::vector<Placed> at = PinLabels::place(apart, s.r, cx, s.frame.y + s.frame.h * 0.9f, s.tr, s.frame);
        CHECK(!at[0].leader && !at[1].leader);
        CHECK(at[0].box.x > apart[0].x && at[1].box.x > apart[1].x);

        /* A thousand rounds of one to eight players anywhere near the target. */
        for (int round = 0; round < 1000; ++round) {
            std::uniform_int_distribution<int> n(1, 8);
            std::uniform_real_distribution<float> fx(s.frame.x, s.frame.x + s.frame.w),
                fy(s.frame.y, s.frame.y + s.frame.h), spread(0, s.frame.h * 0.15f);
            const float tx = fx(g), ty = fy(g);
            std::vector<Pin> pins = cluster(s, n(g), tx, ty, spread(g) + 0.1f, g);
            for (Pin& p : pins) {
                p.x = std::clamp(p.x, s.frame.x, s.frame.x + s.frame.w);
                p.y = std::clamp(p.y, s.frame.y, s.frame.y + s.frame.h);
            }
            checkLayout("random", s, pins, tx, ty);
        }
    }
    std::printf("pin_labels_test: %d checks, %d failure(s)\n", checks, failures);
    return failures ? 1 : 0;
}
