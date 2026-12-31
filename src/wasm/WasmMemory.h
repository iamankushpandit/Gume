// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#pragma once

/* Free memory, asked in the two ways that matter to a game from a card. They
 * are one number but on a board with extra memory (an ESP32-S3's), where most
 * of what a game takes goes into the extra and the radio, the task stacks and
 * the panel can use the chip's own alone. */

#include <esp_heap_caps.h>
#include <stdint.h>

#include "wasm/WasmBudget.h"

namespace WasmMemory {

/* What an allocation can be given, the extra included. ESP.getFreeHeap() says
 * more, some of it no use to a game (WasmBudget::NOT_USABLE). */
inline uint32_t usable() { return heap_caps_get_free_size(MALLOC_CAP_8BIT); }
inline uint32_t largest() { return heap_caps_get_largest_free_block(MALLOC_CAP_8BIT); }

/* What the radio and the console live on. */
inline uint32_t own() { return heap_caps_get_free_size(MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT); }

/* Whether the card can be opened and `keep` of the chip's own be left. */
inline bool cardFits(uint32_t keep) {
    return WasmBudget::cardFits(usable(), largest(), keep) && own() >= keep;
}

}  // namespace WasmMemory
