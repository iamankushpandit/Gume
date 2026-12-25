// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

// Host-side test of when an ESP32 board lists its card again
// (src/wasm/CardLook.h): a card put in, taken out or changed for another,
// a game copied over another on the same card, and a change of who may read
// it -- and never for a card left alone. That a listing cut short, by a card
// pulled or in bad contact while it was read, is made again. And that "Reading the card" is
// said only for a card that went into an empty slot.
//
//   g++ -std=c++17 -Wall -Wextra -Isrc test/host/card_look_test.cpp -o /tmp/card_look && /tmp/card_look

#include <cstdio>
#include <cstring>

#include "wasm/CardLook.h"

#define CHECK(cond)                                                     \
    do {                                                                \
        ++checks;                                                       \
        if (!(cond)) {                                                  \
            std::printf("FAILED line %d: %s\n", __LINE__, #cond);       \
            ++failures;                                                 \
        }                                                               \
    } while (0)

static int checks = 0;
static int failures = 0;

using CardLook::arrived;
using CardLook::listAgain;
using CardLook::Print;
using CardLook::readWhole;
using CardLook::Seen;

struct GameOnCard {
    const char* id;
    uint32_t wasmBytes, wasmTime;
    const char* listing;
    uint32_t listingTime;
};

/* As WasmFilesEsp32.cpp takes one, the listing in pieces of `piece`. */
static uint32_t printOf(const GameOnCard* games, int n, size_t piece = 128) {
    Print p;
    for (int i = 0; i < n; ++i) {
        const size_t len = std::strlen(games[i].listing);
        p.game(games[i].id);
        p.file(games[i].wasmBytes, games[i].wasmTime);
        p.file(static_cast<uint32_t>(len), games[i].listingTime);
        for (size_t at = 0; at < len; at += piece) {
            p.text(reinterpret_cast<const uint8_t*>(games[i].listing) + at, len - at < piece ? len - at : piece);
        }
    }
    return p.value();
}

static Seen look(bool card, uint32_t print, uint32_t readers = 1) {
    Seen s;
    s.looked = true;
    s.card = card;
    s.readers = readers;
    s.print = print;
    return s;
}

int main() {
    const GameOnCard card[] = {{"ants", 9000, 100, "title=Ants sha256=aa", 100},
                               {"tapsquare", 4000, 200, "title=Tap sha256=bb", 200}};
    const uint32_t print = printOf(card, 2);
    const Seen in = look(true, print);
    const Seen out = look(false, 0);

    /* The first look lists whatever it finds, and says nothing. */
    CHECK(listAgain(Seen{}, in) && !arrived(Seen{}, in));
    CHECK(listAgain(Seen{}, out) && !arrived(Seen{}, out));

    /* A card left alone, and an empty slot, are listed once. */
    CHECK(!listAgain(in, in));
    CHECK(!listAgain(out, out));
    CHECK(printOf(card, 2, 7) == print);   // however the listing was read

    /* In and out. */
    CHECK(listAgain(out, in) && arrived(out, in));
    CHECK(listAgain(in, out) && !arrived(in, out));

    /* An empty card, or one with no games, going in is still an arrival. */
    CHECK(listAgain(out, look(true, printOf(card, 0))) && arrived(out, look(true, printOf(card, 0))));

    /* Another card between two looks: listed again, with no "Reading". */
    const GameOnCard others[] = {{"bees", 9000, 100, "title=Ants sha256=aa", 100},
                                 {"tapsquare", 4000, 200, "title=Tap sha256=bb", 200}};
    const Seen swapped = look(true, printOf(others, 2));
    CHECK(listAgain(in, swapped) && !arrived(in, swapped));
    CHECK(listAgain(in, look(true, printOf(card, 1))));   // a game fewer
    CHECK(listAgain(in, look(true, printOf(card, 0))));   // a card with none

    /* Another file under the same id: by size, by time, by its listing. */
    GameOnCard changed[2] = {card[0], card[1]};
    changed[1].wasmBytes = 4001;
    CHECK(listAgain(in, look(true, printOf(changed, 2))));
    changed[1] = card[1];
    changed[1].wasmTime = 201;
    CHECK(listAgain(in, look(true, printOf(changed, 2))));
    changed[1] = card[1];
    changed[1].listingTime = 201;
    CHECK(listAgain(in, look(true, printOf(changed, 2))));
    /* Two releases' zips: the same sizes and the zip's one fixed date, and
     * only the SHA-256 in the listing differs. */
    changed[1] = card[1];
    changed[1].listing = "title=Tap sha256=bc";
    CHECK(listAgain(in, look(true, printOf(changed, 2))));

    /* A listing cut short: the card gone when the listing mounted it, gone
     * or another one afterwards. The same card back by the next look has the
     * print it had, and is listed again all the same -- and not announced as
     * a card that arrived. */
    CHECK(readWhole(in, true, in));
    CHECK(!readWhole(in, false, in));
    CHECK(!readWhole(in, true, out));
    CHECK(!readWhole(in, true, swapped));
    Seen cut = in;
    cut.whole = readWhole(in, true, out);
    CHECK(listAgain(cut, in) && !arrived(cut, in));
    /* An empty slot, and a card that went in while it was listed. */
    CHECK(readWhole(out, false, out));
    CHECK(!readWhole(out, true, out));
    Seen late = out;
    late.whole = readWhole(out, true, out);
    CHECK(listAgain(late, in) && arrived(late, in));

    /* Names do not run into each other. */
    Print a, b;
    a.game("ab");
    a.game("c");
    b.game("a");
    b.game("bc");
    CHECK(a.value() != b.value());

    /* Another reader: the administrator came, or went. No arrival. */
    CHECK(listAgain(in, look(true, print, 2)) && !arrived(in, look(true, print, 2)));

    std::printf("card_look: %d checks, %d failed\n", checks, failures);
    return failures ? 1 : 0;
}
