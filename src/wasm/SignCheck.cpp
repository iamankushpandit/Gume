// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#if GUME_CARD_GAMES

#include "wasm/SignCheck.h"

#include <mbedtls/ecdsa.h>

namespace SignCheck {

using CardSign::Held;

Held holds(const uint8_t (&hash)[32], const uint8_t (&point)[65], const uint8_t (&signature)[64]) {
    mbedtls_ecp_group curve;
    mbedtls_ecp_point key;
    mbedtls_mpi r, s;
    mbedtls_ecp_group_init(&curve);
    mbedtls_ecp_point_init(&key);
    mbedtls_mpi_init(&r);
    mbedtls_mpi_init(&s);
    /* A point that is not on the curve is never used, and r and s outside
     * 1..n-1 are refused by the check itself. */
    int said = mbedtls_ecp_group_load(&curve, MBEDTLS_ECP_DP_SECP256R1);
    if (said == 0) said = mbedtls_ecp_point_read_binary(&curve, &key, point, sizeof(point));
    if (said == 0) said = mbedtls_ecp_check_pubkey(&curve, &key);
    if (said == 0) said = mbedtls_mpi_read_binary(&r, signature, 32);
    if (said == 0) said = mbedtls_mpi_read_binary(&s, signature + 32, 32);
    if (said == 0) said = mbedtls_ecdsa_verify(&curve, hash, sizeof(hash), &key, &r, &s);
    mbedtls_mpi_free(&s);
    mbedtls_mpi_free(&r);
    mbedtls_ecp_point_free(&key);
    mbedtls_ecp_group_free(&curve);
    if (said == 0) return Held::Yes;
    /* The one answer that speaks against the signature, r or s out of range
     * included. Everything else -- no memory, in whichever part of the library
     * it ran out, or a key of ours that cannot be read -- is the console's
     * trouble and not the game's. */
    return said == MBEDTLS_ERR_ECP_VERIFY_FAILED ? Held::No : Held::CouldNot;
}

}  // namespace SignCheck

#endif  // GUME_CARD_GAMES
