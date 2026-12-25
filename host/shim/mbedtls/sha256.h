// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#pragma once

/* The mbedtls calls the firmware makes, and only those: a one-shot
 * SHA-256, which turns the device-id seed into an id that cannot be
 * reversed and checks a card game's file as it is loaded, and the same hash
 * a piece at a time, which the host's card discovery hashes a card game's
 * file with, without holding it whole (host/src/HostWasmFiles.cpp; the
 * boards' own is in src/wasm/WasmFilesEsp32.cpp). A real SHA-256, so the
 * host does what a board does. The names are mbedtls 2's, which the ESP32
 * boards' Arduino core carries. */

#include <cstddef>
#include <cstdint>

struct mbedtls_sha256_context {
    uint32_t state[8];
    uint64_t total;
    unsigned char buffer[64];
};

int mbedtls_sha256(const unsigned char* input, size_t len, unsigned char output[32], int is224);

void mbedtls_sha256_init(mbedtls_sha256_context* ctx);
void mbedtls_sha256_free(mbedtls_sha256_context* ctx);
int mbedtls_sha256_starts_ret(mbedtls_sha256_context* ctx, int is224);
int mbedtls_sha256_update_ret(mbedtls_sha256_context* ctx, const unsigned char* input, size_t len);
int mbedtls_sha256_finish_ret(mbedtls_sha256_context* ctx, unsigned char output[32]);
