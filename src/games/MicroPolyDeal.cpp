// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#include "games/MicroPolyDeal.h"

namespace Mp {
namespace Deal {

namespace {

bool ownsBoth(const uint8_t* owner, uint8_t player, uint8_t street) {
    return owner[street] == player && owner[partner(street)] == player;
}

/* Round `m` up to a multiple of STEP: towards the partner, whichever way
 * the money runs (a smaller payment from it is a bigger one to it). */
int32_t roundUp(int32_t m) {
    const int32_t r = ((m % STEP) + STEP) % STEP;
    return r == 0 ? m : m + (STEP - r);
}

/* The least it can be asked to pay: never so much it keeps under RESERVE. */
int32_t affordFloor(const State& s, uint8_t who) {
    const int32_t spare = s.cash[who] - RESERVE;
    return spare > 0 ? -spare : 0;
}

}   // namespace

bool tradeable(const State& s, uint8_t street) {
    if (street >= SQUARES || square(street).kind != Kind::Street) return false;
    if (s.owner[street] == NOBODY || isMortgaged(s, street)) return false;
    return s.level[street] == 0 && s.level[partner(street)] == 0;
}

bool valid(const State& s, const Offer& o) {
    if (s.phase != Phase::Roll && s.phase != Phase::After) return false;
    const uint8_t me = s.turn;
    if (o.partner >= s.players || o.partner == me || !isAlive(s, o.partner) || !isAlive(s, me)) return false;
    if (o.give == NO_SQUARE && o.get == NO_SQUARE) return false;
    if (o.give != NO_SQUARE && (!tradeable(s, o.give) || s.owner[o.give] != me)) return false;
    if (o.get != NO_SQUARE && (!tradeable(s, o.get) || s.owner[o.get] != o.partner)) return false;
    if (o.money > 0 && s.cash[me] < o.money) return false;
    if (o.money < 0 && s.cash[o.partner] < -o.money) return false;
    return true;
}

void weigh(const State& s, const Offer& o, int32_t& gets, int32_t& gives) {
    const uint8_t me = s.turn;
    const uint8_t them = o.partner;
    uint8_t after[SQUARES];
    for (uint8_t q = 0; q < SQUARES; ++q) after[q] = s.owner[q];
    if (o.give != NO_SQUARE) after[o.give] = them;
    if (o.get != NO_SQUARE) after[o.get] = me;

    gets = 0;
    gives = 0;
    if (o.give != NO_SQUARE) {
        const int32_t price = square(o.give).price;
        gets += price;
        if (ownsBoth(after, them, o.give) && !ownsBoth(s.owner, them, o.give)) {
            gets += price * PAIR_GAIN / 100;
        }
    }
    if (o.get != NO_SQUARE) {
        const int32_t price = square(o.get).price;
        gives += price;
        if (ownsBoth(s.owner, them, o.get)) gives += price * PAIR_BREAK / 100;
        if (ownsBoth(after, me, o.get) && !ownsBoth(s.owner, me, o.get)) {
            gives += price * PAIR_GIVE / 100;
        }
    }
}

uint8_t margin(Temper t, uint8_t round, uint32_t seed) {
    const Profile& p = profile(t);
    const int32_t jitter = static_cast<int32_t>(mix(seed) % 7) - 3;
    int32_t m = static_cast<int32_t>(p.start) + jitter - static_cast<int32_t>(p.concede) * round;
    if (m < p.floor) m = p.floor;
    if (m < 0) m = 0;
    return static_cast<uint8_t>(m);
}

int32_t ask(const State& s, const Offer& o, uint8_t marginPct) {
    int32_t gets = 0, gives = 0;
    weigh(s, o, gets, gives);
    const int32_t pct = 100 + marginPct;
    /* What it gives, with its margin on top, beyond what the street it
     * gets is worth: the player makes that up. */
    const int32_t need = (gives * pct + 99) / 100 - gets;
    if (need >= 0) return need;
    /* It comes out ahead on the streets alone, so it pays the player -- but
     * no more than leaves its margin on what it gets. */
    return gives - gets * 100 / pct;
}

Reply respond(const State& s, const Offer& o, Temper t, uint8_t round, uint32_t seed) {
    Reply r;
    const Profile& p = profile(t);
    if (!valid(s, o) || (p.rounds != 0 && round >= p.rounds)) {
        r.answer = Answer::Done;
        return r;
    }
    int32_t want = ask(s, o, margin(t, round, seed));
    const int32_t floorPay = affordFloor(s, o.partner);
    if (want < floorPay) want = floorPay;
    if (o.money >= want) {
        r.answer = Answer::Yes;
        r.money = o.money;
        return r;
    }
    r.answer = Answer::Counter;
    r.money = roundUp(want);
    /* "Far" is an offer worth under two thirds of what it asks. */
    int32_t gets = 0, gives = 0;
    weigh(s, o, gets, gives);
    r.far = (gets + o.money) * 3 < (gets + r.money) * 2;
    return r;
}

bool apply(State& s, const Offer& o) {
    if (!valid(s, o)) return false;
    const uint8_t me = s.turn;
    if (o.give != NO_SQUARE) s.owner[o.give] = o.partner;
    if (o.get != NO_SQUARE) s.owner[o.get] = me;
    s.cash[me] -= o.money;
    s.cash[o.partner] += o.money;
    return true;
}

}   // namespace Deal
}   // namespace Mp
