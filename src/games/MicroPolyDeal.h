// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#pragma once

#include <stdint.h>

#include "games/MicroPolyRules.h"
/* Relative, so the host tests find it whatever -I they give: header-only,
 * for Lang::key(). */
#include "../ui/Lang.h"

/* Vepoly's deals: buying, selling and swapping streets with a computer
 * player, haggled over. Pure C++ like MicroPolyRules -- no drawing, no
 * clock -- so test/host/micropoly_deal_test.cpp can haggle thousands of
 * times off the device.
 *
 * Without deals a game that has sold every street is a game in which nobody
 * can ever build again: owning both streets of a colour is the only way to
 * build, and nothing else moves a street from one player to another.
 *
 * ------------------------------------------------------------------------
 * How the computer weighs a deal
 * ------------------------------------------------------------------------
 *   - A street is worth its price to it, and more when the deal does
 *     something to a colour: PAIR_GAIN on top for completing its own pair,
 *     PAIR_GIVE for handing the player a pair, PAIR_BREAK for breaking a
 *     pair it holds.
 *   - Money is money. It wants what it gets to beat what it gives by a
 *     margin, and its temper says how big: Easy a little, Fair a third, Tough
 *     more than double.
 *   - Every offer made in the same haggle softens it by `concede` points, to
 *     no lower than `floor`. So offering the price again and again gets an
 *     Easy computer there on the third try, and never gets a Tough one there.
 *   - When an offer falls short it says what it would take -- a counter
 *     offer, rounded up to STEP in its own favour -- and that counter stands:
 *     offering it on the next round is always accepted. A Tough or Fair
 *     computer stops haggling after `rounds` offers in one turn.
 *   - A computer never pays out so much it keeps less than RESERVE.
 *
 * A street with a house on either street of its colour cannot be traded,
 * nor one the bank holds a mortgage on -- lift it first,
 * and a deal is made only on the player's own turn, before the roll or after
 * it -- never while a choice to buy is open. It is not a choice that goes on
 * the air (MicroPolyRules' Act), so a game across consoles does not deal. */
namespace Mp {
namespace Deal {

enum class Temper : uint8_t { Easy = 0, Fair = 1, Tough = 2 };
constexpr uint8_t TEMPERS = 3;

struct Profile {
    const char* name;    // English, drawn through tr(): "Easy"
    const char* deals;   // the same, said of the computers: "Easy deals"
    uint8_t start;     // margin it asks on the first offer, percent
    uint8_t concede;   // points it gives way on each offer after
    uint8_t floor;     // the least margin it will ever take
    uint8_t rounds;    // offers in one turn before it stops; 0 for no limit
};
constexpr Profile PROFILES[TEMPERS] = {
    {Lang::key("Easy"), Lang::key("Easy deals"), 8, 6, 0, 0},
    {Lang::key("Fair"), Lang::key("Fair deals"), 35, 10, 10, 6},
    {Lang::key("Tough"), Lang::key("Tough deals"), 110, 10, 70, 4},
};
inline const Profile& profile(Temper t) {
    return PROFILES[static_cast<uint8_t>(t) < TEMPERS ? static_cast<uint8_t>(t) : 1];
}

constexpr uint8_t PAIR_GAIN = 60;
constexpr uint8_t PAIR_GIVE = 80;
constexpr uint8_t PAIR_BREAK = 150;
constexpr int32_t RESERVE = 50;
constexpr int32_t STEP = 5;

/* One deal, from the player's side. `money` > 0 is paid by the player to
 * the partner; < 0 is paid by the partner to the player. */
struct Offer {
    uint8_t partner = NOBODY;
    uint8_t give = NO_SQUARE;   // a street of the player's, going to the partner
    uint8_t get = NO_SQUARE;    // a street of the partner's, coming to the player
    int32_t money = 0;
};

/** A street that may change hands: owned, and no house on its colour. */
bool tradeable(const State& s, uint8_t street);

/* May the player to move make this deal now? Its own turn, Roll or After;
 * a live partner who is not the player; each street owned by the right side
 * and tradeable; at least one street; and the money on hand. */
bool valid(const State& s, const Offer& o);

/** What the partner gets and gives up, in its own dollars, before money. */
void weigh(const State& s, const Offer& o, int32_t& gets, int32_t& gives);

/* The margin asked on the `round`-th offer of a haggle (0 for the first),
 * in percent. `seed` nudges the start by up to 3 points either way, once
 * per haggle, so two haggles over one street are not identical. */
uint8_t margin(Temper t, uint8_t round, uint32_t seed);

/** The money that makes the deal worth it to the partner at `marginPct`. */
int32_t ask(const State& s, const Offer& o, uint8_t marginPct);

enum class Answer : uint8_t { Yes, Counter, Done };
struct Reply {
    Answer answer = Answer::Done;
    int32_t money = 0;      // Counter: the money it would take
    bool far = false;       // Counter: the offer was under two thirds of it
};

/* The partner's answer to an offer made on round `round` of a haggle. */
Reply respond(const State& s, const Offer& o, Temper t, uint8_t round, uint32_t seed);

/* Make the deal: the streets change hands and the money moves. False, and
 * nothing changed, if it is not valid. */
bool apply(State& s, const Offer& o);

}   // namespace Deal
}   // namespace Mp
