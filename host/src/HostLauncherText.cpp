// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

/* The desktop's and the RG40XX V's answer to LauncherText (src/hal/
 * LauncherText.h): one size in both orientations, as on a board.
 * BRAINO_LAUNCHER_TEXT=orientation previews the Android tablets' launcher,
 * whose writing is sized to the way up it is now. */

#include "hal/LauncherText.h"

#include <cstdlib>
#include <cstring>

bool LauncherText::perOrientation() {
    static const bool asked = [] {
        const char* v = std::getenv("BRAINO_LAUNCHER_TEXT");
        return v != nullptr && std::strcmp(v, "orientation") == 0;
    }();
    return asked;
}
