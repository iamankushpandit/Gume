// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

// Which hand traces in Trace and Cursive (issue 388), without a panel:
// the six layouts, the buttons that sleep, and the answer that is kept.
//
// For each hand and both ways up: nothing overlaps, nothing leaves the
// canvas, the copy of the letter is never on the hand's side, every button
// is, and a button is as large as a finger needs. The buttons sleep from the
// first moment of a stroke until half a second after it, whatever a panel
// loses in between, and one tap of the d-pad's OK puts nothing to sleep.
//
// Covers: trace cursive
//
//   g++ -std=c++17 -Wall -Wextra "-DGUME_BOARD_HEADER=\"boards/host.h\"" -Ihost/shim -Ihost/src -Ihost -Isrc -Iinclude test/host/tracing_hand_test.cpp -o tracing_hand_test

#include "games/LetterTracerLayout.h"

#include <stdio.h>
#include <string>
#include <vector>

using namespace LetterTracerLayout;
using TracingHand::Hand;

namespace {

int failures = 0;

void check(bool ok, const std::string& what) {
    if (ok) return;
    ++failures;
    printf("FAIL %s\n", what.c_str());
}

struct Named {
    std::string name;
    Rect r;
};

bool meet(const Rect& a, const Rect& b) {
    return a.x < b.x + b.w && b.x < a.x + a.w && a.y < b.y + b.h && b.y < a.y + a.h;
}

std::string at(const Rect& r) {
    return " (" + std::to_string(r.x) + "," + std::to_string(r.y) + " " + std::to_string(r.w) + "x" + std::to_string(r.h) + ")";
}

void apart(const std::string& where, const std::vector<Named>& all, int w, int h) {
    constexpr int TOP_BAR = 30;
    for (size_t i = 0; i < all.size(); ++i) {
        const Rect& r = all[i].r;
        check(r.w > 0 && r.h > 0 && r.x >= 0 && r.y >= TOP_BAR && r.x + r.w <= w && r.y + r.h <= h,
              where + ": " + all[i].name + " leaves the canvas or meets the top bar" + at(r));
        for (size_t j = i + 1; j < all.size(); ++j) {
            check(!meet(r, all[j].r), where + ": " + all[i].name + at(r) + " and " + all[j].name + at(all[j].r) + " overlap");
        }
    }
}

int middle(const Rect& r) { return r.x * 2 + r.w; }

void layouts() {
    const struct { Hand hand; const char* name; } HANDS[] = {{Hand::Left, "left"}, {Hand::Right, "right"}, {Hand::Both, "both"}};
    for (int way = 0; way < 2; ++way) {
        const int w = way ? 240 : 320, h = way ? 320 : 240;
        for (const auto& it : HANDS) {
            const std::string where = std::string(way ? "upright, " : "sideways, ") + it.name;
            const Layout l = layoutFor(static_cast<int16_t>(w), static_cast<int16_t>(h), it.hand);
            const bool swaps = !way && it.hand == Hand::Both;
            std::vector<Named> buttons;
            /* Four tabs, as Trace has; Cursive's three are the first of them. */
            for (uint8_t i = 0; i < 4; ++i) buttons.push_back({"tab " + std::to_string(i), setTabRect(l, i)});
            buttons.push_back({"Prev", l.prev});
            buttons.push_back({"Again", l.retry});
            buttons.push_back({"Next", l.next});
            if (swaps) buttons.push_back({"the two hands", HANDS_BUTTON});

            /* The canvas with the ring round a dot on its edge: 6 above and
             * below, and the arrows' two pixels at the sides. */
            const Rect canvas{l.arrowMinX(), l.drawY, static_cast<int16_t>(l.arrowMaxX() - l.arrowMinX()), static_cast<int16_t>(l.drawH + 6)};
            const Rect bar{static_cast<int16_t>(l.drawX + (l.drawW - l.barW) / 2), l.barY, l.barW, BAR_H};
            const Rect caption{l.captionX, l.captionY, l.captionW, l.captionH};
            std::vector<Named> all = buttons;
            all.push_back({"the canvas", canvas});
            all.push_back({"the bar", bar});
            all.push_back({"the caption", caption});
            if (!swaps) all.push_back({"the copy", l.copy});
            apart(where, all, w, h);

            /* "Great job" under the letter, on none of the buttons. */
            const Rect badge{static_cast<int16_t>(l.drawX), static_cast<int16_t>(l.drawY + l.drawH + 5), l.drawW, 21};
            check(badge.y + badge.h <= h && l.badgeMinW <= l.drawW, where + ": the badge leaves the canvas");
            for (const Named& b : buttons) {
                check(!meet(badge, b.r), where + ": the badge is on " + b.name);
                check(b.r.w >= 5 * 6 + 8 && b.r.h >= 22, where + ": " + b.name + " is too small for its word or a finger");
            }
            check(l.drawH == 156 && l.drawW >= 156, where + ": a letter is smaller than it was");

            const int side = it.hand == Hand::Right ? 1 : -1;
            if (swaps) {
                /* A copy in place of each column, and it covers it whole. */
                for (const Named& b : buttons) {
                    const Rect& c = b.r.x < 160 ? COPY_LEFT : COPY_RIGHT;
                    check(b.r.x >= c.x && b.r.x + b.r.w <= c.x + c.w && b.r.y >= c.y && b.r.y + b.r.h <= c.y + c.h,
                          where + ": " + b.name + " is not under the copy that takes its place");
                }
                check(!meet(around(COPY_LEFT), canvas) && !meet(around(COPY_RIGHT), canvas), where + ": taking a copy away takes some of the letter");
            } else if (it.hand != Hand::Both) {
                check((middle(l.copy) - w) * side < 0, where + ": the copy is on the hand's side");
                for (const Named& b : buttons) {
                    check((middle(b.r) - middle(way ? canvas : l.copy)) * side > 0 || b.r.y > l.drawY, where + ": " + b.name + " is on the free side");
                }
                int row = 0;
                for (const Rect* r : {&l.prev, &l.retry, &l.next}) row += middle(*r) - w;
                check(row * side > 0, where + ": Prev, Again and Next are not towards the hand");
            }
            /* Upright, a hand comes from below: the copy is above the letter. */
            if (way) check(l.copy.y + l.copy.h <= l.drawY, where + ": the copy is not above the letter");
        }
        std::vector<Named> cards;
        for (uint8_t i = 0; i < 3; ++i) cards.push_back({"card " + std::to_string(i), handCard(i, way != 0)});
        cards.push_back({"the question", Rect{10, static_cast<int16_t>(way ? 41 : 45), static_cast<int16_t>(w - 20), 16}});
        apart(way ? "the question upright" : "the question", cards, w, h);
    }
}

void sleeping() {
    TracingHand::Tracing t;
    uint32_t now = 1000;
    check(!t.active(now), "asleep before anybody has traced");
    /* One tap of OK on a dot, 100ms, and the next button is awake. */
    t.touch(true, true, now);
    t.claimed(now);
    t.touch(true, true, now += 50);
    t.claimed(now);                     // the next dot is as near as that
    t.touch(true, true, now += 50);
    t.touch(false, false, now += 20);
    check(!t.active(now), "one tap on a dot puts the buttons to sleep");

    /* A stroke, and a panel that loses the finger in the middle of it. */
    now += 1000;
    t.touch(true, true, now);
    t.touch(true, true, now += TracingHand::TAP_MS);
    check(t.active(now), "the buttons are awake while somebody traces");
    t.touch(false, false, now += 20);
    check(t.active(now += 200), "a finger lost for a moment wakes the buttons");
    t.touch(true, true, now);
    t.touch(true, false, now += 400);   // over the edge of the letter, still down
    t.touch(true, false, now += 400);
    check(t.active(now), "a finger that runs off the letter wakes the buttons under it");
    t.touch(false, false, now += 20);
    check(t.active(now + 400), "the buttons are awake less than half a second after a stroke");
    check(!t.active(now + 500), "the buttons still sleep half a second after a stroke");

    /* A quick stroke: three dots in less than a tap's time. */
    now += 2000;
    t.touch(true, true, now);
    t.claimed(now);
    t.touch(true, true, now += 40);
    t.claimed(now);
    t.touch(true, true, now += 40);
    t.claimed(now);
    check(t.active(now), "a quick stroke does not put the buttons to sleep");

    /* A hand that comes down beside the letter is not tracing. */
    t.reset();
    now += 2000;
    t.touch(true, false, now);
    t.touch(true, false, now += 1000);
    check(!t.active(now), "a hand beside the letter counts as tracing");
    /* The clock starts again after 49 days. */
    t.reset();
    t.touch(true, true, 0xFFFFFF00u);
    t.touch(true, true, 0xFFFFFFF0u);
    check(t.active(0x00000010u) && !t.active(0x00000400u), "the wait is wrong across the clock's start");
}

void kept() {
    check(TracingHand::fromStored(0) == Hand::Ask, "a player who has not said is not asked");
    check(TracingHand::fromStored(4) == Hand::Ask && TracingHand::fromStored(0xFFFFFFFFu) == Hand::Ask, "a value nobody stored is taken for a hand");
    for (Hand h : TracingHand::CARDS) {
        check(TracingHand::fromStored(static_cast<uint32_t>(h)) == h, "an answer does not come back as it was given");
    }
    /* A stored number means what it meant when it was written. */
    check(static_cast<int>(Hand::Left) == 1 && static_cast<int>(Hand::Right) == 2 && static_cast<int>(Hand::Both) == 3, "a stored number has changed its meaning");
    check(std::string(TracingHand::KEY).size() + 3 <= 15, "the key is too long for the storage");
}

/* The copy's green line, drawn a piece at a time as dots are reached: every
 * piece is inside what is repainted on the frame it comes due, also where a
 * slow frame has several dots, and none is painted twice for nothing. */
void green() {
    for (int len = 2; len <= 47; ++len) {
        for (int step = 1; step <= 3; ++step) {
            std::vector<int> painted(static_cast<size_t>(len - 1), 0);
            for (int was = 0; was < len; was += step) {
                const int done = was + step < len ? was + step : len;
                uint8_t from = 0, to = 0;
                if (!newInk(static_cast<uint8_t>(was), static_cast<uint8_t>(done), from, to)) continue;
                check(to < len, "the green line runs past its stroke");
                for (int i = from; i < to && i < len - 1; ++i) ++painted[static_cast<size_t>(i)];
            }
            for (int i = 0; i + 1 < len; ++i) {
                check(painted[static_cast<size_t>(i)] == 1, "a piece of the green line is painted " + std::to_string(painted[static_cast<size_t>(i)]) + " times, not once");
            }
        }
    }
    uint8_t from = 0, to = 0;
    check(!newInk(3, 3, from, to) && !newInk(0, 0, from, to) && !newInk(0, 1, from, to), "a green piece where none is due");
}

}   // namespace

int main() {
    layouts();
    green();
    sleeping();
    kept();
    printf("%s: %d failures\n", failures ? "FAILED" : "ok", failures);
    return failures ? 1 : 0;
}
