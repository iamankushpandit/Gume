// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#pragma once

/* The last signatures checked and what was said of each, so that a look at the
 * card every two seconds does not do the same sum again on the loop. What a
 * signature is worth depends on three things and no other -- the hash of the
 * bytes it is over, the key and the signature -- so an answer is kept under
 * all three: one byte of game.txt changed is another hash or another
 * signature, and is checked afresh. A changed game.wasm never comes this far:
 * the listing names its SHA-256, and WasmFiles::describe() and the load hold
 * the file to it every time.
 *
 * An answer that was no answer (CouldNot) is not kept. Pure:
 * test/host/kept_signs_test.cpp. */

#include <stdint.h>
#include <string.h>

#include "wasm/CardSign.h"

class HostKeptSigns {
public:
    static constexpr uint8_t MOST = 16;    // the games a look lists, twice over

    template <typename Check>
    CardSign::Held ask(const uint8_t (&hash)[32], const uint8_t (&point)[65], const uint8_t (&signature)[64],
                       Check check) {
        for (uint8_t i = 0; i < count_; ++i) {
            const Kept& k = kept_[i];
            if (memcmp(k.hash, hash, sizeof(hash)) == 0 && memcmp(k.point, point, sizeof(point)) == 0 &&
                memcmp(k.signature, signature, sizeof(signature)) == 0) {
                return k.held;
            }
        }
        const CardSign::Held held = check(hash, point, signature);
        if (held == CardSign::Held::CouldNot) return held;
        Kept& k = kept_[next_];    // the oldest goes
        memcpy(k.hash, hash, sizeof(hash));
        memcpy(k.point, point, sizeof(point));
        memcpy(k.signature, signature, sizeof(signature));
        k.held = held;
        next_ = static_cast<uint8_t>((next_ + 1) % MOST);
        if (count_ < MOST) ++count_;
        return held;
    }

private:
    struct Kept {
        uint8_t hash[32];
        uint8_t point[65];
        uint8_t signature[64];
        CardSign::Held held;
    };
    Kept kept_[MOST] = {};
    uint8_t count_ = 0;
    uint8_t next_ = 0;
};
