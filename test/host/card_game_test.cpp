// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

// Host-side test of a card game's listing (src/wasm/CardGame.h): what a
// game.txt must say, what refuses it and why, and the name of the file a
// console's player keeps on the card.
//
//   g++ -std=c++17 -Wall -Wextra -Isrc test/host/card_game_test.cpp -o /tmp/card_game && /tmp/card_game

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>

#include "wasm/CardGame.h"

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

using namespace CardGame;

static Verdict read(const std::string& text, const char* folder, Listing& out) {
    return parse(text.data(), text.size(), folder, out);
}

int main() {
    const std::string hash(64, 'a');
    const std::string good =
        "# a card game\n"
        "format = 1\r\n"
        "api=1\n"
        "id = flags\n"
        "title = Flags\n"
        "subtitle =   Flags of the world.  \n"
        "blurb = Name the country from its flag.\n"
        "needs = colour drawing\n"
        "better-with = nearby colour holograms\n"
        "memory = 64\n"
        "version = 3\n"
        "sha256 = " + hash + "\n"
        "publisher = 0123abcd\n"
        "signature = ff00\n"
        "\n"
        "later-key = something a later console reads\n";
    Listing l;
    CHECK(read(good, "flags", l) == Verdict::Ok);
    CHECK(l.format == 1 && l.api == 1);
    CHECK(std::strcmp(l.id, "flags") == 0);
    CHECK(std::strcmp(l.title, "Flags") == 0);
    CHECK(std::strcmp(l.subtitle, "Flags of the world.") == 0);
    CHECK(l.needs == (PlayAbilities::COLOUR | PlayAbilities::DRAWING));
    /* Better-with: the unknown word is passed over, a need is not repeated. */
    CHECK(l.betterWith == PlayAbilities::NEARBY && playsNearby(l));
    CHECK(l.memoryKb == 64);
    CHECK(l.version == 3);
    CHECK(hash == l.sha256);
    CHECK(std::strcmp(l.publisher, "0123abcd") == 0);
    CHECK(l.signatures == 1 && l.publishers == 1 && l.hashes == 1);
    CHECK(good.compare(l.signedBytes, 12, "signature = ") == 0);        // what was signed ends there
    CHECK(good.compare(l.signatureAt, l.signatureLen, "ff00") == 0);
    CHECK(!l.signatureLast);                                            // two lines stand after it
    CHECK(why(Verdict::Ok)[0] == '\0');
    /* parse() never answers WrongFile -- it cannot see the file; discovery
     * does, once it has hashed it -- but a refusal still says why. */
    CHECK(why(Verdict::WrongFile)[0] != '\0');

    /* The least a listing may say. */
    Listing m;
    CHECK(read("format = 1\nid = a\ntitle = A\n", "a", m) == Verdict::Ok);
    CHECK(!playsNearby(m));
    CHECK(m.needs == 0 && m.betterWith == 0 && m.memoryKb == MEMORY_DEFAULT_KB);
    CHECK(m.version == 0);   // none stated: none is shown
    CHECK(m.sha256[0] == '\0' && m.signatures == 0);
    CHECK(read("format = 1\nid = a\ntitle = A", nullptr, m) == Verdict::Ok);

    /* Each refusal, and that it has words to show. */
    struct Case {
        const char* text;
        const char* folder;
        Verdict want;
    };
    const Case cases[] = {
        {"id = a\ntitle = A\n", "a", Verdict::NoFormat},
        {"format = 0\nid = a\ntitle = A\n", "a", Verdict::NoFormat},
        {"format = 2\nid = a\ntitle = A\n", "a", Verdict::NewerFormat},
        {"format = 1\napi = 9\nid = a\ntitle = A\n", "a", Verdict::NewerApi},
        {"format = 1\ntitle = A\n", "a", Verdict::BadId},
        {"format = 1\nid = Flags\ntitle = A\n", "Flags", Verdict::BadId},
        {"format = 1\nid = ../x\ntitle = A\n", "x", Verdict::BadId},
        {"format = 1\nid = abcdefghijklmnop\ntitle = A\n", "abcdefghijklmnop", Verdict::BadId},
        {"format = 1\nid = a\ntitle = A\n", "b", Verdict::WrongFolder},
        {"format = 1\nid = a\n", "a", Verdict::NoTitle},
        {"format = 1\nid = a\ntitle = A\nneeds = colour smell\n", "a", Verdict::UnknownNeed},
        {"format = 1\nid = a\ntitle = A\nsha256 = abc\n", "a", Verdict::BadHash},
        {"format = 1\nid = a\ntitle = A\nthis is not a line\n", "a", Verdict::BadLine},
        {"format = 1\nid = a\ntitle = A\nmemory = lots\n", "a", Verdict::BadLine},
        {"format = 1\nid = a\ntitle = A\nversion = 0\n", "a", Verdict::BadLine},
        {"format = 1\nid = a\ntitle = A\nversion = 256\n", "a", Verdict::BadLine},
        {"format = 1\nid = a\ntitle = A\nversion = two\n", "a", Verdict::BadLine},
    };
    for (const Case& c : cases) {
        Listing x;
        const Verdict got = read(c.text, c.folder, x);
        CHECK(got == c.want);
        CHECK(why(got)[0] != '\0');
    }
    const std::string upper = "format = 1\nid = a\ntitle = A\nsha256 = " + std::string(64, 'A') + "\n";
    CHECK(read(upper, "a", l) == Verdict::BadHash);
    CHECK(read(std::string(LISTING_MAX + 1, '#'), "a", l) == Verdict::TooLong);

    /* A title too long for its field is cut, not refused. */
    CHECK(read("format = 1\nid = a\ntitle = " + std::string(60, 'T') + "\n", "a", l) == Verdict::Ok);
    CHECK(std::strlen(l.title) == sizeof(l.title) - 1);

    /* Ids. */
    CHECK(validId("flags") && validId("a1") && validId("abcdefghijklmno"));
    CHECK(!validId("") && !validId(nullptr) && !validId("a b") && !validId("a/b") && !validId(".."));

    /* A player's file: the console's generated id and the number the
     * console drew for that player, never a name and never the slot. */
    char name[32];
    CHECK(saveName(name, sizeof(name), "R28T-9F3A2C71", 0x2b07, 's'));
    CHECK(std::strcmp(name, "R28T-9F3A2C71-2b07s.sav") == 0);
    CHECK(saveName(name, sizeof(name), "R28T-9F3A2C71", 1, '3'));
    CHECK(std::strcmp(name, "R28T-9F3A2C71-00013.sav") == 0);
    CHECK(saveName(name, sizeof(name), "R28T-9F3A2C71", 0xffff, '0'));
    CHECK(std::strcmp(name, "R28T-9F3A2C71-ffff0.sav") == 0);
    /* The console's own: no player in it. */
    CHECK(saveName(name, sizeof(name), "R28T-9F3A2C71", 0x2b07, 'c'));
    CHECK(std::strcmp(name, "R28T-9F3A2C71-c.sav") == 0);
    CHECK(saveName(name, sizeof(name), "R28T-9F3A2C71", 0, 'c'));
    /* Nobody's file: Guest has no number. */
    CHECK(!saveName(name, sizeof(name), "R28T-9F3A2C71", 0, 's'));
    CHECK(!saveName(name, 12, "R28T-9F3A2C71", 2, 's'));
    CHECK(!saveName(name, 23, "R28T-9F3A2C71", 2, 's'));
    CHECK(saveName(name, 24, "R28T-9F3A2C71", 2, 's'));
    CHECK(!saveName(name, sizeof(name), "", 1, 's'));
    CHECK(!saveName(name, sizeof(name), "../../etc", 1, 's'));
    CHECK(!saveName(name, sizeof(name), nullptr, 1, 's'));
    CHECK(!saveName(name, sizeof(name), "R28T-9F3A2C71", 1, '/'));
    CHECK(!saveName(name, sizeof(name), "R28T-9F3A2C71", 1, '.'));

    std::printf("card_game_test: %d checks, %d failures\n", checks, failures);
    return failures == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}
