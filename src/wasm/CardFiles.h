// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#pragma once

/* The data files of a game from a card: what is too much to hold, read a
 * piece at a time with braino_file_read() (wasm/braino.h).
 *
 * They are data1.bin to data8.bin in the game's own folder, known by number,
 * so nothing a game says is ever a path. How many there are, and the SHA-256
 * of each, is written into the game.wasm itself, in a section nothing runs,
 * named SECTION: one hash after another, data1.bin's first. The
 * administrator's approval is the game.wasm's hash (CardGrant::Approvals), so
 * it covers every one of them with nothing more to keep: a file that changed
 * is not the one game.wasm names, and a game.wasm that names another is a new
 * game. WasmApp::load() checks each as the game opens.
 *
 * Written by tools/game_maker/card.py, attach_files(). Pure, host-tested by
 * test/host/card_files_test.cpp. */

#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "wasm/WasmBudget.h"

namespace CardFiles {

constexpr char SECTION[] = "braino.files";
constexpr uint8_t MOST = 8;
constexpr uint32_t HASH = 32;
/* All of a game's files together. They are read through once as it opens,
 * and a console that is silent for twelve seconds restarts itself. */
constexpr uint32_t TOTAL_MAX = 1024 * 1024;
/* The most one call reads. */
constexpr int32_t PIECE_MAX = 4096;

/* data<n>.bin, n from 1. */
inline bool nameOf(uint8_t n, char (&out)[12]) {
    if (n < 1 || n > MOST) return false;
    snprintf(out, sizeof(out), "data%u.bin", static_cast<unsigned>(n));
    return true;
}

/* The hashes in a game.wasm, pointing into it, and how many: none for a game
 * with no files. False when the list is damaged or there are two of it. */
inline bool read(const uint8_t* wasm, uint32_t bytes, const uint8_t*& hashes, uint8_t& count) {
    constexpr uint32_t NAME = sizeof(SECTION) - 1;
    hashes = nullptr;
    count = 0;
    if (bytes < 8) return false;
    WasmBudget::detail::Reader r{wasm + 8, wasm + bytes};
    while (r.p < r.end) {
        const uint8_t id = r.byte();
        const uint32_t size = r.leb();
        if (!r.ok || size > static_cast<size_t>(r.end - r.p)) return false;
        const uint8_t* const at = r.p;
        r.skip(size);
        if (id != 0 || size < 1 + NAME || at[0] != NAME || memcmp(at + 1, SECTION, NAME) != 0) continue;
        const uint32_t list = size - 1 - NAME;
        if (hashes != nullptr || list == 0 || list % HASH != 0 || list / HASH > MOST) return false;
        hashes = at + 1 + NAME;
        count = static_cast<uint8_t>(list / HASH);
    }
    return true;
}

}  // namespace CardFiles
