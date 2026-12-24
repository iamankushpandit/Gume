// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#if GUME_CARD_GAMES

#include "wasm/CardScores.h"

#include <stdio.h>

#include "hal/Board.h"
#include "wasm/CardGame.h"
#include "wasm/WasmFiles.h"
#include "wasm/WasmShelf.h"

namespace CardScores {

void read(Board& board, List& out) {
    out.count = 0;
    const uint16_t player = board.playerCardId(board.activeProfile());
    if (player == 0) return;   // Guest keeps nothing
    char file[40];
    if (!CardGame::saveName(file, sizeof(file), board.deviceId(), player, 's')) return;
    for (uint8_t i = 0; i < WasmShelf::count() && out.count < MAX; ++i) {
        const AppDefinition& app = WasmShelf::at(i);
        if (!WasmShelf::inFolder(app)) continue;
        uint8_t raw[4] = {0, 0, 0, 0};
        if (WasmFiles::saveRead(WasmShelf::fileOf(app), file, raw, sizeof(raw)) != 4) continue;
        Row& row = out.rows[out.count++];
        snprintf(row.title, sizeof(row.title), "%s", app.title());
        row.best = static_cast<uint32_t>(raw[0]) | (static_cast<uint32_t>(raw[1]) << 8) |
                   (static_cast<uint32_t>(raw[2]) << 16) | (static_cast<uint32_t>(raw[3]) << 24);
    }
}

}   // namespace CardScores

#endif  // GUME_CARD_GAMES
