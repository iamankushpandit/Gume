// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#pragma once

#include "vm/Pages.h"
#include "vm/Vm.h"

/* The machine a game from a card runs on: RISC-V's rv32imf, a public
 * instruction set every clang can write. Its registers are here; its program
 * comes through Pages, its memory is one block whoever opens the game gives.
 *
 * What it is not, on purpose:
 *   - no compressed instructions, no double, no control registers: an
 *     instruction it has not ends the game;
 *   - floats round to nearest and raise no flags. Only turning one into a
 *     whole number looks at the instruction's own way of rounding;
 *   - bits 0 and 1 of an instruction are not looked at. Both are set in every
 *     one a compiler writes; a word without them runs as if they were.
 *
 * Every console works out the same bits, so that one card plays alike on all:
 * a*b+c is rounded once, and what is no number is always the same one.
 *
 * A game that never comes back is stopped by the clock: it is looked at every
 * 4,096th jump, after each call of the console and after each piece fetched,
 * so that neither slow cards nor slow calls add up behind its back. */

namespace Vm {

class Rv32;

/* What a game asks the console for, by the call's number. A pointer among the
 * numbers is a place in the GAME: go through read() and write(). */
struct Calls {
    virtual ~Calls() = default;
    virtual int32_t call(uint32_t number, const int32_t args[7], Rv32& game) = 0;
};

class Rv32 {
public:
    static constexpr uint32_t LONGEST_US = 3000000;   // one call of the game
    static const char TOO_LONG[];                     // what why() is once that is over
    static const char NOT_THERE[];   // a piece did not come, or came wrong twice

    /* `memory` holds the game's first values, the rest zero; the stack starts
     * at its end. All of these outlive the game. */
    void begin(Pages& pages, uint8_t* memory, uint32_t memoryBytes, Calls& calls, Env& env);

    /* Calls the game's function at `at` with one number, and comes back when
     * it does. False when the game was ended, and why() says it; it is not to
     * be called again then, and answers false if it is. */
    bool run(uint32_t at, int32_t number = 0);

    /* After NOT_THERE, once the card is back: goes on at the instruction that
     * wanted the piece, with nothing of it done yet and its three seconds
     * begun again. A call of the console that had to stop for the card
     * (stop(NOT_THERE)) is made again from its start. Answers as run() does;
     * false, with nothing done, for a game that ended for another reason. */
    bool goOn();

    const char* why() const { return why_; }   // null while all is well
    uint32_t where() const { return where_; }  // and the instruction it was at

    /* Any place of the game's, program or memory; false outside it. False as
     * well when the card was out, and then the game is stopped (NOT_THERE): the
     * call of the console that asked is made again by goOn(). */
    bool read(uint32_t at, void* dst, uint32_t n);
    bool write(uint32_t at, const void* src, uint32_t n);   // its memory alone

    /* A call of the console may end the game: nothing more of it is run. */
    void stop(const char* why) { if (!why_) why_ = why; }

private:
    void go(uint32_t pc);
    bool late();
    bool far(uint32_t at, uint32_t n, uint32_t& v, uint32_t& base, const uint8_t*& bytes);

    Pages* pages_ = nullptr;
    Calls* calls_ = nullptr;
    Env* env_ = nullptr;
    uint8_t* memory_ = nullptr;
    uint32_t memoryBytes_ = 0;
    const char* why_ = "not begun";
    uint32_t where_ = 0;
    uint32_t began_ = 0;
    uint32_t x_[32] = {};
    float f_[32] = {};
};

}  // namespace Vm
