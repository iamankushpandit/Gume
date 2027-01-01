// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#pragma once

/* The list of keys a PC TEST build has in place of src/wasm/CardKeys.h, so
 * that a signed game, a spoiled one and one of a retired key can be tried on
 * the whole console (wasm/sandbox/check.py, `signed`). host/CMakeLists.txt
 * puts this folder first on the path for -DBRAINO_TEST_HOOKS=ON and nothing
 * else, and refuses that for a build for another machine, so no image has it.
 *
 * The key is the published example of RFC 6979, A.2.5: everybody has its
 * private half, so it protects nothing and may never be in the real list. */

#include <stddef.h>
#include <stdint.h>

namespace CardSign {

enum class Use : uint8_t { Signs, Retired };

struct Key {
    uint8_t number;
    Use use;
    const char* point;
};

constexpr size_t KEYS_MAX = 4;

constexpr char EXAMPLE[] =
    "0460fed4ba255a9d31c961eb74c6356d68c049b8923b61fa6ce669622e60f29fb6"
    "7903fe1008b8bc99a41ae9e95628bc64f2f1b20c2d7e9f5177a3c294d4462299";

constexpr Key KEYS[KEYS_MAX] = {
    {7, Use::Signs, EXAMPLE},
    {8, Use::Retired, EXAMPLE},
    {0, Use::Signs, ""},
    {0, Use::Signs, ""},
};

}  // namespace CardSign
