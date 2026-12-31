// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#pragma once

#include <stdint.h>

/* How deep a game from a card may go, as arithmetic: how much stack the
 * interpreter is given, and how much of it a game may not use. Pure and
 * header-only, so test/host/wasm_depth_test.cpp compiles it as it is.
 *
 * On an ESP32 every instruction a game's function runs keeps FRAME bytes of
 * stack until the function returns, and a caller keeps its share while the
 * function it called runs. So what uses this stack is the length of the way
 * through a game's functions, not how much work they do: a drawing done in
 * one long function costs more than the same drawing in ten short ones.
 *
 * Before every instruction wasm3 looks whether KEEP_BACK is still there
 * (tools/wasm3_patch.py). When it is not, the game ends, the console goes
 * home and says why. tools/wasm_depth.py works the same sum out from the
 * .wasm, before a card is made. */
namespace WasmDepth {

/* What one instruction keeps on an Xtensa chip. Some keep 64, reading and
 * writing memory among them: tools/wasm_depth.py says which. */
constexpr uint32_t FRAME = 48;

/* What a game may never use: room for the instruction being run, for the
 * call out of wasm3 that hands a host function to the console's stack, and
 * for an interrupt on top of either. */
constexpr uint32_t KEEP_BACK = 1024;

/* With less than this left a host function runs on the console's own stack
 * instead (WasmStack::onConsole()): two task switches, a few tens of
 * microseconds, which a game that is not deep never pays. Drawing a line of
 * text is the most any of them wants. */
constexpr uint32_t HOST_ROOM = 2560;

/* What a game may use of its stack on the smallest console, so what every
 * game has to fit in: tools/wasm_depth.py reads it. */
constexpr uint32_t GAME_DEPTH = 10 * 1024;

/* The floor on Linux and Android, where a thread has megabytes and wasm3's
 * calls are jumps: only a function that keeps calling itself gets there. */
constexpr uint32_t HOST_DEPTH = 512 * 1024;

/* The heap above which a game gets the whole of GAME_DEPTH. 5.16.0 gave its
 * 10 KB above 40 KB free. This version's own static RAM is 1.7 KB larger, so
 * the same board has that much less free with the same card in it: the line is
 * moved down with it, or a game that played there would end after an update.
 * test/host/wasm_depth_test.cpp takes the growth from README's RAM figure and
 * fails once it is more than this allows for. */
constexpr uint32_t WHOLE_ABOVE = 38 * 1024;

/* How much to ask for, by the heap that is free before anything of the game
 * is loaded. Loading takes about 24 KB besides the stack, and the radio must
 * be left some.
 *
 * With the Wi-Fi station stopped the 4-inch board was measured with 41 to
 * 49 KB here; by the growth above that is 39 to 47 KB. With the driver really
 * away, as it is now, a board has some 30 KB more and most get 16 KB of stack.
 * With 39 to 47 it gets GAME_DEPTH and what is kept back, and at WHOLE_ABOVE about
 * 3 KB are left after loading. It was 10 KB in all, and Tap
 * Square used 10,012 bytes of it on its first screen; nothing was kept back,
 * and a game that went past it restarted the console. A board with more to
 * spare gives more, so a game made before anybody measured its depth runs
 * there. At WHOLE_ABOVE or less there is only room for less, and a deep game
 * may end where on another console it does not.
 *
 * On the same board a game may never use less than 5.16.0 gave it (10 KB
 * above 40 KB free, 8 KB at or below): what is kept back is always added,
 * never taken out of it, or a game on somebody's card would stop working with
 * an update. The same test holds that for every size of heap. */
constexpr uint32_t stackFor(uint32_t freeHeap) {
    return freeHeap > 110 * 1024    ? 24 * 1024
           : freeHeap > 64 * 1024   ? 16 * 1024
           : freeHeap > WHOLE_ABOVE ? GAME_DEPTH + KEEP_BACK
                                    : 8 * 1024 + KEEP_BACK;
}

/* The least worth starting a game on. */
constexpr uint32_t STACK_MIN = 4 * 1024;

}  // namespace WasmDepth
