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
// and however long their names) and host/src/PhoneJoinCard.h (how long the
// join card is up: twenty seconds from when it can be read, or until somebody
// is in where a phone may be the only way in, and how long that one keeps the
// console awake; what a press on the console does to it; when the console
// raises it itself; and no buzzer round under it). Run by CI through
// tools/run_host_tests.py; by hand:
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

/* A card that waits for a first phone, looked at once a second as tick() does:
 * the console is awake for it from the moment it is raised, through the search
 * for a network, for half an hour in all, and not a moment of that comes back
 * once it is over -- the clock coming round to it again, 49 days on, included.
 * The console used to go to sleep six minutes after it had started, and with
 * it the card that was to stay until a phone came. */
static void keepsAwake() {
    using PhoneJoinCard::Card;
    using PhoneJoinCard::HOLD_AWAKE_MS;
    CHECK(HOLD_AWAKE_MS == 30u * 60 * 1000);
    /* The first look is not the start of the program's clock, which has been
     * running for hours where a console waited for its television; and the
     * half hour may cross the clock's end. */
    for (const uint32_t first : {0u, 20u, 5u * 60 * 60 * 1000, 0xFFFFFFFFu - HOLD_AWAKE_MS / 2}) {
        Card c;
        CHECK(!c.holdsAwake());
        c.raise(true);
        CHECK(c.holdsAwake());
        bool all = true;
        for (uint32_t at = 0; at < HOLD_AWAKE_MS; at += 1000) {
            if (c.expire(first + at)) all = false;
            if (at == 90000) all = all && c.drawable(first + at, true);   // found at last
            /* The network goes and another is found, every four minutes: the
             * card is raised again each time and stays, but has no more time. */
            if (at > 90000 && at % 240000 == 0) {
                c.lost();
                c.raise(true);
                all = all && c.drawable(first + at, true);
            }
            all = all && c.holdsAwake() && (at < 90000 || c.up(first + at));
        }
        CHECK(all);
        CHECK(!c.expire(first + HOLD_AWAKE_MS) && !c.holdsAwake());
        CHECK(c.up(first + HOLD_AWAKE_MS));              // the card itself still waits
        bool never = true;
        for (uint64_t at = HOLD_AWAKE_MS; at < (1ull << 32) + 2ull * HOLD_AWAKE_MS; at += 60000) {
            const uint32_t now = static_cast<uint32_t>(first + at);
            never = never && !c.expire(now) && !c.holdsAwake() && c.up(now);
        }
        CHECK(never);
        c.lost();
        c.raise(true);
        CHECK(!c.holdsAwake());                          // nor does a new network bring it back
        c.hide();
        c.raise(true);
        CHECK(c.holdsAwake());                           // a card that is raised anew has it anew
    }
    /* It ends with what the card waited for: a phone that uses the console,
     * anything pressed on the console, before the card is drawn or after. */
    for (const bool found : {false, true}) {
        for (int end = 0; end < 4; ++end) {
            Card c;
            c.raise(true);
            c.expire(1000);
            if (found) c.drawable(1500, true);
            CHECK(c.holdsAwake());
            if (end == 0) CHECK(c.phoneUsed());
            if (end == 1) c.pressed(2000, true);
            if (end == 2) c.pressed(2000, false);
            if (end == 3) c.hide();                      // a finger on it, or Back from a phone
            CHECK(!c.holdsAwake() && !c.wanted());
        }
    }
    /* A phone that has only opened the page asks to see it: it still waits.
     * An arrow then works its buttons, so there is something to press with. */
    {
        Card c;
        c.raise(true);
        c.expire(1000);
        c.drawable(1500, true);
        c.ask(5000, true);
        CHECK(c.holdsAwake());
        CHECK(!c.pressed(6000, true) && c.up(6000) && !c.holdsAwake());
    }
    /* With no network the card has nothing to use on it, and goes. */
    {
        Card c;
        c.raise(true);
        c.expire(1000);
        CHECK(c.drawable(1500, false) && c.up(1500) && !c.holdsAwake());
    }
    /* One asked for, or shown because phones were on, holds nothing off: any
     * phone on the network may ask for one, over and over. */
    {
        Card c;
        for (uint32_t now = 0; now < 60000; now += 1000) {
            c.ask(now, now > 5000);
            c.expire(now);
            CHECK(!c.holdsAwake());
        }
        c.hide();
        c.raise(false);
        c.expire(61000);
        c.drawable(62000, true);
        CHECK(c.up(62000) && !c.holdsAwake());
    }
}

static void joinCard() {
    using PhoneJoinCard::Card;
    using PhoneJoinCard::SHOW_MS;
    constexpr uint32_t DAY = 24u * 60 * 60 * 1000;
    /* Asked for with the network known: up for 20 seconds, then gone, once. */
    {
        Card c;
        CHECK(!c.up(0) && !c.wanted() && !c.drawn(0));
        c.ask(1000, true);
        CHECK(c.up(1000) && c.up(1000 + SHOW_MS - 1) && !c.up(1000 + SHOW_MS));
        CHECK(!c.looking());
        CHECK(!c.expire(1000 + SHOW_MS - 1));
        CHECK(c.expire(1000 + SHOW_MS));
        CHECK(!c.expire(1000 + SHOW_MS + 1));
        CHECK(!c.wanted());
    }
    /* Asked for while a network is still being looked for, which can take a
     * minute and a half: drawn at once, saying so, and the 20 seconds start
     * when there is a code to read. They used to be over by then. */
    {
        Card c;
        c.ask(1000, false);
        CHECK(c.looking() && c.drawn(1000) && !c.up(1000));
        CHECK(!c.expire(91000) && c.drawn(91000));
        CHECK(c.drawable(95000, true));
        CHECK(!c.looking() && c.up(95000 + SHOW_MS - 1));
        CHECK(c.expire(95000 + SHOW_MS) && !c.drawn(95000 + SHOW_MS));
        /* Closed meanwhile, it does not come back when the search ends. */
        c.ask(200000, false);
        c.hide();
        CHECK(!c.drawable(280000, true) && !c.drawn(280000));
    }
    /* Raised by the console because phones were on: nothing until there is a
     * code, then the same 20 seconds from that moment. */
    {
        Card c;
        c.raise(false);
        CHECK(c.wanted() && !c.drawn(5000) && !c.looking());
        CHECK(!c.expire(999999));                   // not counting while it cannot be seen
        CHECK(c.drawable(70000, true));
        CHECK(!c.drawable(70001, true));            // once
        CHECK(c.up(70000 + SHOW_MS - 1));
        CHECK(c.expire(70000 + SHOW_MS));
        CHECK(!c.up(70000 + SHOW_MS) && !c.wanted());
    }
    /* Raised where a phone may be the only way in: up until one is in. It
     * went after 20 seconds, and a console with nothing to press with could
     * not bring it back. */
    {
        Card c;
        c.raise(true);
        CHECK(!c.drawn(5000));
        CHECK(c.drawable(70000, true));
        CHECK(!c.expire(70000 + SHOW_MS) && c.up(70000 + SHOW_MS));
        CHECK(!c.expire(70000 + 30 * DAY) && c.up(70000 + 30 * DAY));
        /* "Show" from a phone that has only opened the page takes no time off
         * it, and nor does a network change. */
        c.ask(80000, true);
        CHECK(!c.expire(80000 + SHOW_MS) && c.up(80000 + SHOW_MS));
        c.lost();
        CHECK(!c.up(90000) && c.wanted());
        CHECK(c.drawable(95000, true));
        CHECK(!c.expire(95000 + SHOW_MS) && c.up(95000 + SHOW_MS));
        CHECK(c.phoneUsed());
        CHECK(!c.wanted() && !c.phoneUsed());
    }
    /* With no network there is nothing on it to use, so it is a message like
     * any other; and once there is one, the card that is raised then stays. */
    {
        Card c;
        c.raise(true);
        CHECK(c.drawable(1000, false));
        CHECK(c.expire(1000 + SHOW_MS));
        c.raise(true);
        CHECK(c.drawable(60000, true));
        CHECK(!c.expire(60000 + SHOW_MS));
    }
    /* A card up when the network goes waits with the old code out of sight:
     * one asked for says it is looking, the console's own is not drawn. */
    {
        Card c;
        c.ask(1000, true);
        c.lost();
        CHECK(c.looking() && !c.up(2000) && !c.expire(1000 + SHOW_MS));
        CHECK(c.drawable(50000, true) && c.up(50000 + SHOW_MS - 1));
        Card own;
        own.raise(false);
        own.drawable(1000, true);
        own.lost();
        CHECK(!own.drawn(2000) && own.wanted());
        /* A phone may be the only way in by now: the same card stays. */
        own.raise(true);
        CHECK(own.drawable(50000, true) && !own.expire(50000 + SHOW_MS));
        Card away;
        away.lost();
        CHECK(!away.wanted());
    }
    /* Something on the console is pressed. A card the console raised goes,
     * whatever the press, and the press does nothing else. */
    for (const bool worksCard : {false, true}) {
        Card c;
        c.raise(true);
        CHECK(!c.pressed(500, worksCard));          // not drawn yet: the press is the screen's
        CHECK(!c.wanted());                         // and there is something here to press with
        c.raise(true);
        c.drawable(1000, true);
        CHECK(c.pressed(2000, worksCard));
        CHECK(!c.wanted());
        CHECK(!c.pressed(2001, worksCard));         // the next one is the screen's
    }
    /* One somebody asked for has buttons, and an arrow, OK and Back are for
     * them: it was gone at the first arrow, so "Group games" could not be
     * reached with a remote, a keyboard or a gamepad. Any other key puts it
     * away. While it is being used its time starts again. */
    {
        Card c;
        c.ask(1000, true);
        CHECK(!c.pressed(15000, true) && c.up(15000 + SHOW_MS - 1));
        CHECK(!c.expire(1000 + SHOW_MS));
        CHECK(c.expire(15000 + SHOW_MS));
        c.ask(1000, true);
        CHECK(c.pressed(2000, false) && !c.wanted());
        c.ask(1000, false);                         // looking: its Close is worked the same way
        CHECK(!c.pressed(2000, true) && c.looking());
        CHECK(c.pressed(3000, false) && !c.wanted());
        /* Its time over but the frame not yet drawn: the press is the
         * screen's, which is what the player sees next. */
        c.ask(1000, true);
        CHECK(!c.pressed(1000 + SHOW_MS, false) && !c.wanted());
    }
    /* A phone using the console leaves a card somebody asked for its time. */
    {
        Card c;
        c.ask(1000, true);
        CHECK(!c.phoneUsed() && c.up(2000));
        c.hide();
        c.raise(false);
        c.drawable(1000, true);
        CHECK(!c.phoneUsed() && c.up(2000));
    }
    /* Asking for it while the console's is up makes it the one asked for. */
    {
        Card c;
        c.raise(false);
        c.drawable(0, true);
        c.ask(5000, true);
        CHECK(c.up(5000 + SHOW_MS - 1) && !c.pressed(5001, true));
        c.raise(false);                             // an up card is not raised again
        CHECK(!c.pressed(5002, true) && c.up(5003));
        c.hide();
        CHECK(!c.wanted() && !c.up(5004));
    }
    /* The one that stays goes on staying when a phone asks to see it. Worked
     * from the console after that, it has its time like any other: there is
     * something here to press with. */
    {
        Card c;
        c.raise(true);
        c.drawable(0, true);
        c.ask(1000, true);
        CHECK(!c.expire(1000 + SHOW_MS) && c.up(1000 + SHOW_MS));
        CHECK(!c.pressed(40000, true) && c.up(40000 + SHOW_MS - 1));
        CHECK(c.expire(40000 + SHOW_MS) && !c.wanted());
    }
    /* The clock wraps after 49 days; the card still counts down. */
    {
        Card c;
        c.ask(0xFFFFFFFFu - 5000, true);
        CHECK(c.up(0xFFFFFFFFu));
        CHECK(c.up(SHOW_MS - 5002));
        CHECK(!c.up(SHOW_MS));
    }
    /* The network phones use changed. The same address again is no news. */
    using PhoneJoinCard::afterChange;
    using PhoneJoinCard::Raise;
    for (const bool only : {false, true}) {
        for (const bool phone : {false, true}) CHECK(afterChange(true, only, phone) == Raise::No);
    }
    /* A phone may be all there is to press with: up until one is in. */
    CHECK(afterChange(false, true, false) == Raise::Stays);
    CHECK(afterChange(false, true, true) == Raise::Stays);
    /* Else only where phones were on: it used to come up over whatever
     * somebody was playing, with nobody near a phone. */
    CHECK(afterChange(false, false, true) == Raise::Timed);
    CHECK(afterChange(false, false, false) == Raise::No);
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
    keepsAwake();
    std::printf("%s: %d checks, %d failed\n", failures ? "FAIL" : "ok", checks, failures);
    return failures ? 1 : 0;
}
