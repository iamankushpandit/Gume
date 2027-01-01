// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#pragma once

/* WHO SIGNED A GAME FROM A CARD, AND WHAT IS SAID OF IT (the owner's decision,
 * 2027-01-01): warn, never block. A game without Braino's signature plays like
 * any other once the administrator gives it. They are told first, and not
 * again for that exact file while some player has it (CardGrant::giving()),
 * and Expansions goes on saying it. A player is never told: what a game is
 * good for is the administrator's to answer, so to anybody else a game
 * refused for its signature says forPlayer().
 *
 * WHAT A SIGNATURE IS. The last line of game.txt is `signature = 1 <128 hex>`:
 * 1 is the kind, and the digits are r and s of an ECDSA P-256 signature over
 * the SHA-256 of PREFIX followed by every byte of game.txt before that line,
 * exactly as they lie on the card. So nothing in the listing can be changed
 * under it, and the listing's own sha256 line, which has to be there, ties
 * the game's file to it. tools/card_sign.py writes one and checks one.
 *
 * WHAT BECOMES OF IT, in judge() and refuses() and nowhere else:
 *   no signature, a kind this console does not know, a key it does not know
 *   or that was retired                          -- not signed, never an error;
 *   one of Braino's keys, and it holds           -- signed;
 *   one of Braino's keys, and it does not hold   -- Wrong: refused, in words.
 *
 * Pure, and held by test/host/card_sign_test.cpp. */

#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include "ui/Lang.h"
#include "wasm/CardGame.h"
#include "wasm/CardKeys.h"

namespace CardSign {

enum class Mark : uint8_t {
    NotSigned,   // no signature, or one of a kind this console does not know
    Braino,      // signed with one of Braino's keys, and nothing changed since
    Wrong,       // names one of Braino's keys, and the signature does not hold
};

/* What the library says of a signature (SignCheck.h). */
enum class Held : uint8_t { No, Yes, CouldNot };

/* THE POLICY FOR A WRONG ONE, in this one place: the game is refused, with
 * words (CardGame::Verdict::BadSignature). False makes it a game that is not
 * signed, which the administrator is asked about like any other. */
constexpr bool refuses(Mark m) { return m == Mark::Wrong; }

/* What is hashed before the listing's bytes, so that a signature made for
 * anything else can never pass for a card game's. */
constexpr char PREFIX[] = "braino-card-game-1\n";
constexpr size_t PREFIX_BYTES = sizeof(PREFIX) - 1;

/* 2 * `n` lower-case hex digits into `n` bytes. */
inline bool unhex(const char* hex, size_t digits, uint8_t* out, size_t n) {
    if (hex == nullptr || digits != 2 * n) return false;
    for (size_t i = 0; i < digits; ++i) {
        const char c = hex[i];
        const int v = c >= '0' && c <= '9' ? c - '0' : c >= 'a' && c <= 'f' ? c - 'a' + 10 : -1;
        if (v < 0) return false;
        out[i / 2] = static_cast<uint8_t>(i % 2 == 0 ? v << 4 : out[i / 2] | v);
    }
    return true;
}

/* The key `publisher = braino-<n>` names, or nullptr: none such, or retired. */
inline const Key* keyOf(const char* publisher, const Key* keys, size_t count) {
    constexpr char BRAINO[] = "braino-";
    constexpr size_t N = sizeof(BRAINO) - 1;
    if (strncmp(publisher, BRAINO, N) != 0) return nullptr;
    const size_t digits = strlen(publisher + N);
    uint32_t number = 0;
    if (digits == 0 || digits > 3 || publisher[N] == '0') return nullptr;
    for (size_t i = 0; i < digits; ++i) {
        const char c = publisher[N + i];
        if (c < '0' || c > '9') return nullptr;
        number = number * 10 + static_cast<uint32_t>(c - '0');
    }
    for (size_t i = 0; i < count; ++i) {
        if (keys[i].number == number) return keys[i].use == Use::Signs ? &keys[i] : nullptr;
    }
    return nullptr;
}

/* What the listing's signature is worth. `text` is what CardGame::parse() just
 * read into `listing` and took. `holds(signedBytes, point, signature)` hashes
 * PREFIX and that many bytes of `text`, and checks. */
template <typename Holds>
Mark judge(const CardGame::Listing& listing, const char* text, const Key* keys, size_t count, Holds holds) {
    if (listing.signatures == 0) return Mark::NotSigned;
    const char* value = text + listing.signatureAt;
    size_t n = listing.signatureLen, kind = 0;
    while (kind < n && value[kind] != ' ') ++kind;
    if (kind != 1 || value[0] != '1') return Mark::NotSigned;      // a kind for a later console
    const Key* key = keyOf(listing.publisher, keys, count);
    if (key == nullptr) return Mark::NotSigned;
    /* From here on it says it is Braino's, so it has to be right in full. */
    uint8_t point[65], signature[64];
    const bool whole = listing.signatures == 1 && listing.publishers == 1 && listing.hashes == 1 &&
                       listing.signatureLast && n > 2 && unhex(value + 2, n - 2, signature, sizeof(signature)) &&
                       unhex(key->point, strlen(key->point), point, sizeof(point));
    if (!whole) return Mark::Wrong;
    switch (holds(static_cast<size_t>(listing.signedBytes), point, signature)) {
        case Held::Yes: return Mark::Braino;
        case Held::CouldNot: return Mark::NotSigned;    // nothing is known: never called a changed one
        default: return Mark::Wrong;
    }
}

/* English; a screen draws them through Lang::tr(). */
constexpr const char* words(Mark m) {
    if (m == Mark::Wrong) return Lang::key("Changed after it was signed");
    return m == Mark::Braino ? Lang::key("Signed by Braino") : Lang::key("Not signed by Braino");
}

/* What anybody but the administrator reads of a game refused for its
 * signature, under the words that it cannot be played. */
constexpr const char* forPlayer() { return Lang::key("Ask the administrator."); }

/* What the administrator reads before giving a game that is not signed. */
constexpr const char* warning() {
    return Lang::key("Not signed by Braino. Give it only if you trust where it came from. "
                     "It may not run well on this console. You do this at your own risk.");
}

}  // namespace CardSign
