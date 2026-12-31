// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#pragma once
#include <cstddef>
#define MALLOC_CAP_8BIT (1 << 2)
#define MALLOC_CAP_DEFAULT (1 << 12)
#define MALLOC_CAP_SPIRAM (1 << 10)
#define MALLOC_CAP_INTERNAL (1 << 11)
/* No extra memory beside the chip's: that is an ESP32-S3 board's. */
inline size_t heap_caps_get_total_size(unsigned) { return 0; }
inline size_t heap_caps_get_largest_free_block(unsigned) { return 110000; }
/* What a game from a card is weighed against (src/wasm/WasmBudget.h): here it
 * has a computer's memory, more than any game may ask for. */
inline size_t heap_caps_get_free_size(unsigned) { return 64 * 1024 * 1024; }
