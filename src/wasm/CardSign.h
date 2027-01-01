// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#pragma once

/* WHO SIGNED A GAME FROM A CARD, AND WHAT IS SAID OF IT (the owner's decision,
 * 2027-01-01): warn, never block. A game without Braino's signature plays like
 * any other once the administrator gives it. They are told first, once for
 * each exact file (CardGrant::giving()), and Expansions goes on saying it. A
 * player is never told: what a game is good for is the administrator's to
 * answer.
 *
 * Pure, and held by test/host/card_sign_test.cpp. */

#include <stdint.h>

#include "ui/Lang.h"

namespace CardSign {

enum class Mark : uint8_t {
    NotSigned,   // no signature, or one of a kind this console does not know
    Braino,      // signed with Braino's key, and the file is the one signed
};

/* English; a screen draws them through Lang::tr(). */
constexpr const char* words(Mark m) {
    return m == Mark::Braino ? Lang::key("Signed by Braino") : Lang::key("Not signed by Braino");
}

/* What the administrator reads before giving a game that is not signed. */
constexpr const char* warning() {
    return Lang::key("Not signed by Braino. Give it only if you trust where it came from. "
                     "It may not run well on this console. You do this at your own risk.");
}

}  // namespace CardSign
