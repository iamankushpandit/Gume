// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#pragma once

/*
 * The variables a test sets, read in a test build and in no other.
 *
 * They drive the program or make it say what it shows: BRAINO_TAPS presses
 * keys, BRAINO_HOST_COMMANDS turns standard input into a remote control,
 * BRAINO_SHOTS saves pictures, BRAINO_PHONES serves the phones' page,
 * BRAINO_BLE_LOOPBACK replaces the radio with a folder, BRAINO_HEAR answers for
 * Android whether Braino may listen on it, BRAINO_FAKE_SUSPEND
 * only pretends to suspend, and BRAINO_WALK_LOG and BRAINO_FIT_LOG log the
 * words on the screen, players' names among them. Every build used to read
 * them, and an environment is not the administrator's alone: on muOS the
 * file that starts Braino is on a partition any computer can write (issue
 * 69). So only a build configured with -DBRAINO_TEST_HOOKS=ON, which no image
 * is, reads one; anywhere else get() answers as if it were not set.
 *
 * tools/check_privacy.py holds it: a test variable is read here or inside
 * #if GUME_HOST_TEST_HOOKS, and a variable nobody has said a product build
 * may read is refused. tools/test_switches_test.py sets them all on a built
 * program and looks at what it does.
 */
#include <cstdlib>

namespace HostTestEnv {

inline const char* get(const char* name) {
#if GUME_HOST_TEST_HOOKS
    return std::getenv(name);
#else
    (void)name;
    return nullptr;
#endif
}

}   // namespace HostTestEnv
