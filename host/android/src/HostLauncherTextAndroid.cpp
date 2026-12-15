// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

/* The Android tablets' answer to LauncherText (src/hal/LauncherText.h): the
 * launcher's writing is sized to the way up the panel is now, so the wide
 * landscape tiles carry writing in proportion to their icons rather than
 * the size the narrow portrait tiles can hold. */

#include "hal/LauncherText.h"

bool LauncherText::perOrientation() {
    return true;
}
