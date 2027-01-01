// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#pragma once

/* THE PUBLIC KEYS A SIGNED CARD GAME IS CHECKED WITH (the owner's decision,
 * 2027-01-01: at least two, room for four). A game signed by any of them is
 * "Signed by Braino". Nothing here is a secret: the private halves are never
 * in this repository, in a build or in a workflow, and nothing that signs
 * ever prints or writes one (tools/card_sign.py).
 *
 * EMPTY TODAY: no key has been made, so every game is "Not signed by Braino".
 *
 * One line a key:
 *   number   what a listing names it by, `publisher = braino-<number>`. 1 to
 *            255, never used again for another key. 0 is an empty place.
 *   use      Signs, or Retired: a later version retires a key that somebody
 *            else may have got hold of, or one given up on purpose. Its games
 *            then count as not signed: they get the question, they are not
 *            refused, and a game that was given stays given. A key that is
 *            only LOST stays at Signs: nobody can sign with it any more, and
 *            retiring it would take the mark from every game it signed.
 *   point    the key itself: 130 lower-case hex digits, 04 and then X and Y
 *            on the curve P-256.
 *
 * tools/card_sign.py reads these lines, so a line keeps this shape. */

#include <stddef.h>
#include <stdint.h>

namespace CardSign {

enum class Use : uint8_t { Signs, Retired };

struct Key {
    uint8_t number;
    Use use;
    const char* point;
};

constexpr size_t KEYS_MAX = 4;

constexpr Key KEYS[KEYS_MAX] = {
    {0, Use::Signs, ""},    // for the everyday key, in the maintainer's computer's own security chip
    {0, Use::Signs, ""},    // for the spare, kept away from that computer
    {0, Use::Signs, ""},    // free: another maintainer's, or what follows a retired one
    {0, Use::Signs, ""},    // free
};

}  // namespace CardSign
