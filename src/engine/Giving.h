// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#pragma once

/* What becomes of a press that gives a game to a player: GameHost::mayGive().
 * Ask: it is a game from a card that Braino has not signed, and the
 * administrator has not answered for this very file yet, so the screen asks
 * first (wasm/CardGrant.h, giving()). */
enum class Giving : unsigned char { Yes, No, Ask };
