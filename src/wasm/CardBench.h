// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#pragma once

/* What a product console and a bench console do differently with games from
 * a card. Pure and header-only, so test/host/wasm_sandbox_test.cpp compiles
 * it as it is.
 *
 * A BENCH is an image built to measure the runtime, not to give to a player:
 * the two `wasmspike*` environments in platformio.ini, and a PC build made
 * with -DBRAINO_CARD_BENCH=ON. Each says so with GUME_CARD_BENCH=1. Every
 * other image is a product, and the switch is off unless something turns it
 * on.
 *
 * Two things are the bench's alone:
 *   - A bare <name>.wasm, with no folder and no listing. That is what
 *     `wasm-put` sends over the cable, and what the measurements were taken
 *     with. A product lists and runs only a game in a folder whose game.txt
 *     passes CardGame::parse(): a bare file was listed, judged Ok with nothing
 *     checked, run with the default memory and no SHA-256 -- nothing about it
 *     had been read by anyone. A product answers `wasm-put` with an error, as
 *     the file it writes could never be run there.
 *   - The measurement log, <name>.log (WasmLog.h). A product writes no file
 *     at all for a game; its lines go to the serial port and nowhere else.
 *
 * The switch is a value, not an #if, so both sides are compiled in every
 * image and the tests can ask either. */
#ifndef GUME_CARD_BENCH
#define GUME_CARD_BENCH 0
#endif

namespace CardBench {

constexpr bool ON = GUME_CARD_BENCH != 0;

/* Whether a file found in an apps folder is listed and may be run: a game
 * in a folder always (its listing is then judged), a bare file only on a
 * bench. */
constexpr bool lists(bool inFolder, bool bench = ON) { return inFolder || bench; }

/* Whether a game's measurement log is written to a file. */
constexpr bool keepsLog(bool bench = ON) { return bench; }

/* Whether `wasm-put` may write a bare file over the cable. */
constexpr bool takesPut(bool bench = ON) { return bench; }

/* Whether an ESP32 board can have a game from outside at all
 * (WasmFiles::takesCards()): it has a card slot the firmware can read, or it
 * is a bench, which takes one over the cable. */
constexpr bool takesCards(bool slot, bool bench = ON) { return slot || takesPut(bench); }

}  // namespace CardBench
