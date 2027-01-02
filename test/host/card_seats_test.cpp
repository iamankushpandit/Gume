// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

// The consoles nearby as a card game is given them (src/wasm/CardSeats.h):
// seats, the head of a saved game, who gives way, and the number both work
// out alike. And how much a game may ask for (src/wasm/CardBudget.h).
//
//   g++ -std=c++17 -Wall -Wextra -Isrc test/host/card_seats_test.cpp -o /tmp/card_seats && /tmp/card_seats
#include <cstdio>
#include <cstring>
#include <set>
#include <string>

#include "wasm/CardBudget.h"
#include "wasm/CardSeats.h"

using namespace CardSeats;

static int checks = 0, failures = 0;
#define CHECK(c) do { ++checks; if (!(c)) { ++failures; std::printf("FAIL %d: %s\n", __LINE__, #c); } } while (0)

static std::string tag(int n) {
    char s[8];
    std::snprintf(s, sizeof(s), "%04X", n);
    return s;
}

static void seats() {
    Table t;
    CHECK(t.idOf(0) == nullptr && t.idOf(-1) == nullptr && t.idOf(8) == nullptr && t.idOf(1 << 30) == nullptr);
    CHECK(t.sit("") == NOBODY && t.sit(nullptr) == NOBODY && t.sit("12G4") == NOBODY && t.sit("12") == NOBODY);
    for (int i = 0; i < SEATS; ++i) CHECK(t.sit(tag(0x1000 + i).c_str()) == i);
    for (int i = 0; i < SEATS; ++i) CHECK(t.sit(tag(0x1000 + i).c_str()) == i && !std::strcmp(t.idOf(i), tag(0x1000 + i).c_str()));
    // All heard: a ninth has no seat, unless it must, and then not one in use.
    CHECK(t.sit("2000") == NOBODY);
    t.playing(0);
    t.asked(1);
    CHECK(t.sit("2000", true) == 2);
    // Not heard any more: its seat goes, but not that of the console it plays.
    t.look();
    for (int i = 2; i < SEATS; ++i) if (i != 5) t.hear(t.idOf(i));
    CHECK(!t.heard(0) && t.heard(2) && !t.heard(5));
    CHECK(t.sit("3000") == 5 && t.sit("3001") == NOBODY);
    CHECK(!std::strcmp(t.idOf(0), "1000") && !std::strcmp(t.idOf(1), "1001"));
    t.asked(NOBODY);
    CHECK(t.sit("3001") == 1 && t.sit("3002") == NOBODY);
}

static void savedGames() {
    Table a;
    uint8_t head[HEAD_MOST];
    a.sit("AAAA");
    CHECK(a.sit("BEEF") == 1);
    CHECK(a.head(1, head) == HEAD_MOST && a.partner() == NOBODY && a.headBytes() == 0);
    CHECK(head[0] == FORMAT && head[1] == 1 && !std::memcmp(head + 2, "BEEF", 4) && head[6] == NO_NUMBER);

    // Opened again: it has a seat before it is heard, and keeps it after.
    Table b;
    b.readHead(head, sizeof(head));
    const int8_t seat = b.partner();
    CHECK(seat >= 0 && !std::strcmp(b.idOf(seat), "BEEF") && !b.heard(seat));
    for (int i = 0; i < 12; ++i) b.sit(tag(0x4000 + i).c_str(), true);
    CHECK(b.partner() == seat && !std::strcmp(b.idOf(seat), "BEEF"));
    CHECK(b.hear("BEEF") == seat && b.heard(seat));
    b.forget();
    CHECK(b.partner() == NOBODY && b.headBytes() == 0);

    // With nobody, and with a seat that is empty.
    CHECK(a.head(-1, head) == 2 && head[1] == 0 && a.partner() == NOBODY && a.head(7, head) == 2);
    b.readHead(head, 2);
    CHECK(b.partner() == NOBODY && b.headBytes() == 2);

    // What is no head of ours is not taken for one.
    const uint8_t cut[] = {FORMAT, 1, 'B', 'E'}, odd[] = {FORMAT, 1, 'B', 'E', 'X', 'F', 5}, old[] = {0xE1, 0xD7, 1, 2, 3, 4};
    b.readHead(cut, sizeof(cut));
    CHECK(b.partner() == NOBODY && b.headBytes() == 0);
    b.readHead(odd, sizeof(odd));
    CHECK(b.partner() == NOBODY && b.headBytes() == HEAD_MOST);
    b.readHead(old, sizeof(old));
    CHECK(b.partner() == NOBODY && b.headBytes() == 0);
    for (int got : {-2, -1, 0, 1}) { b.readHead(head, got); CHECK(b.headBytes() == 0); }
    const uint8_t many[] = {FORMAT, 255, 'B', 'E', 'E', 'F'};
    b.readHead(many, sizeof(many));
    CHECK(b.partner() == NOBODY && b.headBytes() == 0);
}

/* The numbers a game came by, each with one console. */
static void numbers() {
    Table a;
    a.sit("AAAA");
    a.sit("BEEF");
    CHECK(!a.holds(0, 5) && !a.holdsNumber(5) && !a.holds(0, NO_NUMBER) && !a.holdsNumber(NO_NUMBER - 256));
    a.hold(1, 5);
    CHECK(a.holds(1, 5) && a.holdsNumber(5) && !a.holds(0, 5) && !a.holds(1, 6) && !a.holds(7, 5) && !a.holds(-1, 5));
    for (int n : {-1, 64, 255, 1 << 20}) { a.hold(1, n); CHECK(!a.holds(1, n)); }
    a.hold(5, 7);                       // an empty seat
    CHECK(!a.holdsNumber(7));
    a.drew(9);                          // its own, and then with one seat only
    CHECK(a.holdsNumber(9) && a.holds(0, 9) && !a.holds(1, 9));

    uint8_t head[HEAD_MOST];
    a.head(1, head);
    CHECK(head[6] == 5);
    a.hold(1, 12);
    a.head(1, head);
    CHECK(head[6] == 12);               // the newest with that one
    Table b;
    b.readHead(head, sizeof(head));
    CHECK(b.holds(b.partner(), 12) && !b.holds(b.partner(), 5) && !b.holdsNumber(9));

    for (int n = 20; n < 28; ++n) a.hold(1, n);
    CHECK(!a.holdsNumber(12) && a.holds(1, 20) && a.holds(1, 27));
    a.hold(1, 20);                      // used again, so 21 is the oldest
    a.hold(1, 28);
    CHECK(a.holds(1, 20) && !a.holdsNumber(21));

    // A seat that changes hands takes none of it along.
    Table c;
    for (int i = 0; i < SEATS; ++i) c.sit(tag(0x5000 + i).c_str());
    c.hold(0, 20);
    c.hold(1, 21);
    c.look();
    c.shown(0, 22);
    c.look();
    CHECK(c.sit("6000") == 0 && !c.holds(0, 22) && !c.holdsNumber(22) && !c.holds(0, 20) && !c.holdsNumber(20) && c.holds(1, 21));
}

/* Numbers a game was only shown, and those it uses. */
static void shownAndUsed() {
    uint8_t head[HEAD_MOST];
    /* Two consoles ask each other at once. This one asked under 5, was shown
     * the other's 9, and the game is played under 5: saved, closed, opened. */
    Table a;
    a.sit("BEEF");
    a.hold(0, 5);
    a.shown(0, 9);
    a.head(0, head);
    CHECK(head[6] == 5);
    Table b;
    b.readHead(head, sizeof(head));
    CHECK(b.holds(b.partner(), 5) && !b.holdsNumber(9));
    /* Or it gave way: 9 is used, and 9 is what is saved. */
    CHECK(a.holdsNumber(9));
    a.head(0, head);
    CHECK(head[6] == 9);

    /* Any number of invitations, and the game in play keeps its own. */
    Table c;
    c.sit("BEEF");
    c.sit("A7F3");
    c.hold(0, 5);
    for (int n = 10; n < 60; ++n) {
        c.shown(n & 1, n);
        c.head(0, head);
        CHECK(head[6] == 5);
    }
    CHECK(c.holds(0, 5));

    /* A long time in the lobby: two consoles ask again and again, each time
     * with a new number. Whatever is on the screen can be accepted. */
    Table d;
    d.sit("BEEF");
    d.sit("A7F3");
    for (int n = 0; n < 20; ++n) {
        for (int look = 0; look < 3; ++look) {
            d.shown(0, 2 * n);
            d.shown(1, 2 * n + 1);
            Table one = d, other = d;
            CHECK(one.holdsNumber(2 * n) && other.holds(1, 2 * n + 1));
        }
    }

    /* A saved game whose number was only shown until now: it is used from
     * here on, and no invitation puts it off the list. */
    const uint8_t with5[] = {FORMAT, 1, 'B', 'E', 'E', 'F', 5};
    Table e;
    e.sit("BEEF");
    e.shown(0, 5);
    e.readHead(with5, sizeof(with5));
    for (int n = 10; n < 30; ++n) e.shown(0, n);
    e.head(0, head);
    CHECK(head[6] == 5 && e.holds(0, 5));
    /* One that is used already stays where it is. */
    e.hold(0, 40);
    e.readHead(with5, sizeof(with5));
    e.head(0, head);
    CHECK(head[6] == 40);

    /* A long time in the lobby, however often this console has asked: what
     * all eight others show can be accepted, each of them, and what it asked
     * with itself is still there. */
    for (int own = 0; own <= PAIRS; ++own) {
        Table f;
        for (int i = 0; i < SEATS; ++i) f.sit(tag(0x3000 + i).c_str());
        for (int n = 0; n < own; ++n) f.hold(n & 1, n);
        for (int n = 8; n < 64; ++n) {
            f.shown(n % SEATS, n);
            for (int k = n; k > n - SEATS && k >= 8; --k) {
                Table one = f, other = f;
                CHECK(one.holds(k % SEATS, k) && other.holdsNumber(k));
            }
            /* Its next invitation takes the place of its own last one. */
            if (n >= 16) CHECK(!Table(f).holdsNumber(n - SEATS));
        }
        for (int n = 0; n < own; ++n) CHECK(Table(f).holds(n & 1, n));
        /* One that is accepted takes the place of the oldest asking. */
        CHECK(f.holdsNumber(63) && Table(f).holdsNumber(0) == (own > 0 && own < PAIRS));
        f.head(63 % SEATS, head);
        CHECK(head[6] == 63);
    }
    /* Shown, and nothing was used: what is saved with that seat. */
    Table s;
    s.sit("BEEF");
    s.shown(0, 20);
    s.head(0, head);
    CHECK(head[6] == 20);
    /* Asked for a move or not: that is use as well, and so it is saved. */
    Table u;
    u.sit("BEEF");
    u.hold(0, 5);
    u.hold(0, 9);
    CHECK(u.holds(0, 5));
    u.head(0, head);
    CHECK(head[6] == 5);
    CHECK(u.holdsNumber(9));
    u.head(0, head);
    CHECK(head[6] == 9);
    /* All eight are used: neither the saved game's goes, not used since it was
     * read, nor the last used, but the one after it. */
    Table g;
    g.readHead(with5, sizeof(with5));
    for (int n = 10; n < 10 + PAIRS - 1; ++n) g.hold(0, n);
    g.hold(0, 20);
    CHECK(Table(g).holdsNumber(20) && Table(g).holdsNumber(5) && !Table(g).holdsNumber(10) && Table(g).holdsNumber(16));
    for (int n = 30; n < 50; ++n) g.hold(0, n);
    CHECK(Table(g).holdsNumber(5) && Table(g).holdsNumber(49));
    /* Nor one that was saved here and not read. */
    Table h;
    h.sit("BEEF");
    h.hold(0, 5);
    h.save(0, [](const uint8_t*, uint32_t) { return true; });
    for (int n = 10; n < 30; ++n) h.hold(0, n);
    CHECK(Table(h).holdsNumber(5) && Table(h).holdsNumber(29));
}

/* A card: one file, which may refuse a save, and may refuse it and have it. */
struct Card {
    std::string file;
    bool there = false;
    enum { Takes, Refuses, TakesAndSaysNo } how = Takes;
    bool write(const uint8_t* head, uint32_t n, const char* game) {
        if (how != Refuses) {
            file = std::string(reinterpret_cast<const char*>(head), n) + game;
            there = true;
        }
        return how == Takes;
    }
    int32_t read(uint8_t* to, uint32_t most, uint32_t from) const {
        if (!there) return CardSaves::NOT_THERE;
        uint32_t n = 0;
        for (; n < most && from + n < file.size(); ++n) to[n] = static_cast<uint8_t>(file[from + n]);
        return static_cast<int32_t>(n);
    }
};

/* A save the card does not take: the game still gets its own bytes, all of
 * them and nothing else, and its console is the one in the file. */
static void refusedSaves() {
    for (int before : {-1, 0, 1}) {
        for (int after : {-1, 0, 1}) {
            for (auto how : {Card::Refuses, Card::TakesAndSaysNo, Card::Takes}) {
                Card card;
                Table t;
                t.sit("BEEF");
                t.sit("A7F3");
                t.hold(0, 5);
                t.hold(1, 6);
                const auto read = [&](uint8_t* to, uint32_t most, uint32_t from) { return card.read(to, most, from); };
                CHECK(t.save(before, [&](const uint8_t* h, uint32_t n) { return card.write(h, n, "FIRST GAME"); }));
                CHECK(t.partner() == before);
                card.how = how;
                CHECK(t.save(after, [&](const uint8_t* h, uint32_t n) { return card.write(h, n, "OTHER GAME"); }) == (how == Card::Takes));
                CHECK(t.partner() == (how == Card::Takes ? after : before));
                uint8_t game[32] = {};
                const int32_t got = t.load(game, sizeof(game), read);
                CHECK(got == 10 && !std::memcmp(game, how == Card::Refuses ? "FIRST GAME" : "OTHER GAME", 10));
                CHECK(t.partner() == (how == Card::Refuses ? before : after));
                // And another day.
                Table u;
                CHECK(u.load(game, sizeof(game), read) == 10 && !std::memcmp(game, how == Card::Refuses ? "FIRST GAME" : "OTHER GAME", 10));
            }
        }
    }
    // One that cannot be read just now changes nothing that is known.
    Card card;
    Table t;
    t.sit("BEEF");
    t.save(0, [&](const uint8_t* h, uint32_t n) { return card.write(h, n, "GAME"); });
    uint8_t game[8];
    CHECK(t.load(game, sizeof(game), [](uint8_t*, uint32_t, uint32_t) { return CardSaves::NOT_READ; }) == CardSaves::NOT_READ);
    CHECK(t.partner() == 0);
    // Reading an old game again does not make its number the newest.
    t.hold(0, 5);
    t.save(0, [&](const uint8_t* h, uint32_t n) { return card.write(h, n, "GAME"); });
    t.hold(0, 9);
    t.load(game, sizeof(game), [&](uint8_t* to, uint32_t most, uint32_t from) { return card.read(to, most, from); });
    uint8_t head[HEAD_MOST];
    t.head(0, head);
    CHECK(head[6] == 9);
}

/* A table of more consoles than one, from a later Braino!: the game is there,
 * all of it and nothing else, with the first of them. */
static void savedByALaterOne() {
    for (int consoles = 0; consoles <= SEATS; ++consoles) {
        Card card;
        card.there = true;
        card.file = {static_cast<char>(FORMAT), static_cast<char>(consoles)};
        for (int i = 0; i < consoles; ++i) card.file += tag(0x7000 + i) + static_cast<char>(5 + i);
        card.file += "THE GAME";
        uint8_t game[32] = {};
        Table t;
        CHECK(t.load(game, sizeof(game), [&](uint8_t* to, uint32_t most, uint32_t from) { return card.read(to, most, from); }) == 8);
        CHECK(!std::memcmp(game, "THE GAME", 9));
        /* A count no console writes is no head of ours. */
        card.file += std::string(1500, 'x');
        for (int count = SEATS + 1; count < 256; ++count) {
            card.file[1] = static_cast<char>(count);
            uint8_t none[8];
            CHECK(Table().load(none, sizeof(none), [&](uint8_t* to, uint32_t most, uint32_t from) { return card.read(to, most, from); }) == 0);
        }
        CHECK(consoles ? t.partner() >= 0 && !std::strcmp(t.idOf(t.partner()), "7000") && t.holds(t.partner(), 5) : t.partner() == NOBODY);
    }
}

/* Two consoles that ask each other at once: one of them gives way, and only
 * while it is asking that one. */
static void crossed() {
    for (const auto& two : {std::pair<const char*, const char*>{"0A1B", "0A1C"}, {"FFFF", "0000"}, {"9000", "A000"}}) {
        Table x, y;
        const int8_t theirs = x.sit(two.second), ours = y.sit(two.first);
        CHECK(!x.giveWay(theirs, two.first) && !y.giveWay(ours, two.second));
        x.asked(theirs);
        y.asked(ours);
        CHECK(x.giveWay(theirs, two.first) != y.giveWay(ours, two.second));
        CHECK(!x.giveWay(theirs + 1, two.first) && !x.giveWay(NOBODY, two.first) && !x.giveWay(theirs, ""));
        x.asked(NOBODY);
        CHECK(!x.giveWay(theirs, two.first));
    }
}

static void seeds() {
    std::set<uint32_t> seen;
    for (int s = 0; s < 64; ++s) {
        const uint32_t v = seed(static_cast<uint8_t>(s), "0A1B", "7E09");
        CHECK(v == seed(static_cast<uint8_t>(s), "7E09", "0A1B"));
        seen.insert(v);
        seen.insert(seed(static_cast<uint8_t>(s), "0A1B", "7E0A"));
    }
    CHECK(seen.size() == 128);
    CHECK(seed(1, "", "7E09") == 0 && seed(1, "7E09", nullptr) == 0);
}

/* A game that asks for each thing in a loop for a minute. */
static void budgets() {
    using namespace CardBudget;
    /* The light: never sooner than a third of a second after the last. */
    for (uint32_t start = 0; start < 64; ++start) {
        for (uint32_t step : {1u, 7u, 16u, 100u, 333u, 334u}) {
            Used u;
            uint32_t last = 0, had = 0;
            for (uint32_t ms = start; ms < start + 5000; ms += step) {
                if (!u.take(Light, ms)) continue;
                CHECK(had == 0 || ms - last >= 334);
                last = ms;
                ++had;
            }
            CHECK(had >= 7);
        }
        Used u;
        CHECK(u.take(Light, start) && !u.take(Light, start + 333) && u.take(Light, start + 352));
    }
    for (uint32_t start : {0u, 1u, 0xFFFFF000u}) {
        Used u;
        int had[WHATS] = {};
        for (uint32_t ms = 0; ms < 60000; ++ms) {
            for (int w = 0; w < WHATS; ++w) had[w] += u.take(static_cast<What>(w), start + ms);
        }
        CHECK(had[Cue] >= 16 * 59 && had[Cue] <= 16 * 62);
        CHECK(had[Light] >= 2 * 60 && had[Light] <= 3 * 60);
        CHECK(had[Move] >= 120 && had[Move] <= 240);
    }
    Used u;      // one sort does not use up another
    for (int i = 0; i < 500; ++i) u.take(Cue, 5);
    CHECK(!u.take(Cue, 5) && u.take(Light, 5) && u.take(Move, 5));
    CHECK(u.take(Cue, 1100));
}

int main() {
    seats();
    savedGames();
    numbers();
    shownAndUsed();
    savedByALaterOne();
    refusedSaves();
    crossed();
    seeds();
    budgets();
    if (failures) { std::printf("card_seats: %d of %d FAILED\n", failures, checks); return 1; }
    std::printf("card_seats: all %d good\n", checks);
    return 0;
}
