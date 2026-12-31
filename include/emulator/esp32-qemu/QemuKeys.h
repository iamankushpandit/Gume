// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#pragma once

/* env:qemu's keys, its screen in words and its random numbers: QemuKeys.cpp.
 * QemuTouch.cpp reads the second serial port and hands each line on. */

#include <stddef.h>
#include <stdint.h>

namespace GumeQemu {

/* `key NAME`, `keydown NAME` or `keyup NAME`; false when the line is none of
 * them. What it answers goes through say(). */
bool keyCommand(const char* line, void (*say)(const char*));

/* A read of an expander of the gamepad's; false for any other address. */
bool keyRead(uint16_t address, uint8_t reg, uint8_t* into, size_t size, void (*say)(const char*));
bool isPad(uint16_t address);

}  // namespace GumeQemu
