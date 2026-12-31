// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#pragma once

/* The gamepad env:qemu has: the Attaky Core's clip-on one, by address and
 * layout (include/boards/attaky-core.h). Stated once for the profile, which
 * tells the firmware it is there, and for QemuKeys.cpp, which answers for it
 * and is built as a library, without the profile. */

#include <stdint.h>

namespace GumeQemuPad {

constexpr uint8_t ADDRESS[2] = {0x22, 0x26};          // the left half, the right
constexpr const char* LAYOUT[2] = {"SODRLU<{", "}>XABYMT"};

}  // namespace GumeQemuPad
