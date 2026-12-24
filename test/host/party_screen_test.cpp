// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

// Host-side test of what the television shows around the group games:
// host/src/PartyBand.h (every player's chip in the bottom band, however many
// and however long their names) and host/src/PhoneJoinCard.h (the join card's
// 20 seconds, the card the console raises itself included, and no buzzer
// round under it). Run by CI through tools/run_host_tests.py; by hand:
//
//   g++ -std=c++17 -O2 -Wall -Wextra -I host/src test/host/party_screen_test.cpp -o party_screen_test && ./party_screen_test
#include "PartyBand.h"
#include "PhoneJoinCard.h"

#include <cstdio>
#include <cstring>
#include <string>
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

/* FreeSans averages a little over half a capital's width a letter, and an
 * upper-case W is about one capital: measure as the widest letters would. */
static float measureOf(const std::string& s, float cap) {
    float w = 0;
    for (char c : s) w += (c == 'W' || c == 'M') ? cap * 1.05f : (c == ' ' ? cap * 0.35f : cap * 0.72f);
    return w;
}

/* The band as HostParty.cpp lays it: the television's logical size, the
 * bottom 14%, the chips from 2*m to the buttons' left edge less m. */
struct Band { float left, right, top, height; };
static Band bandFor(float W, float H, int buttons) {
    const float top = H * 0.15f, bottom = H * 0.14f, m = top * 0.12f, bw = W * 0.13f;
    const float bx = W - m * 2 - bw - (buttons - 1) * (bw + m);
    return Band{m * 2, bx - m, H - bottom, bottom};
}

static void everyPlayerPlaced(const Band& b, const std::vector<std::string>& names, const char* what) {
    const std::vector<PartyBand::Chip> chips =
        PartyBand::layout(static_cast<int>(names.size()), b.left, b.right, b.top, b.height,
                          [&](int i, float cap) { return measureOf(names[static_cast<size_t>(i)], cap); });
    bool ok = chips.size() == names.size();
    for (size_t i = 0; ok && i < chips.size(); ++i) {
        const PartyBand::Chip& c = chips[i];
        ok = c.x >= b.left - 0.01f && c.x + c.w <= b.right + 0.01f && c.y >= b.top - 0.01f &&
             c.y + c.h <= b.top + b.height + 0.01f && c.cap > 0;
        for (size_t k = 0; ok && k < i; ++k) {   // no two chips overlap
            const PartyBand::Chip& d = chips[k];
            ok = c.x >= d.x + d.w || d.x >= c.x + c.w || c.y >= d.y + d.h || d.y >= c.y + c.h;
        }
    }
    if (!ok) std::printf("  ... %s: %zu chips for %zu players\n", what, chips.size(), names.size());
    CHECK(ok);
}

static void band() {
    const std::vector<std::string> shortNames = {"Ana", "Bo", "Cy", "Dee", "Eve", "Fin", "Gus", "Hal"};
    /* A name is at most 12 characters (Party::NAME_CHARS); the widest. */
    std::vector<std::string> longNames;
    for (int i = 0; i < 8; ++i) longNames.push_back("WWWWWWWWWWWW");
    std::vector<std::string> withPoints;
    for (int i = 0; i < 8; ++i) withPoints.push_back("MMMMMMMMMMMM  1250");
    /* Logical sizes: 720p and 1080p at their UI scales, and a 640x480 panel. */
    const float sizes[][2] = {{426, 240}, {480, 270}, {320, 240}, {640, 360}};
    for (const auto& s : sizes) {
        for (int buttons = 1; buttons <= 3; ++buttons) {
            const Band b = bandFor(s[0], s[1], buttons);
            for (size_t n = 1; n <= 8; ++n) {
                everyPlayerPlaced(b, std::vector<std::string>(shortNames.begin(), shortNames.begin() + n), "short");
                everyPlayerPlaced(b, std::vector<std::string>(longNames.begin(), longNames.begin() + n), "long");
                everyPlayerPlaced(b, std::vector<std::string>(withPoints.begin(), withPoints.begin() + n), "points");
            }
        }
    }
    /* A few short names stay one row at the band's own size, as before. */
    {
        const Band b = bandFor(480, 270, 2);
        const std::vector<PartyBand::Chip> chips = PartyBand::layout(
            3, b.left, b.right, b.top, b.height, [&](int i, float cap) { return measureOf(shortNames[i], cap); });
        CHECK(chips.size() == 3);
        CHECK(chips[0].y == chips[2].y);
        CHECK(chips[0].cap > b.height * 0.19f);
    }
    /* Eight long names take two rows rather than shrink to nothing, and
     * the text is no smaller than a tenth of the band. */
    {
        const Band b = bandFor(480, 270, 3);
        const std::vector<PartyBand::Chip> chips = PartyBand::layout(
            8, b.left, b.right, b.top, b.height, [&](int i, float cap) { return measureOf(longNames[i], cap); });
        CHECK(chips.size() == 8);
        CHECK(chips[0].y < chips[7].y);
        for (const PartyBand::Chip& c : chips) CHECK(c.cap >= b.height * 0.1f - 0.001f);
    }
    CHECK(PartyBand::layout(0, 0, 100, 0, 20, [](int, float) { return 1.f; }).empty());
}

static void joinCard() {
    using PhoneJoinCard::Card;
    using PhoneJoinCard::SHOW_MS;
    /* Asked for: up for 20 seconds, then gone, once. */
    {
        Card c;
        CHECK(!c.up(0) && !c.asked());
        c.ask(1000);
        CHECK(c.up(1000) && c.up(1000 + SHOW_MS - 1) && !c.up(1000 + SHOW_MS));
        CHECK(!c.self());
        CHECK(!c.expire(1000 + SHOW_MS - 1));
        CHECK(c.expire(1000 + SHOW_MS));
        CHECK(!c.expire(1000 + SHOW_MS + 1));
        CHECK(!c.asked());
    }
    /* Raised by the console: nothing until it can be drawn, then the same
     * 20 seconds from that moment -- it used to stay up for ever. */
    {
        Card c;
        c.raise();
        CHECK(c.asked() && c.self() && !c.up(5000));
        CHECK(!c.expire(999999));             // not counting while it cannot be seen
        CHECK(c.drawable(70000));
        CHECK(!c.drawable(70001));            // once
        CHECK(c.up(70000 + SHOW_MS - 1));
        CHECK(c.expire(70000 + SHOW_MS));
        CHECK(!c.up(70000 + SHOW_MS) && !c.asked());
    }
    /* Asking for it while the console's is up makes it the one asked for. */
    {
        Card c;
        c.raise();
        c.drawable(0);
        c.ask(5000);
        CHECK(!c.self() && c.up(5000 + SHOW_MS - 1));
        c.raise();                            // an up card is not raised again
        CHECK(!c.self());
        c.hide();
        CHECK(!c.asked() && !c.up(5001));
    }
    /* The clock wraps after 49 days; the card still counts down. */
    {
        Card c;
        c.ask(0xFFFFFFFFu - 5000);
        CHECK(c.up(0xFFFFFFFFu));
        CHECK(c.up(SHOW_MS - 5002));
        CHECK(!c.up(SHOW_MS));
    }
    /* No buzzer round while any card is up. */
    using PhoneJoinCard::roundMayOpen;
    CHECK(roundMayOpen(true, true, 2, false));
    CHECK(!roundMayOpen(true, true, 2, true));
    CHECK(!roundMayOpen(false, true, 2, false));
    CHECK(!roundMayOpen(true, false, 2, false));
    CHECK(!roundMayOpen(true, true, 0, false));
}

int main() {
    band();
    joinCard();
    std::printf("%s: %d checks, %d failed\n", failures ? "FAIL" : "ok", checks, failures);
    return failures ? 1 : 0;
}
