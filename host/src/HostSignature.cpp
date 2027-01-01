// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#if GUME_CARD_GAMES

/* A card game's signature on Linux and Android: SignCheck's answer, kept
 * (HostKeptSigns.h). Asked on the loop alone. */

#include "HostKeptSigns.h"
#include "wasm/SignCheck.h"
#include "wasm/WasmFiles.h"

CardSign::Held WasmFiles::signatureHolds(const uint8_t (&hash)[32], const uint8_t (&point)[65],
                                         const uint8_t (&signature)[64]) {
    static HostKeptSigns kept;
    return kept.ask(hash, point, signature, SignCheck::holds);
}

#endif  // GUME_CARD_GAMES
