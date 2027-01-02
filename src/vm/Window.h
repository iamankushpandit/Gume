// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#pragma once

#include "vm/Vm.h"

/* HOW LARGE THE WINDOW IS, chosen as a game opens from what the console has
 * just then. No list of boards: one with more memory free gets more, and so
 * does the same board once something else has let memory go. Pure;
 * test/host/vm_window_test.cpp.
 *
 * `free` and `largest` are the CHIP'S OWN memory. On an ESP32-S3 the ordinary
 * figures count its 8 MB of slower memory too and would say "room" whatever
 * was left of the fast one. */

namespace Vm {

/* Measured from a card on the 4-inch board with the whole of Likho: a dot of
 * tracing takes 18 ms at 32 KB, 21 at 24 and 34 at 20, where three times the
 * pieces are read. */
constexpr uint32_t WINDOW_BEST = 32 * 1024, WINDOW_LEAST = 24 * 1024;

/* What must stay free beside a game, for the radios, a sound, a line of text
 * and the buffers of a picture. */
constexpr uint32_t STAYS_FREE = 8 * 1024;

/* What a small board has for a game with the Wi-Fi put away, and room to
 * spare: the 2.8-inch board has 100 KB as a game opens, measured inside Braino
 * with the beacon and Nearby on, and never less than 51 in one piece. Whoever
 * packs a game reads this line (tools/), so it is written once, here. */
constexpr uint32_t SMALL_BOARD = 56 * 1024;
constexpr uint32_t SMALL_BOARD_PIECE = 32 * 1024;   // and its largest single block

/* What a game says of itself. */
struct Room {
    uint32_t memory;    // what it changes, with its stack: one block
    uint32_t program;   // bytes of program and fixed data in the file
};

/* A piece in memory: itself, its place in the table (Pages.h), and what the
 * heap keeps beside each block. The program's pieces cost a place and a sum
 * each, in memory or not. */
constexpr uint32_t PIECE_COST = PIECE + 48, EACH_IN_FILE = 5;

/* How many pieces are asked for in one request (Pages::begin()), and the one
 * block they come into. */
constexpr uint32_t AT_ONCE = 4, AHEAD_COST = AT_ONCE * PIECE + 16;

constexpr uint32_t piecesOf(uint32_t bytes) { return bytes / PIECE + (bytes % PIECE ? 1 : 0); }

/* A program smaller than the window needs no more pieces than it has. */
constexpr uint32_t windowTakes(uint32_t window, const Room& g) {
    const uint32_t all = piecesOf(g.program), most = window / PIECE;
    return (all < most ? all : most) * PIECE_COST + g.memory + all * EACH_IN_FILE + AHEAD_COST;
}

/* 32 KB, 24 KB, or 0: the game is not opened, and noRoom() says so. Pieces are
 * taken one by one, so memory in small blocks is no obstacle to them. */
constexpr uint32_t windowFor(uint32_t free, uint32_t largest, const Room& g, uint32_t staysFree = STAYS_FREE) {
    const uint32_t sums = piecesOf(g.program) * 4, block = g.memory > sums ? g.memory : sums;
    if (g.memory > MEMORY_MAX || g.program > PROGRAM_MAX || largest < block) return 0;
    for (uint32_t w = WINDOW_BEST; w >= WINDOW_LEAST; w -= WINDOW_BEST - WINDOW_LEAST) {
        const uint32_t takes = windowTakes(w, g);
        if (free >= takes && free - takes >= staysFree) return w;
    }
    return 0;
}
/* If a piece was not to be had after all, the next smaller one; 0 = none. */
constexpr uint32_t windowAfter(uint32_t window) { return window > WINDOW_LEAST ? WINDOW_LEAST : 0; }

constexpr bool playsOnASmallBoard(const Room& g) { return windowFor(SMALL_BOARD, SMALL_BOARD_PIECE, g) != 0; }

constexpr const char* noRoom() { return "This game needs more memory than is free just now."; }

}  // namespace Vm
