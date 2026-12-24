// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#pragma once

/*
 * A QR code encoder, for party mode's join card: the text a phone's camera
 * reads to join the console's network or open its page.
 *
 * Byte mode, error correction level M (15% of the code can be lost to glare
 * on a television and still read), versions 1 to 10 -- up to 213 bytes,
 * several times what a Wi-Fi join or an address needs. All eight masks are
 * tried and the one the standard's penalty rules like best is kept.
 *
 * It lives in host/ because only the Linux platform serves a party, so no
 * board pays for it in flash. test/host/qr_test.cpp encodes known texts and
 * writes them as images that an independent decoder reads back.
 */

#include <cstdint>
#include <vector>

namespace HostQr {

struct Code {
    int size = 0;                  // modules a side; 0 when nothing was made
    std::vector<uint8_t> dark;     // size * size, 1 = dark, row by row
    bool at(int x, int y) const {
        return x >= 0 && y >= 0 && x < size && y < size && dark[y * size + x] != 0;
    }
};

/* The code for `len` bytes of `data`, or a Code of size 0 when it does not
 * fit in version 10. */
Code encode(const uint8_t* data, int len);
Code encode(const char* text);

}   // namespace HostQr
