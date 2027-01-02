// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

// Host-side test of the signatures a Linux or Android console keeps the
// answer to (host/src/HostKeptSigns.h): checked once however often the card
// is looked at, checked again when one bit of what was signed, the signature
// or the key differs, and never kept when there was no answer.
//
//   g++ -std=c++17 -Wall -Wextra -Isrc -Ihost/src test/host/kept_signs_test.cpp -o /tmp/kept_signs && /tmp/kept_signs

#include <cstdio>
#include <initializer_list>

#include "HostKeptSigns.h"

using CardSign::Held;

static int checks = 0, failures = 0;
#define CHECK(cond)                                               \
    do {                                                          \
        ++checks;                                                 \
        if (!(cond)) {                                            \
            std::printf("FAILED line %d: %s\n", __LINE__, #cond); \
            ++failures;                                           \
        }                                                         \
    } while (0)

int main() {
    HostKeptSigns kept;
    int asked = 0;
    Held says = Held::Yes;
    uint8_t hash[32] = {1}, point[65] = {4}, signature[64] = {9};
    auto ask = [&] {
        return kept.ask(hash, point, signature, [&](const uint8_t (&)[32], const uint8_t (&)[65], const uint8_t (&)[64]) {
            ++asked;
            return says;
        });
    };
    CHECK(ask() == Held::Yes && asked == 1);
    for (int look = 0; look < 1000; ++look) ask();
    CHECK(asked == 1);

    /* One bit anywhere is another question, and the first is still known. */
    says = Held::No;
    for (uint8_t* byte : {&hash[0], &hash[31], &point[0], &point[64], &signature[0], &signature[63]}) {
        const int before = asked;
        *byte ^= 1;
        CHECK(ask() == Held::No && asked == before + 1);
        CHECK(ask() == Held::No && asked == before + 1);
        *byte ^= 1;
        CHECK(ask() == Held::Yes && asked == before + 1);
    }

    /* No answer is asked for again, and the one that comes then is kept. */
    hash[5] = 77;
    says = Held::CouldNot;
    int before = asked;
    CHECK(ask() == Held::CouldNot && ask() == Held::CouldNot && asked == before + 2);
    says = Held::Yes;
    CHECK(ask() == Held::Yes && ask() == Held::Yes && asked == before + 3);

    /* More than there is room for: the oldest goes, and no answer is mixed up. */
    for (uint8_t i = 0; i < 3 * HostKeptSigns::MOST; ++i) {
        hash[6] = static_cast<uint8_t>(i + 1);
        says = i % 2 ? Held::Yes : Held::No;
        CHECK(ask() == says);
    }
    before = asked;
    for (uint8_t i = 2 * HostKeptSigns::MOST; i < 3 * HostKeptSigns::MOST; ++i) {
        hash[6] = static_cast<uint8_t>(i + 1);
        says = Held::CouldNot;    // would show if it were asked
        CHECK(ask() == (i % 2 ? Held::Yes : Held::No));
    }
    CHECK(asked == before);

    std::printf("kept_signs_test: %d checks, %d failures\n", checks, failures);
    return failures ? 1 : 0;
}
