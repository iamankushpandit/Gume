// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#pragma once

/* WHAT IS IN THE CARD SLOT, asked before a card is mounted.
 *
 * In the Arduino core (2.0.17) SD.begin() on an empty slot or on a card with
 * no FAT file system frees the volume and then takes it down through the
 * freed memory (sd_diskio.cpp: esp_vfs_fat_unregister_path(), then
 * f_mount(NULL)). As a rule the bytes are still there; when another task has
 * taken them in between, the console restarts on an assertion. The slot is
 * looked at every ten seconds, so Board::sdHold() asks here first and mounts
 * only what can be mounted. A card already known to be good is mounted
 * without asking, until a mount fails. */

#include "CardFormat.h"

class SPIClass;

namespace CardProbe {
CardFormat::Slot look(SPIClass& bus, int8_t cs, uint32_t hz);
}
