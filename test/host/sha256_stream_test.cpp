// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

// Host-side test of the SHA-256 the PC and handheld builds carry
// (host/src/HostSha256.cpp), one shot and a piece at a time. Card-game
// discovery on Linux hashes a game's file a piece at a time, and an
// approval is only as good as that hash (src/wasm/CardGrant.h): a piece
// that crossed a 64-byte block wrongly would make every file look changed,
// or worse, two files look the same. Checked against FIPS 180-4's own
// vectors, in every piece size that meets a block edge differently.
//
//   g++ -std=c++17 -Wall -Wextra -Ihost/shim test/host/sha256_stream_test.cpp host/src/HostSha256.cpp -o /tmp/sha256_stream && /tmp/sha256_stream

#include <cstdio>
#include <cstring>
#include <string>

#include <mbedtls/sha256.h>

static int checks = 0;
static int failures = 0;

#define CHECK(cond)                                                     \
    do {                                                                \
        ++checks;                                                       \
        if (!(cond)) {                                                  \
            std::printf("FAILED line %d: %s\n", __LINE__, #cond);       \
            ++failures;                                                 \
        }                                                               \
    } while (0)

static std::string hex(const unsigned char* d) {
    char out[65];
    for (int i = 0; i < 32; ++i) std::snprintf(out + 2 * i, 3, "%02x", d[i]);
    return out;
}

static std::string oneShot(const std::string& s) {
    unsigned char d[32];
    mbedtls_sha256(reinterpret_cast<const unsigned char*>(s.data()), s.size(), d, 0);
    return hex(d);
}

static std::string pieces(const std::string& s, size_t piece) {
    mbedtls_sha256_context c;
    mbedtls_sha256_init(&c);
    if (mbedtls_sha256_starts_ret(&c, 0) != 0) return "starts failed";
    for (size_t at = 0; at < s.size(); at += piece) {
        const size_t n = s.size() - at < piece ? s.size() - at : piece;
        mbedtls_sha256_update_ret(&c, reinterpret_cast<const unsigned char*>(s.data()) + at, n);
    }
    unsigned char d[32];
    mbedtls_sha256_finish_ret(&c, d);
    mbedtls_sha256_free(&c);
    return hex(d);
}

int main() {
    struct Vector {
        std::string text;
        const char* sha;
    };
    const Vector vectors[] = {
        {"", "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855"},
        {"abc", "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad"},
        {"abcdbcdecdefdefgefghfghighijhijkijkljklmklmnlmnomnopnopq",
         "248d6a61d20638b8e5c026930c3e6039a33ce45964ff2167f6ecedd419db06c1"},
        {std::string(1000000, 'a'), "cdc76e5c9914fb9281a1c7e284d73e67f1809a48a497200e046d39ccc7112cd0"},
    };
    const size_t sizes[] = {1, 3, 55, 56, 63, 64, 65, 127, 256, 4096, 1000000};
    for (const Vector& v : vectors) {
        CHECK(oneShot(v.text) == v.sha);
        for (size_t piece : sizes) {
            const std::string got = pieces(v.text, piece);
            if (got != v.sha) std::printf("  %zu bytes in pieces of %zu: %s\n", v.text.size(), piece, got.c_str());
            CHECK(got == v.sha);
        }
    }

    /* Every length round the padding's edge, one shot against pieces. */
    std::string grow;
    for (int n = 0; n < 200; ++n) {
        CHECK(pieces(grow, 7) == oneShot(grow));
        CHECK(pieces(grow, 64) == oneShot(grow));
        grow.push_back(static_cast<char>('a' + n % 26));
    }

    /* SHA-224 is never asked for, and is refused rather than miscomputed. */
    mbedtls_sha256_context c;
    mbedtls_sha256_init(&c);
    CHECK(mbedtls_sha256_starts_ret(&c, 1) != 0);
    mbedtls_sha256_free(&c);

    std::printf("%d checks, %d failures\n", checks, failures);
    return failures == 0 ? 0 : 1;
}
