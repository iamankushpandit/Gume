// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

/* The launcher's header on a console with no sound: launcher_header_test.cpp
 * again, whole, on a board without a speaker. The row that is pressed has no
 * hole where the speaker would be, and no press goes to one.
 *
 *   g++ -std=c++17 -O2 -Wall -Wextra -DGUME_CARD_GAMES=1 -DGUME_HOST_BATTERY=1 -I src -I include -I host -I host/shim -I test/host -DGUME_BOARD_HEADER='"silent_board.h"' test/host/launcher_header_silent_test.cpp src/ui/LauncherLayout.cpp -o /tmp/launcher_header_silent_test && /tmp/launcher_header_silent_test
 */

#include "launcher_header_test.cpp"

static_assert(!Board::hasSound(), "this console has no sound");
