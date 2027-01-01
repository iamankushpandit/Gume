// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#pragma once

/* env:qemu's hand in the console's own data storage: QemuFiles.cpp.
 * QemuTouch.cpp reads the second serial port and hands each line on. */

namespace GumeQemu {

/* `record NAME`, `has NAME`, `fill N` or `empty`; false when the line is none
 * of them. What it answers goes through say(). */
bool fileCommand(const char* line, void (*say)(const char*));

/* `signature`: what checking a card game's signature costs (QemuSign.cpp). */
bool signCommand(const char* line, void (*say)(const char*));

}  // namespace GumeQemu
