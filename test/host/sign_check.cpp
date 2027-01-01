// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

// The real check of a card game's signature, with the console's own code and
// its own Mbed TLS (src/wasm/SignCheck.cpp, CardSign.h and CardGame.h). Not a
// *_test.cpp, because it needs that library: host/CMakeLists.txt builds it in
// a PC test build with card games on, and tools/check_card_sign.py runs it.
//
//   sign_check                        published vectors, good, bad and malformed
//   sign_check <id> < game.txt        what the console makes of that listing:
//                                     signed, not-signed, wrong or refused
//
// Its keys are test/host/keys/: the published example of RFC 6979 A.2.5, as
// number 7 and, retired, as number 8. No Braino key is here, and none was made for it.

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <initializer_list>

#include <mbedtls/sha256.h>

#include "wasm/SignCheck.h"

using CardSign::Held;
using CardSign::Mark;

using CardSign::KEYS;
static const char* const POINT = CardSign::EXAMPLE;

/* Every calloc() of this program comes here (the linker's --wrap, set in
 * host/CMakeLists.txt), so that memory can run out at any of them. */
static long allocations = 0, failFrom = 0, failUpTo = 0;
extern "C" void* __real_calloc(size_t n, size_t size);
extern "C" void* __wrap_calloc(size_t n, size_t size);
extern "C" void* __wrap_calloc(size_t n, size_t size) {
    ++allocations;
    return allocations >= failFrom && allocations <= failUpTo ? nullptr : __real_calloc(n, size);
}

/* A good signature with each allocation failing in turn, that one alone and
 * that one and all after it: signed or not known, never changed. */
static int withoutMemory(const uint8_t (&hash)[32], const uint8_t (&key)[65], const uint8_t (&signature)[64]) {
    allocations = 0;
    const bool good = SignCheck::holds(hash, key, signature) == Held::Yes;
    const long all = allocations;
    int failures = good && all > 0 ? 0 : 1, unknown = 0;
    for (long at = 1; at <= all; ++at) {
        for (const long upTo : {at, all}) {
            allocations = 0;
            failFrom = at;
            failUpTo = upTo;
            const Held held = SignCheck::holds(hash, key, signature);
            failFrom = failUpTo = 0;
            unknown += held == Held::CouldNot;
            if (held == Held::No) {
                std::printf("FAILED called changed with allocation %ld of %ld failing\n", at, all);
                ++failures;
            }
        }
    }
    if (unknown == 0) ++failures;    // nothing ran out: this tried nothing
    std::printf("sign_check: %ld allocations, each failing in turn: %d times not known, %d failures\n", all, unknown,
                failures);
    return failures;
}

static int vectors() {
    struct Case { const char* text; const char* r; const char* s; Held want; };
    static const char* const ZERO = "0000000000000000000000000000000000000000000000000000000000000000";
    static const char* const ONE = "0000000000000000000000000000000000000000000000000000000000000001";
    static const char* const ORDER = "ffffffff00000000ffffffffffffffffbce6faada7179e84f3b9cac2fc632551";
    static const char* const MOST = "ffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffff";
    static const char* const R = "efd48b2aacb6a8fd1140dd9cd45e81d69d2c877b56aaf991c34d0ea84eaf3716";
    static const char* const S = "f7cb1c942d657c41d436c7a1b6e29f65f3e900dbb9aff4064dc4ab2f843acda8";
    static const Case cases[] = {
        {"sample", R, S, Held::Yes},
        {"test", "f1abb023518351cd71d881567b1ea663ed3efcf6c5132b354f28d3b0b7d38367",
         "019f4113742a2b14bd25926b49c649155f267e60d3814b4c0cc84250e46f0083", Held::Yes},
        {"test", R, S, Held::No},           {"sample", S, R, Held::No},
        {"sample", ZERO, S, Held::No},      {"sample", R, ZERO, Held::No},
        {"sample", ZERO, ZERO, Held::No},   {"sample", ONE, ONE, Held::No},
        {"sample", ORDER, S, Held::No},     {"sample", R, ORDER, Held::No},
        {"sample", MOST, S, Held::No},      {"sample", R, MOST, Held::No},
        {"sample", MOST, MOST, Held::No},
    };
    int failures = 0, tried = 0;
    uint8_t key[65], signature[64], hash[32];
    CardSign::unhex(POINT, 130, key, 65);
    for (const Case& c : cases) {
        mbedtls_sha256(reinterpret_cast<const unsigned char*>(c.text), std::strlen(c.text), hash, 0);
        const bool read = CardSign::unhex(c.r, 64, signature, 32) && CardSign::unhex(c.s, 64, signature + 32, 32);
        ++tried;
        if (!read || SignCheck::holds(hash, key, signature) != c.want) {
            std::printf("FAILED vector %d\n", tried);
            ++failures;
        }
    }
    /* A key of ours that is no point of the curve, and one that is not written
     * as one: that says nothing of the game. */
    mbedtls_sha256(reinterpret_cast<const unsigned char*>("sample"), 6, hash, 0);
    CardSign::unhex(R, 64, signature, 32);
    CardSign::unhex(S, 64, signature + 32, 32);
    for (size_t at : {size_t(0), size_t(1), size_t(64)}) {
        uint8_t broken[65];
        std::memcpy(broken, key, sizeof(key));
        broken[at] ^= 1;
        ++tried;
        if (SignCheck::holds(hash, broken, signature) != Held::CouldNot) {
            std::printf("FAILED key with byte %u changed\n", static_cast<unsigned>(at));
            ++failures;
        }
    }
    failures += withoutMemory(hash, key, signature);
    std::printf("sign_check: %d vectors, %d failures\n", tried, failures);
    return failures ? 1 : 0;
}

int main(int argc, char** argv) {
    if (argc < 2) return vectors();
    /* As WasmFiles::describe() does it. */
    char said[CardSign::PREFIX_BYTES + CardGame::LISTING_MAX + 1];
    char* const text = said + CardSign::PREFIX_BYTES;
    const size_t len = std::fread(text, 1, CardGame::LISTING_MAX + 1, stdin);
    CardGame::Listing listing;
    if (CardGame::parse(text, len, argv[1], listing) != CardGame::Verdict::Ok) {
        std::puts("refused");
        return 0;
    }
    const Mark mark = CardSign::judge(listing, text, KEYS, CardSign::KEYS_MAX,
        [&said](size_t bytes, const uint8_t(&point)[65], const uint8_t(&signature)[64]) {
            std::memcpy(said, CardSign::PREFIX, CardSign::PREFIX_BYTES);
            uint8_t hash[32];
            mbedtls_sha256(reinterpret_cast<const unsigned char*>(said), CardSign::PREFIX_BYTES + bytes, hash, 0);
            return SignCheck::holds(hash, point, signature);
        });
    std::puts(mark == Mark::Braino ? "signed" : mark == Mark::Wrong ? "wrong" : "not-signed");
    return 0;
}
