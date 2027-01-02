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
#include <cstdint>

/* RUNNING A GAME FROM A CARD, A PIECE AT A TIME.
 *
 * A game is a RISC-V program with its fixed data in one file. Only what it
 * writes to is kept in memory whole; its program and its data come from the
 * card in pieces of 512 bytes, into a window as large as this console has
 * room for (Pages.h, Window.h), and a small interpreter runs them (Rv32.h).
 *
 * Nothing in this folder knows a card, a screen or a chip: it is pure C++, so
 * the host tests run what the boards run. It takes no memory of its own
 * accord either: every byte comes from Env::take().
 *
 * THE PROMISE: whatever the file holds, a game reads its own program and its
 * own memory, writes its own memory, and calls the console by number. Anything
 * else ends the game with words. A file may be damaged or made to do harm. */

namespace Vm {

/* Where a game finds itself: a place in the file is a place in the program. */
constexpr uint32_t PROGRAM_AT = 0x10000000;
constexpr uint32_t MEMORY_AT = 0x20000000;

/* The file's smallest piece. Each has a sum of its own in the file. */
constexpr uint32_t PIECE = 512;

constexpr uint32_t PROGRAM_MAX = 1024 * 1024;   // program and fixed data
constexpr uint32_t MEMORY_MAX = 64 * 1024;      // what it changes, stack and all

/* What the console lends the runner. */
struct Env {
    virtual ~Env() = default;
    virtual void* take(size_t bytes) = 0;   // aligned for a word; null when there is none
    virtual void give(void* p) = 0;
    /* The clock a call of the game is held to. Time the console itself waits,
     * for a card to come back, is not in it. */
    virtual uint32_t micros() = 0;
    virtual bool keepGoing() = 0;           // feeds the watchdog; false = stop now
};

/* A piece's sum: the CRC-32 everybody has, four bits a step, so that its
 * table is 64 bytes. */
inline uint32_t sumMore(uint32_t c, const void* bytes, uint32_t n) {
    static constexpr uint32_t T[16] = {0x00000000, 0x1DB71064, 0x3B6E20C8, 0x26D930AC, 0x76DC4190, 0x6B6B51F4, 0x4DB26158, 0x5005713C,
                                       0xEDB88320, 0xF00F9344, 0xD6D6A3E8, 0xCB61B38C, 0x9B64C2B0, 0x86D3D2D4, 0xA00AE278, 0xBDBDF21C};
    const uint8_t* p = static_cast<const uint8_t*>(bytes);
    while (n--) {
        c ^= *p++;
        c = c >> 4 ^ T[c & 15];
        c = c >> 4 ^ T[c & 15];
    }
    return c;
}
inline uint32_t sumOf(const void* bytes, uint32_t n) { return ~sumMore(0xFFFFFFFFu, bytes, n); }

}  // namespace Vm
