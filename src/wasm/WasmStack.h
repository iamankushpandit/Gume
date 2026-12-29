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

/* The native stack the WebAssembly interpreter runs on, apart from the
 * console's loop task.
 *
 * wasm3 runs an app by calling from one opcode's handler into the next, and
 * relies on the compiler turning those calls into jumps. The ESP32's Xtensa
 * windowed ABI cannot, so every opcode of a straight run adds a C frame, and
 * the first run on a board overflowed the loop task (5 KB left of 8 KB) with
 * "Stack canary watchpoint triggered" as the app's init() ran. So the app
 * runs on a stack of its own, taken from the heap BEFORE anything else of
 * the app's -- while the heap still has one large block -- and given back
 * when the app ends.
 *
 * One implementation per platform: WasmStackEsp32.cpp runs the call on a
 * FreeRTOS task whose stack this is, the loop waiting for it; the host's
 * runs the call on the thread it is on, whose stack is megabytes. */
namespace WasmStack {

/* Take `bytes` for the stack. Returns what was taken, 0 if it could not be.
 * From here to release() the interpreter also knows where the stack ends: it
 * looks before every instruction (tools/wasm3_patch.py) and ends the game,
 * with wasm3's stack overflow trap, WasmDepth::KEEP_BACK short of it. */
uint32_t reserve(uint32_t bytes);

/* Whether a game has to have a stack of its own: true where reserve()
 * answering 0 means there was no memory for one. */
bool needed();

/* Give it back. Safe to call when nothing is reserved. */
void release();

/* Call fn on the reserved stack, or on this one if none is reserved. */
void run(void (*fn)());

/* From inside a call run(): run fn on the console's own stack, the one
 * run() was called from, and come back. For a host function that writes
 * flash or talks to the radio, either of which can want more stack than the
 * interpreter leaves. Outside run(), or with nothing reserved, just fn(). */
void onConsole(void (*fn)());

/* onConsole() for work on the card, which can take seconds on a worn one.
 * Whatever would end the program or restart the board for a call held too
 * long starts its count again before the work and after it, so it measures
 * the game or one piece of card work and never the two together. How much
 * of it a call may do is WasmGuard's (CARD_WAIT_MS). */
void onCard(void (*fn)());

/* From inside a call run() made: how much of the stack is left. A host
 * function that would not fit is run with onConsole() (WasmApp.cpp). A
 * platform with megabytes answers more than any of them wants. */
uint32_t left();

/* How much of the reserved stack has never been written since reserve():
 * its high-water mark. 0 when none is reserved or the
 * platform cannot tell. */
uint32_t untouched();

}  // namespace WasmStack
