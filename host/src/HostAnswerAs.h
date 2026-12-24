// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#pragma once

/* The PC build made to answer as another console where About's words depend
 * on the platform. No board can turn About's pages for a test, and the words
 * only a board shows were never laid out by one.
 *
 *   BRAINO_ANSWER_AS=board     an ESP32 board: the Wi-Fi password is plain
 *                              text (HostSecretStore.cpp) and a card game
 *                              stops the Wi-Fi (HostSleepPower.cpp)
 *   BRAINO_ANSWER_AS=keyless   a device with no key to seal the password with
 *
 * Read only in a test build (-DBRAINO_TEST_HOOKS=ON), like every such hook:
 * it changes what the program says and nothing it does. */

#if GUME_HOST_TEST_HOOKS
#include <cstdlib>
#include <cstring>
#endif

namespace HostAnswerAs {

inline bool is(const char* what) {
#if GUME_HOST_TEST_HOOKS
    const char* as = std::getenv("BRAINO_ANSWER_AS");
    return as != nullptr && std::strcmp(as, what) == 0;
#else
    (void)what;
    return false;
#endif
}

inline bool board() { return is("board"); }
inline bool keyless() { return is("keyless"); }

}  // namespace HostAnswerAs
