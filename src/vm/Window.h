// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#pragma once

#include <cstdint>

/* HOW MUCH OF A GAME FROM A CARD IS IN MEMORY AT A TIME, chosen as the game
 * opens from what the console has just then. The rest of its program and its
 * fixed data stays on the card and is read a page at a time.
 *
 * No list of boards: a board with more memory free gets the larger window, and
 * so does the same board when something else has let memory go. The page is
 * not chosen here. It is part of the game's file, which carries a sum for
 * each, and is the same on every console.
 *
 * `free` and `largest` are the CHIP'S OWN memory (MALLOC_CAP_INTERNAL). On an
 * ESP32-S3 the ordinary figures count its megabytes of slower memory too, and
 * would answer "room" whatever was left of the fast one.
 *
 * Pure and header-only: test/host/window_test.cpp. */

namespace Vm {

constexpr uint32_t GAME_PAGE = 512;
/* Measured from a card on the 4-inch board, the whole of Likho: with 32 KB a
 * dot takes 18 ms and with 24 KB 21; with 20 KB 34, and three times the pages
 * read. So nothing under 24 is offered. */
constexpr uint32_t WINDOW_BEST = 32 * 1024;
constexpr uint32_t WINDOW_LEAST = 24 * 1024;
constexpr uint32_t WINDOW_STEP = WINDOW_BEST - WINDOW_LEAST;

/* What a game says of itself. */
struct GameRoom {
    uint32_t changing;   // the memory it writes to: one piece
    uint32_t program;    // bytes of program and fixed data in the file
};

/* A page and what the heap keeps beside it (32 bytes, measured), its place in
 * the table of pages held, and what the heap keeps beside any other block. */
constexpr uint32_t PAGE_COST = GAME_PAGE + 32;
constexpr uint32_t SLOT = 16;
constexpr uint32_t BLOCK_OVER = 16;

/* One byte for each page of the file: where it is held, if it is. */
constexpr uint32_t pageTable(const GameRoom& g) { return (g.program + GAME_PAGE - 1) / GAME_PAGE; }

constexpr uint32_t windowTakes(uint32_t window, const GameRoom& g) {
    return window / GAME_PAGE * PAGE_COST + (g.changing + BLOCK_OVER) + (pageTable(g) + BLOCK_OVER) + BLOCK_OVER;
}

/* The largest single block of it. The pages are taken one by one, so memory in
 * small pieces is no obstacle to them. */
constexpr uint32_t windowPiece(uint32_t window, const GameRoom& g) {
    const uint32_t slots = window / GAME_PAGE * SLOT;
    const uint32_t most = pageTable(g) > slots ? pageTable(g) : slots;
    return g.changing > most ? g.changing : most;
}

/* 32 KB, 24 KB, or 0: the game is not opened, and the player is told that it
 * needs more memory than is free. `reserve` stays free beside it, for the
 * radios, a sound and a line of text. */
constexpr uint32_t windowFor(uint32_t free, uint32_t largest, uint32_t reserve, const GameRoom& g) {
    for (uint32_t w = WINDOW_BEST; w >= WINDOW_LEAST; w -= WINDOW_STEP) {
        const uint32_t takes = windowTakes(w, g);
        if (largest >= windowPiece(w, g) + BLOCK_OVER && free >= takes && free - takes >= reserve) return w;
    }
    return 0;
}

/* The next to try if a page was not to be had after all; 0 for none. */
constexpr uint32_t windowAfter(uint32_t window) { return window > WINDOW_LEAST ? window - WINDOW_STEP : 0; }

}  // namespace Vm
