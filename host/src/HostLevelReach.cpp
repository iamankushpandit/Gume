// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

/* The Linux builds' answer to LevelReach: a PC, the RG40XX V and the
 * Raspberry Pis have no brightness or volume of their own beside Braino's
 * that Settings ought to speak of, so both captions stay as they are. */

#include "hal/LevelReach.h"

const char* LevelReach::brightnessNote() { return nullptr; }
const char* LevelReach::volumeNote() { return nullptr; }
