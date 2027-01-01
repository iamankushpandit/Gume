// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

// Host-side test of what the administrator is told before giving a player a
// game from a card that Braino has not signed (src/wasm/CardSign.h and
// giving() and Told in src/wasm/CardGrant.h): asked once for each exact file,
// never for one approved already, a yes good for that file and no other, and
// a game that cannot be given at all refused rather than asked about.
//
//   g++ -std=c++17 -Wall -Wextra -Isrc test/host/card_sign_test.cpp -o /tmp/card_sign && /tmp/card_sign

#include <cstdio>
#include <cstring>

#include "wasm/CardGrant.h"
#include "wasm/CardSign.h"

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

using CardGrant::giving;
using CardGrant::Room;
using CardGrant::Told;

int main() {
    /* Every case of the decision. */
    for (int approved = 0; approved < 2; ++approved)
        for (int isSigned = 0; isSigned < 2; ++isSigned)
            for (int told = 0; told < 2; ++told) {
                /* No room, or a storage that takes nothing: a yes gets round neither. */
                CHECK(giving(Room::Full, approved, isSigned, told) == Giving::No);
                CHECK(giving(Room::NoStorage, approved, isSigned, told) == Giving::No);
                const bool asks = !approved && !isSigned && !told;
                CHECK(giving(Room::Yes, approved, isSigned, told) == (asks ? Giving::Ask : Giving::Yes));
            }

    uint8_t one[CardGrant::HASH_BYTES], other[CardGrant::HASH_BYTES];
    std::memset(one, 0x11, sizeof(one));
    std::memcpy(other, one, sizeof(one));
    other[CardGrant::HASH_BYTES - 1] ^= 1;      // one bit, in the last byte

    Told t;
    CHECK(t.id()[0] == '\0' && !t.about("snake", one) && !t.yes("snake", one));
    t.answer(true);                             // a yes to nothing is nothing
    CHECK(!t.yes("snake", one) && !t.yes("", one));

    t.ask("snake", one);
    CHECK(std::strcmp(t.id(), "snake") == 0 && t.about("snake", one));
    CHECK(!t.yes("snake", one));                // asked is not answered
    CHECK(!t.about("snake", other) && !t.about("snakes", one) && !t.about("snak", one));
    CHECK(!t.about(nullptr, one) && !t.about("snake", nullptr));

    t.answer(true);
    CHECK(t.yes("snake", one));
    CHECK(!t.yes("snake", other) && !t.yes("maze", one));   // that file, and that game

    t.ask("snake", other);                      // a new question forgets the last yes
    CHECK(!t.yes("snake", one) && !t.yes("snake", other));
    t.answer(false);
    CHECK(t.id()[0] == '\0' && !t.about("snake", other) && !t.yes("snake", other));

    t.ask("snake", nullptr);                    // a file with no hash is never asked about
    CHECK(t.id()[0] == '\0');

    /* The words: the two states are told apart, and the warning says each of
     * the three things the administrator answers for. */
    using CardSign::Mark;
    CHECK(std::strcmp(CardSign::words(Mark::Braino), "Signed by Braino") == 0);
    CHECK(std::strcmp(CardSign::words(Mark::NotSigned), "Not signed by Braino") == 0);
    CHECK(std::strstr(CardSign::warning(), "Not signed by Braino") != nullptr);
    CHECK(std::strstr(CardSign::warning(), "where it came from") != nullptr);
    CHECK(std::strstr(CardSign::warning(), "this console") != nullptr);
    CHECK(std::strstr(CardSign::warning(), "own risk") != nullptr);

    std::printf("card_sign_test: %d checks, %d failures\n", checks, failures);
    return failures ? 1 : 0;
}
