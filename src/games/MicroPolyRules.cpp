// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#include "MicroPolyRules.h"

#include <string.h>

namespace Mp {

namespace {

/* The ring, counted the way tokens travel. Each side is a colour pair, a
 * special square and a second colour pair, between two corners. */
const Square BOARD[SQUARES] = {
    {Kind::Start, 0xFF, 0, "Start", "Start"},
    {Kind::Street, 0, 60, "Pebble Path", "Pebble"},
    {Kind::Street, 0, 70, "Acorn Alley", "Acorn"},
    {Kind::Lucky, 0xFF, 0, "Lucky", "Lucky"},
    {Kind::Street, 1, 80, "Kite Hill", "Kite"},
    {Kind::Street, 1, 90, "Cloud Court", "Cloud"},
    {Kind::Jail, 0xFF, 0, "Jail", "Jail"},
    {Kind::Street, 2, 100, "Candy Lane", "Candy"},
    {Kind::Street, 2, 110, "Cupcake Row", "Cupcake"},
    {Kind::Toll, 0xFF, 0, "Toll Bridge", "Toll"},
    {Kind::Street, 3, 120, "Pumpkin Patch", "Pumpkin"},
    {Kind::Street, 3, 125, "Marigold Way", "Marigold"},
    {Kind::Rest, 0xFF, 0, "Rest Stop", "Rest"},
    {Kind::Street, 4, 140, "Robin Road", "Robin"},
    {Kind::Street, 4, 150, "Ruby Square", "Ruby"},
    {Kind::Lucky, 0xFF, 0, "Lucky", "Lucky"},
    {Kind::Street, 5, 160, "Sunny Street", "Sunny"},
    {Kind::Street, 5, 170, "Honey Hollow", "Honey"},
    {Kind::GoToJail, 0xFF, 0, "Go to Jail", "To Jail"},
    {Kind::Street, 6, 180, "Fern Gardens", "Fern"},
    {Kind::Street, 6, 190, "Maple Grove", "Maple"},
    {Kind::Toll, 0xFF, 0, "Toll Gate", "Toll"},
    {Kind::Street, 7, 200, "Starlight Ave", "Starlite"},
    {Kind::Street, 7, 220, "Moon Plaza", "Moon"},
};

const char* const LUCKY_TEXT[LUCKY_CARDS] = {
    "Advance to Start. Collect $100.",
    "You found $50 in your coat!",
    "Your lemonade stand earns $100.",
    "Library book late. Pay $25.",
    "Go straight to Jail.",
    "Birthday! Everyone gives you $20.",
    "Treat your friends: pay each $25.",
    "Go back three squares.",
    "Take a break: go to Rest Stop.",
    "Repairs: pay $25 per house.",
    "Spelling bee prize: collect $75.",
    "Bike trip to Moon Plaza.",
    "Dentist visit. Pay $50.",
    "Bake sale win: collect $40.",
    "Flat tyre! Pay $40.",
    "Kite day: advance to Kite Hill.",
};

/* Rent as a multiple of a street's base rent (a tenth of its price), by the
 * number of houses. Level 0 doubles for a full colour instead. */
const uint8_t RENT_TIMES[MAX_LEVEL + 1] = {1, 5, 15, 40, 60};

bool isDoubles(const uint8_t d[2]) { return d[0] == d[1]; }

uint8_t nextAlive(const State& s, uint8_t from) {
    for (uint8_t i = 1; i <= s.players; ++i) {
        const uint8_t p = static_cast<uint8_t>((from + i) % s.players);
        if (isAlive(s, p)) return p;
    }
    return from;
}

void finish(State& s, Event& ev) {
    s.phase = Phase::Over;
    s.again = false;
    uint8_t best = NOBODY;
    int32_t bestWorth = 0;
    for (uint8_t p = 0; p < s.players; ++p) {
        if (!isAlive(s, p)) continue;
        const int32_t w = worth(s, p);
        if (best == NOBODY || w > bestWorth) {
            best = p;
            bestWorth = w;
        }
    }
    s.winner = best;
    ev.over = true;
}

/* The bank sells for a player who owes `need` and has less: houses first,
 * the most built-up street first, then streets, cheapest first. Always the
 * same order, so every console sells the same things. */
void raise(State& s, uint8_t p, int32_t need, Event& ev) {
    while (s.cash[p] < need) {
        uint8_t pick = NO_SQUARE;
        for (uint8_t q = 0; q < SQUARES; ++q) {
            if (s.owner[q] != p || s.level[q] == 0) continue;
            if (pick == NO_SQUARE || s.level[q] > s.level[pick]) pick = q;
        }
        if (pick != NO_SQUARE) {
            --s.level[pick];
            s.cash[p] += houseCost(BOARD[pick].group) / 2;
            ev.sold = true;
            continue;
        }
        for (uint8_t q = 0; q < SQUARES; ++q) {
            if (s.owner[q] != p) continue;
            if (pick == NO_SQUARE || BOARD[q].price < BOARD[pick].price) pick = q;
        }
        if (pick == NO_SQUARE) return;
        s.owner[pick] = NOBODY;
        s.cash[p] += BOARD[pick].price / 2;
        ev.sold = true;
    }
}

/* `p` pays `amount` to `to` (NOBODY: into the pot). Selling if it must, and
 * out of the game if even that is not enough. */
void pay(State& s, uint8_t p, int32_t amount, uint8_t to, Event& ev) {
    if (amount <= 0 || !isAlive(s, p)) return;
    raise(s, p, amount, ev);
    int32_t given = amount;
    if (s.cash[p] < amount) {
        given = s.cash[p];   // everything left goes to whoever was owed
        s.alive = static_cast<uint8_t>(s.alive & ~(1U << p));
        ev.outPlayer = p;
        for (uint8_t q = 0; q < SQUARES; ++q) {
            if (s.owner[q] == p) {
                s.owner[q] = NOBODY;
                s.level[q] = 0;
            }
        }
        s.jail[p] = 0;
    }
    s.cash[p] -= given;
    if (to == NOBODY) {
        s.pot += given;
    } else {
        s.cash[to] += given;
    }
    if (p == s.turn) {
        ev.paid += given;
        if (to != NOBODY) ev.paidTo = to;
    } else if (to == s.turn) {
        ev.got += given;
    }
}

void gain(State& s, uint8_t p, int32_t amount, Event& ev) {
    s.cash[p] += amount;
    if (p == s.turn) ev.got += amount;
}

void sendToJail(State& s, uint8_t p, Event& ev) {
    s.pos[p] = JAIL;
    s.jail[p] = 1;
    s.doubles = 0;
    s.again = false;
    ev.jailed = true;
    ev.landed = JAIL;
}

void land(State& s, uint32_t seed, uint8_t p, Event& ev, bool fromCard);

/* Forward along the ring, collecting for passing (or landing on) Start. */
void moveTo(State& s, uint32_t seed, uint8_t p, uint8_t target, Event& ev, bool fromCard) {
    if (target < s.pos[p] || (target == START && s.pos[p] != START)) {
        gain(s, p, PASS_START, ev);   // wrapped round, or arrived on Start
        ev.passedStart = true;
    }
    s.pos[p] = target;
    ev.landed = target;
    land(s, seed, p, ev, fromCard);
}

void moveBy(State& s, uint32_t seed, uint8_t p, uint8_t steps, Event& ev) {
    ev.from = s.pos[p];
    ev.steps = steps;
    const uint8_t target = static_cast<uint8_t>((s.pos[p] + steps) % SQUARES);
    if (s.pos[p] + steps >= SQUARES) {
        gain(s, p, PASS_START, ev);
        ev.passedStart = true;
    }
    s.pos[p] = target;
    ev.landed = target;
    land(s, seed, p, ev, false);
}

void playCard(State& s, uint32_t seed, uint8_t p, uint8_t card, Event& ev) {
    switch (card) {
        case 0: moveTo(s, seed, p, START, ev, true); break;
        case 1: gain(s, p, 50, ev); break;
        case 2: gain(s, p, 100, ev); break;
        case 3: pay(s, p, 25, NOBODY, ev); break;
        case 4: sendToJail(s, p, ev); break;
        case 5:
            for (uint8_t o = 0; o < s.players; ++o) {
                if (o != p && isAlive(s, o)) pay(s, o, 20, p, ev);
            }
            break;
        case 6:
            for (uint8_t o = 0; o < s.players && isAlive(s, p); ++o) {
                if (o != p && isAlive(s, o)) pay(s, p, 25, o, ev);
            }
            ev.paidTo = NOBODY;   // to everybody: no one name to show
            break;
        case 7: {
            const uint8_t back = static_cast<uint8_t>((s.pos[p] + SQUARES - 3) % SQUARES);
            s.pos[p] = back;   // backwards never passes Start
            ev.landed = back;
            land(s, seed, p, ev, true);
            break;
        }
        case 8: moveTo(s, seed, p, REST, ev, true); break;
        case 9: {
            int32_t houses = 0;
            for (uint8_t q = 0; q < SQUARES; ++q) {
                if (s.owner[q] == p) houses += s.level[q];
            }
            pay(s, p, 25 * houses, NOBODY, ev);
            break;
        }
        case 10: gain(s, p, 75, ev); break;
        case 11: moveTo(s, seed, p, 23, ev, true); break;
        case 12: pay(s, p, 50, NOBODY, ev); break;
        case 13: gain(s, p, 40, ev); break;
        case 14: pay(s, p, 40, NOBODY, ev); break;
        default: moveTo(s, seed, p, 4, ev, true); break;
    }
}

void land(State& s, uint32_t seed, uint8_t p, Event& ev, bool fromCard) {
    const uint8_t at = s.pos[p];
    const Square& sq = BOARD[at];
    switch (sq.kind) {
        case Kind::Street: {
            const uint8_t owner = s.owner[at];
            if (owner == NOBODY) {
                if (s.cash[p] >= sq.price) s.phase = Phase::Buy;
            } else if (owner != p && isAlive(s, owner)) {
                pay(s, p, rent(s, at), owner, ev);
            }
            break;
        }
        case Kind::Lucky:
            if (!fromCard) {
                const uint8_t card = luckyCard(seed, s.luckyDrawn);
                ++s.luckyDrawn;
                ev.card = static_cast<int8_t>(card);
                playCard(s, seed, p, card, ev);
            }
            break;
        case Kind::Toll: pay(s, p, TOLL, NOBODY, ev); break;
        case Kind::Rest:
            if (s.pot > 0) {
                gain(s, p, s.pot, ev);
                s.pot = 0;
            }
            break;
        case Kind::GoToJail: sendToJail(s, p, ev); break;
        default: break;
    }
}

void advanceTurn(State& s) {
    s.doubles = 0;
    s.again = false;
    const uint8_t next = nextAlive(s, s.turn);
    if (next <= s.turn) ++s.round;
    s.turn = next;
    s.phase = Phase::Roll;
}

/* After any choice: whoever is out is out, and the game may be over. */
void settle(State& s, Event& ev) {
    if (aliveCount(s) <= 1) {
        finish(s, ev);
        return;
    }
    if (!isAlive(s, s.turn)) {
        advanceTurn(s);
    }
    if (s.roundLimit != 0 && s.round > s.roundLimit) {
        finish(s, ev);
    }
}

}   // namespace

const Square& square(uint8_t index) { return BOARD[index % SQUARES]; }

uint16_t houseCost(uint8_t group) { return static_cast<uint16_t>(50 * (1 + group / 2)); }

uint8_t partner(uint8_t street) {
    const uint8_t g = BOARD[street].group;
    for (uint8_t q = 0; q < SQUARES; ++q) {
        if (q != street && BOARD[q].kind == Kind::Street && BOARD[q].group == g) return q;
    }
    return street;
}

uint32_t mix(uint32_t x) {
    x ^= x >> 16;
    x *= 0x7FEB352DU;
    x ^= x >> 15;
    x *= 0x846CA68BU;
    x ^= x >> 16;
    return x;
}

void dice(uint32_t seed, uint16_t roll, uint8_t out[2]) {
    for (uint8_t k = 0; k < 2; ++k) {
        const uint32_t h = mix(seed ^ mix(static_cast<uint32_t>(roll) * 2U + k + 0x51ED27U));
        out[k] = static_cast<uint8_t>(1 + h % 6);
    }
}

uint8_t luckyCard(uint32_t seed, uint8_t draw) {
    /* A fresh shuffle for every pass through the deck, all from the seed. */
    uint8_t deck[LUCKY_CARDS];
    for (uint8_t i = 0; i < LUCKY_CARDS; ++i) deck[i] = i;
    const uint32_t pass = draw / LUCKY_CARDS;
    for (uint8_t i = LUCKY_CARDS - 1; i > 0; --i) {
        const uint32_t h = mix(seed ^ 0xC0FFEEU ^ mix(pass * 64U + i));
        const uint8_t j = static_cast<uint8_t>(h % (i + 1U));
        const uint8_t t = deck[i];
        deck[i] = deck[j];
        deck[j] = t;
    }
    return deck[draw % LUCKY_CARDS];
}

const char* luckyText(uint8_t card) { return LUCKY_TEXT[card % LUCKY_CARDS]; }

void reset(State& s, uint8_t players, uint8_t first, uint8_t roundLimit) {
    memset(&s, 0, sizeof(s));
    if (players < 2) players = 2;
    if (players > MAX_PLAYERS) players = MAX_PLAYERS;
    s.players = players;
    s.alive = static_cast<uint8_t>((1U << players) - 1U);
    for (uint8_t p = 0; p < players; ++p) {
        s.cash[p] = START_CASH;
    }
    memset(s.owner, NOBODY, sizeof(s.owner));
    s.turn = first < players ? first : 0;
    s.phase = Phase::Roll;
    s.round = 1;
    s.roundLimit = roundLimit;
    s.winner = NOBODY;
}

uint8_t aliveCount(const State& s) {
    uint8_t n = 0;
    for (uint8_t p = 0; p < s.players; ++p) n = static_cast<uint8_t>(n + (isAlive(s, p) ? 1 : 0));
    return n;
}

bool ownsGroup(const State& s, uint8_t player, uint8_t group) {
    uint8_t n = 0;
    for (uint8_t q = 0; q < SQUARES; ++q) {
        if (BOARD[q].kind != Kind::Street || BOARD[q].group != group) continue;
        if (s.owner[q] != player) return false;
        ++n;
    }
    return n == 2;
}

int32_t rent(const State& s, uint8_t street) {
    const Square& sq = BOARD[street];
    const uint8_t owner = s.owner[street];
    if (sq.kind != Kind::Street || owner == NOBODY) return 0;
    const int32_t base = sq.price / 10;
    const uint8_t level = s.level[street];
    if (level == 0) return ownsGroup(s, owner, sq.group) ? base * 2 : base;
    return base * RENT_TIMES[level];
}

bool canBuild(const State& s, uint8_t street) {
    if (street >= SQUARES || (s.phase != Phase::Roll && s.phase != Phase::After)) return false;
    const Square& sq = BOARD[street];
    if (sq.kind != Kind::Street || s.owner[street] != s.turn) return false;
    if (!ownsGroup(s, s.turn, sq.group) || s.level[street] >= MAX_LEVEL) return false;
    if (s.level[street] > s.level[partner(street)]) return false;   // build evenly
    return s.cash[s.turn] >= houseCost(sq.group);
}

int32_t worth(const State& s, uint8_t player) {
    int32_t w = s.cash[player];
    for (uint8_t q = 0; q < SQUARES; ++q) {
        if (s.owner[q] != player) continue;
        w += BOARD[q].price + s.level[q] * houseCost(BOARD[q].group);
    }
    return w;
}

bool legal(const State& s, Act act, uint8_t sq) {
    const uint8_t p = s.turn;
    switch (act) {
        case Act::Roll: return s.phase == Phase::Roll || (s.phase == Phase::After && s.again);
        case Act::PayFine: return s.phase == Phase::Roll && s.jail[p] > 0 && s.cash[p] >= FINE;
        case Act::Buy:
            return s.phase == Phase::Buy && s.cash[p] >= BOARD[s.pos[p]].price;
        case Act::Pass: return s.phase == Phase::Buy;
        case Act::Build: return canBuild(s, sq);
        case Act::End: return s.phase == Phase::After && !s.again;
        default: return false;
    }
}

bool apply(State& s, uint32_t seed, Act act, uint8_t sq, Event& ev) {
    ev = Event{};
    if (!legal(s, act, sq)) return false;
    const uint8_t p = s.turn;
    ev.player = p;
    switch (act) {
        case Act::Roll: {
            uint8_t d[2];
            dice(seed, s.rolls, d);
            ++s.rolls;
            ev.dice[0] = s.dice[0] = d[0];
            ev.dice[1] = s.dice[1] = d[1];
            const uint8_t sum = static_cast<uint8_t>(d[0] + d[1]);
            s.again = false;
            s.phase = Phase::After;
            if (s.jail[p] > 0) {
                if (isDoubles(d)) {
                    s.jail[p] = 0;
                    ev.freed = true;
                    moveBy(s, seed, p, sum, ev);
                } else if (++s.jail[p] > 3) {
                    pay(s, p, FINE, NOBODY, ev);
                    if (isAlive(s, p)) {
                        s.jail[p] = 0;
                        ev.freed = true;
                        moveBy(s, seed, p, sum, ev);
                    }
                }
                break;
            }
            if (isDoubles(d)) {
                if (++s.doubles >= 3) {
                    sendToJail(s, p, ev);
                    break;
                }
            } else {
                s.doubles = 0;
            }
            moveBy(s, seed, p, sum, ev);
            s.again = isDoubles(d) && !ev.jailed && isAlive(s, p);
            break;
        }
        case Act::PayFine:
            pay(s, p, FINE, NOBODY, ev);
            s.jail[p] = 0;
            ev.freed = true;
            break;
        case Act::Buy:
            s.cash[p] -= BOARD[s.pos[p]].price;
            ev.paid = BOARD[s.pos[p]].price;
            s.owner[s.pos[p]] = p;
            ev.bought = true;
            ev.landed = s.pos[p];
            s.phase = Phase::After;
            break;
        case Act::Pass:
            ev.landed = s.pos[p];
            s.phase = Phase::After;
            break;
        case Act::Build:
            s.cash[p] -= houseCost(BOARD[sq].group);
            ev.paid = houseCost(BOARD[sq].group);
            ++s.level[sq];
            ev.built = true;
            ev.landed = sq;
            break;
        case Act::End: advanceTurn(s); break;
        default: return false;
    }
    settle(s, ev);
    return true;
}

Act botChoose(const State& s, uint32_t seed, uint8_t& sq) {
    sq = NO_SQUARE;
    const uint8_t p = s.turn;
    const uint32_t coin = mix(seed ^ 0xB07U ^ (static_cast<uint32_t>(s.rolls) << 8) ^ s.turn);
    if (s.phase == Phase::Buy) {
        const uint8_t at = s.pos[p];
        const int32_t left = s.cash[p] - BOARD[at].price;
        const uint8_t mate = partner(at);
        const bool completes = s.owner[mate] == p;
        if (completes || left >= 150 || (left >= 60 && coin % 3 != 0)) return Act::Buy;
        return Act::Pass;
    }
    if (s.phase == Phase::Roll || s.phase == Phase::After) {
        /* Build on the cheapest colour first, keeping a cushion for rent. */
        for (uint8_t q = 0; q < SQUARES; ++q) {
            if (!canBuild(s, q)) continue;
            if (s.cash[p] - houseCost(BOARD[q].group) >= 250) {
                sq = q;
                return Act::Build;
            }
        }
        if (s.phase == Phase::Roll && s.jail[p] > 0 && s.cash[p] >= FINE + 300) return Act::PayFine;
        if (legal(s, Act::Roll)) return Act::Roll;
        return Act::End;
    }
    return Act::None;
}

namespace Net {
uint32_t tableSeed(uint8_t session, const char* a, const char* b) {
    if (strncmp(a, b, 4) > 0) {
        const char* t = a;
        a = b;
        b = t;
    }
    uint32_t h = 2166136261U ^ session;
    const char* const sides[2] = {a, b};
    for (const char* side : sides) {
        for (uint8_t i = 0; i < 4 && side[i] != 0; ++i) {
            h = (h ^ static_cast<uint8_t>(side[i])) * 16777619U;
        }
        h = (h ^ 0x2C) * 16777619U;
    }
    return mix(h);
}
}   // namespace Net

}   // namespace Mp
