// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

/* The slot of a console whose operating system mounts its cards: what it has
 * mounted can be read, and it mounts nothing else (HostCardFolders). */

#include "hal/CardProbe.h"

CardFormat::Slot CardProbe::look(SPIClass&, int8_t, uint32_t) { return CardFormat::Slot::Readable; }
