// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

/* SHA-256 (FIPS 180-4), for the mbedtls calls the firmware makes: the
 * one-shot mbedtls_sha256(), which turns the device-id seed into an id
 * nobody can reverse and checks a card game as it loads, and the same a
 * piece at a time, which discovery hashes a card game's file with. Written
 * from the specification; checked against the standard "abc" test vector
 * when the host starts (see HostMain.cpp). */

#include <mbedtls/sha256.h>

#include <cstdint>
#include <cstring>

namespace {

constexpr uint32_t K[64] = {
    0x428a2f98, 0x71374491, 0xb5c0fbcf, 0xe9b5dba5, 0x3956c25b, 0x59f111f1, 0x923f82a4, 0xab1c5ed5,
    0xd807aa98, 0x12835b01, 0x243185be, 0x550c7dc3, 0x72be5d74, 0x80deb1fe, 0x9bdc06a7, 0xc19bf174,
    0xe49b69c1, 0xefbe4786, 0x0fc19dc6, 0x240ca1cc, 0x2de92c6f, 0x4a7484aa, 0x5cb0a9dc, 0x76f988da,
    0x983e5152, 0xa831c66d, 0xb00327c8, 0xbf597fc7, 0xc6e00bf3, 0xd5a79147, 0x06ca6351, 0x14292967,
    0x27b70a85, 0x2e1b2138, 0x4d2c6dfc, 0x53380d13, 0x650a7354, 0x766a0abb, 0x81c2c92e, 0x92722c85,
    0xa2bfe8a1, 0xa81a664b, 0xc24b8b70, 0xc76c51a3, 0xd192e819, 0xd6990624, 0xf40e3585, 0x106aa070,
    0x19a4c116, 0x1e376c08, 0x2748774c, 0x34b0bcb5, 0x391c0cb3, 0x4ed8aa4a, 0x5b9cca4f, 0x682e6ff3,
    0x748f82ee, 0x78a5636f, 0x84c87814, 0x8cc70208, 0x90befffa, 0xa4506ceb, 0xbef9a3f7, 0xc67178f2,
};

uint32_t rotr(uint32_t x, int n) { return (x >> n) | (x << (32 - n)); }

void block(uint32_t h[8], const uint8_t* p) {
    uint32_t w[64];
    for (int i = 0; i < 16; ++i) {
        w[i] = (uint32_t(p[i * 4]) << 24) | (uint32_t(p[i * 4 + 1]) << 16) |
               (uint32_t(p[i * 4 + 2]) << 8) | uint32_t(p[i * 4 + 3]);
    }
    for (int i = 16; i < 64; ++i) {
        const uint32_t s0 = rotr(w[i - 15], 7) ^ rotr(w[i - 15], 18) ^ (w[i - 15] >> 3);
        const uint32_t s1 = rotr(w[i - 2], 17) ^ rotr(w[i - 2], 19) ^ (w[i - 2] >> 10);
        w[i] = w[i - 16] + s0 + w[i - 7] + s1;
    }
    uint32_t a = h[0], b = h[1], c = h[2], d = h[3], e = h[4], f = h[5], g = h[6], hh = h[7];
    for (int i = 0; i < 64; ++i) {
        const uint32_t s1 = rotr(e, 6) ^ rotr(e, 11) ^ rotr(e, 25);
        const uint32_t ch = (e & f) ^ (~e & g);
        const uint32_t t1 = hh + s1 + ch + K[i] + w[i];
        const uint32_t s0 = rotr(a, 2) ^ rotr(a, 13) ^ rotr(a, 22);
        const uint32_t maj = (a & b) ^ (a & c) ^ (b & c);
        const uint32_t t2 = s0 + maj;
        hh = g; g = f; f = e; e = d + t1; d = c; c = b; b = a; a = t1 + t2;
    }
    h[0] += a; h[1] += b; h[2] += c; h[3] += d; h[4] += e; h[5] += f; h[6] += g; h[7] += hh;
}

}   // namespace

void mbedtls_sha256_init(mbedtls_sha256_context* ctx) { std::memset(ctx, 0, sizeof(*ctx)); }

void mbedtls_sha256_free(mbedtls_sha256_context* ctx) {
    if (ctx != nullptr) std::memset(ctx, 0, sizeof(*ctx));
}

int mbedtls_sha256_starts_ret(mbedtls_sha256_context* ctx, int is224) {
    if (is224) return -1;   // the firmware never asks for SHA-224
    static constexpr uint32_t H0[8] = {0x6a09e667, 0xbb67ae85, 0x3c6ef372, 0xa54ff53a,
                                       0x510e527f, 0x9b05688c, 0x1f83d9ab, 0x5be0cd19};
    std::memcpy(ctx->state, H0, sizeof(H0));
    ctx->total = 0;
    return 0;
}

int mbedtls_sha256_update_ret(mbedtls_sha256_context* ctx, const unsigned char* input, size_t len) {
    size_t used = static_cast<size_t>(ctx->total % 64);
    ctx->total += len;
    if (used != 0) {
        const size_t take = len < 64 - used ? len : 64 - used;
        std::memcpy(ctx->buffer + used, input, take);
        input += take;
        len -= take;
        used += take;
        if (used < 64) return 0;
        block(ctx->state, ctx->buffer);
    }
    for (; len >= 64; input += 64, len -= 64) block(ctx->state, input);
    std::memcpy(ctx->buffer, input, len);
    return 0;
}

int mbedtls_sha256_finish_ret(mbedtls_sha256_context* ctx, unsigned char output[32]) {
    const uint64_t bits = ctx->total * 8;
    const size_t rest = static_cast<size_t>(ctx->total % 64);
    uint8_t tail[128] = {0};
    std::memcpy(tail, ctx->buffer, rest);
    tail[rest] = 0x80;
    const size_t tailLen = rest + 9 <= 64 ? 64 : 128;
    for (int i = 0; i < 8; ++i) tail[tailLen - 1 - i] = static_cast<uint8_t>(bits >> (8 * i));
    block(ctx->state, tail);
    if (tailLen == 128) block(ctx->state, tail + 64);
    for (int i = 0; i < 8; ++i) {
        output[i * 4] = static_cast<uint8_t>(ctx->state[i] >> 24);
        output[i * 4 + 1] = static_cast<uint8_t>(ctx->state[i] >> 16);
        output[i * 4 + 2] = static_cast<uint8_t>(ctx->state[i] >> 8);
        output[i * 4 + 3] = static_cast<uint8_t>(ctx->state[i]);
    }
    return 0;
}

int mbedtls_sha256(const unsigned char* input, size_t len, unsigned char output[32], int is224) {
    mbedtls_sha256_context ctx;
    mbedtls_sha256_init(&ctx);
    const int r = mbedtls_sha256_starts_ret(&ctx, is224);
    if (r == 0) {
        mbedtls_sha256_update_ret(&ctx, input, len);
        mbedtls_sha256_finish_ret(&ctx, output);
    }
    mbedtls_sha256_free(&ctx);
    return r;
}
