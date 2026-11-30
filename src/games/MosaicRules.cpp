// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#include "MosaicRules.h"

/* Pure: <stdint.h> through the header and nothing else. See MosaicRules.h. */

namespace Mo {

namespace {

constexpr int16_t FLOOR_COST[FLOOR_SLOTS] = {1, 1, 2, 2, 2, 3, 3};

uint32_t mix(uint32_t x) {
    x ^= x >> 16;
    x *= 0x7FEB352DU;
    x ^= x >> 15;
    x *= 0x846CA68BU;
    x ^= x >> 16;
    return x;
}

/* The game's one generator: every draw from the bag steps State::rng. */
uint32_t next(State& s) {
    s.rng = mix(s.rng + 0x9E3779B9U);
    return s.rng;
}

uint8_t bagTotal(const State& s) {
    uint8_t n = 0;
    for (uint8_t c = 0; c < COLOURS; ++c) n = static_cast<uint8_t>(n + s.bag[c]);
    return n;
}

/* One tile from the bag, refilling it from the box when it runs dry; NONE
 * when both are empty. */
uint8_t draw(State& s) {
    if (bagTotal(s) == 0) {
        for (uint8_t c = 0; c < COLOURS; ++c) {
            s.bag[c] = static_cast<uint8_t>(s.bag[c] + s.box[c]);
            s.box[c] = 0;
        }
    }
    const uint8_t total = bagTotal(s);
    if (total == 0) return NONE;
    uint8_t pick = static_cast<uint8_t>(next(s) % total);
    for (uint8_t c = 0; c < COLOURS; ++c) {
        if (pick < s.bag[c]) {
            --s.bag[c];
            return c;
        }
        pick = static_cast<uint8_t>(pick - s.bag[c]);
    }
    return NONE;
}

void toFloor(State& s, Player& pl, uint8_t what) {
    if (pl.floorCount < FLOOR_SLOTS) {
        pl.floor[pl.floorCount++] = what;
    } else if (what < COLOURS) {
        ++s.box[what];   // a full floor loses the tile without charging for it
    }
}

uint8_t fullRows(const Player& pl) {
    uint8_t n = 0;
    for (uint8_t r = 0; r < ROWS; ++r) {
        if (pl.wall[r] == 0x1F) ++n;
    }
    return n;
}

}   // namespace

int16_t floorCost(uint8_t i) {
    return i < FLOOR_SLOTS ? FLOOR_COST[i] : 0;
}

int16_t floorPenalty(uint8_t count) {
    int16_t total = 0;
    for (uint8_t i = 0; i < count && i < FLOOR_SLOTS; ++i) total = static_cast<int16_t>(total + FLOOR_COST[i]);
    return total;
}

void newGame(State& s, uint32_t seed, uint8_t starter) {
    for (uint8_t c = 0; c < COLOURS; ++c) {
        s.bag[c] = PER_COLOUR;
        s.box[c] = 0;
        s.middle[c] = 0;
    }
    for (uint8_t i = 0; i < PLATES; ++i) {
        for (uint8_t k = 0; k < PER_PLATE; ++k) s.plate[i][k] = NONE;
    }
    for (uint8_t p = 0; p < PLAYERS; ++p) {
        Player& pl = s.p[p];
        for (uint8_t r = 0; r < ROWS; ++r) {
            pl.rowColour[r] = NONE;
            pl.rowCount[r] = 0;
            pl.wall[r] = 0;
        }
        for (uint8_t k = 0; k < FLOOR_SLOTS; ++k) pl.floor[k] = NONE;
        pl.floorCount = 0;
        pl.score = 0;
    }
    s.tokenInMiddle = false;
    s.starter = static_cast<uint8_t>(starter % PLAYERS);
    s.turn = s.starter;
    s.round = 0;
    s.over = false;
    s.rng = mix(seed ^ 0xA5A5F00DU);
    startRound(s);
}

bool startRound(State& s) {
    bool any = false;
    for (uint8_t i = 0; i < PLATES; ++i) {
        for (uint8_t k = 0; k < PER_PLATE; ++k) {
            s.plate[i][k] = draw(s);
            if (s.plate[i][k] != NONE) any = true;
        }
    }
    for (uint8_t c = 0; c < COLOURS; ++c) s.middle[c] = 0;
    s.tokenInMiddle = true;
    s.turn = s.starter;
    ++s.round;
    return any;
}

uint8_t available(const State& s, uint8_t source, uint8_t colour) {
    if (colour >= COLOURS) return 0;
    if (source == MIDDLE) return s.middle[colour];
    if (source >= PLATES) return 0;
    uint8_t n = 0;
    for (uint8_t k = 0; k < PER_PLATE; ++k) {
        if (s.plate[source][k] == colour) ++n;
    }
    return n;
}

Refusal refusal(const Player& pl, uint8_t colour, uint8_t row) {
    if (row == FLOOR) return Refusal::None;
    if (row > FLOOR || colour >= COLOURS) return Refusal::NoTiles;
    if (pl.wall[row] & (1U << wallColumn(row, colour))) return Refusal::OnWall;
    if (pl.rowColour[row] != NONE && pl.rowColour[row] != colour) return Refusal::OtherColour;
    if (pl.rowCount[row] >= row + 1) return Refusal::RowFull;
    return Refusal::None;
}

bool legal(const State& s, const Move& m) {
    if (s.over || m.colour >= COLOURS || m.row > FLOOR) return false;
    if (available(s, m.source, m.colour) == 0) return false;
    return refusal(s.p[s.turn], m.colour, m.row) == Refusal::None;
}

uint8_t legalMoves(const State& s, Move* out, uint8_t cap) {
    uint8_t n = 0;
    for (uint8_t src = 0; src <= MIDDLE; ++src) {
        for (uint8_t c = 0; c < COLOURS; ++c) {
            if (available(s, src, c) == 0) continue;
            for (uint8_t r = 0; r <= FLOOR; ++r) {
                const Move m{src, c, r};
                if (!legal(s, m)) continue;
                if (n < cap) out[n] = m;
                ++n;
            }
        }
    }
    return n < cap ? n : cap;
}

bool play(State& s, const Move& m) {
    if (!legal(s, m)) return false;
    Player& pl = s.p[s.turn];
    uint8_t taken = 0;
    if (m.source == MIDDLE) {
        taken = s.middle[m.colour];
        s.middle[m.colour] = 0;
        if (s.tokenInMiddle) {
            s.tokenInMiddle = false;
            toFloor(s, pl, TOKEN);
        }
    } else {
        for (uint8_t k = 0; k < PER_PLATE; ++k) {
            const uint8_t t = s.plate[m.source][k];
            if (t == NONE) continue;
            if (t == m.colour) {
                ++taken;
            } else {
                ++s.middle[t];
            }
            s.plate[m.source][k] = NONE;
        }
    }
    if (m.row < ROWS) {
        const uint8_t space = static_cast<uint8_t>(m.row + 1 - pl.rowCount[m.row]);
        const uint8_t placed = taken < space ? taken : space;
        pl.rowColour[m.row] = m.colour;
        pl.rowCount[m.row] = static_cast<uint8_t>(pl.rowCount[m.row] + placed);
        taken = static_cast<uint8_t>(taken - placed);
    }
    while (taken-- > 0) toFloor(s, pl, m.colour);
    s.turn = static_cast<uint8_t>((s.turn + 1) % PLAYERS);
    return true;
}

bool roundOver(const State& s) {
    for (uint8_t c = 0; c < COLOURS; ++c) {
        if (s.middle[c]) return false;
    }
    for (uint8_t i = 0; i < PLATES; ++i) {
        for (uint8_t k = 0; k < PER_PLATE; ++k) {
            if (s.plate[i][k] != NONE) return false;
        }
    }
    return true;
}

int16_t placementPoints(const uint8_t wall[ROWS], uint8_t r, uint8_t col) {
    auto filled = [&](int8_t rr, int8_t cc) {
        return rr >= 0 && rr < ROWS && cc >= 0 && cc < COLOURS && (wall[rr] & (1U << cc));
    };
    int16_t h = 1;
    for (int8_t c = static_cast<int8_t>(col - 1); filled(static_cast<int8_t>(r), c); --c) ++h;
    for (int8_t c = static_cast<int8_t>(col + 1); filled(static_cast<int8_t>(r), c); ++c) ++h;
    int16_t v = 1;
    for (int8_t rr = static_cast<int8_t>(r - 1); filled(rr, static_cast<int8_t>(col)); --rr) ++v;
    for (int8_t rr = static_cast<int8_t>(r + 1); filled(rr, static_cast<int8_t>(col)); ++rr) ++v;
    if (h == 1 && v == 1) return 1;
    return static_cast<int16_t>((h > 1 ? h : 0) + (v > 1 ? v : 0));
}

int16_t tileRow(State& s, uint8_t player, uint8_t r, uint8_t& col) {
    Player& pl = s.p[player];
    if (r >= ROWS || pl.rowColour[r] == NONE || pl.rowCount[r] < r + 1) return -1;
    const uint8_t c = pl.rowColour[r];
    col = wallColumn(r, c);
    pl.wall[r] = static_cast<uint8_t>(pl.wall[r] | (1U << col));
    s.box[c] = static_cast<uint8_t>(s.box[c] + r);   // all but the one on the wall
    pl.rowColour[r] = NONE;
    pl.rowCount[r] = 0;
    const int16_t pts = placementPoints(pl.wall, r, col);
    pl.score = static_cast<int16_t>(pl.score + pts);
    return pts;
}

int16_t clearFloor(State& s, uint8_t player) {
    Player& pl = s.p[player];
    const int16_t cost = floorPenalty(pl.floorCount);
    for (uint8_t k = 0; k < pl.floorCount; ++k) {
        const uint8_t t = pl.floor[k];
        if (t == TOKEN) {
            s.starter = player;
        } else if (t < COLOURS) {
            ++s.box[t];
        }
        pl.floor[k] = NONE;
    }
    pl.floorCount = 0;
    const int16_t lost = pl.score < cost ? pl.score : cost;
    pl.score = static_cast<int16_t>(pl.score - lost);
    return lost;
}

bool gameEnds(const State& s) {
    for (uint8_t p = 0; p < PLAYERS; ++p) {
        if (fullRows(s.p[p]) > 0) return true;
    }
    return false;
}

Bonus bonusFor(const Player& pl) {
    Bonus b{0, 0, 0};
    b.rows = fullRows(pl);
    for (uint8_t col = 0; col < COLOURS; ++col) {
        bool full = true;
        for (uint8_t r = 0; r < ROWS; ++r) {
            if (!(pl.wall[r] & (1U << col))) full = false;
        }
        if (full) ++b.columns;
    }
    for (uint8_t c = 0; c < COLOURS; ++c) {
        bool all = true;
        for (uint8_t r = 0; r < ROWS; ++r) {
            if (!(pl.wall[r] & (1U << wallColumn(r, c)))) all = false;
        }
        if (all) ++b.colours;
    }
    return b;
}

void finishGame(State& s) {
    if (s.over) return;
    for (uint8_t p = 0; p < PLAYERS; ++p) {
        s.p[p].score = static_cast<int16_t>(s.p[p].score + bonusFor(s.p[p]).points());
    }
    s.over = true;
}

uint8_t winner(const State& s) {
    const Player& a = s.p[0];
    const Player& b = s.p[1];
    if (a.score != b.score) return a.score > b.score ? 0 : 1;
    const uint8_t ra = fullRows(a);
    const uint8_t rb = fullRows(b);
    if (ra != rb) return ra > rb ? 0 : 1;
    return NONE;
}

void endRound(State& s) {
    for (uint8_t r = 0; r < ROWS; ++r) {
        for (uint8_t p = 0; p < PLAYERS; ++p) {
            uint8_t col = 0;
            tileRow(s, p, r, col);
        }
    }
    for (uint8_t p = 0; p < PLAYERS; ++p) clearFloor(s, p);
    if (gameEnds(s) || !startRound(s)) finishGame(s);
}

void census(const State& s, uint8_t out[COLOURS]) {
    for (uint8_t c = 0; c < COLOURS; ++c) {
        out[c] = static_cast<uint8_t>(s.bag[c] + s.box[c] + s.middle[c]);
    }
    for (uint8_t i = 0; i < PLATES; ++i) {
        for (uint8_t k = 0; k < PER_PLATE; ++k) {
            if (s.plate[i][k] < COLOURS) ++out[s.plate[i][k]];
        }
    }
    for (uint8_t p = 0; p < PLAYERS; ++p) {
        const Player& pl = s.p[p];
        for (uint8_t r = 0; r < ROWS; ++r) {
            if (pl.rowColour[r] < COLOURS) out[pl.rowColour[r]] = static_cast<uint8_t>(out[pl.rowColour[r]] + pl.rowCount[r]);
            for (uint8_t col = 0; col < COLOURS; ++col) {
                if (pl.wall[r] & (1U << col)) ++out[wallColour(r, col)];
            }
        }
        for (uint8_t k = 0; k < pl.floorCount; ++k) {
            if (pl.floor[k] < COLOURS) ++out[pl.floor[k]];
        }
    }
}

uint32_t tableSeed(uint8_t session, const char* idA, const char* idB) {
    /* Sorted, so both consoles hash the same bytes whichever of them asked. */
    bool aFirst = true;
    for (uint8_t i = 0; i < 4; ++i) {
        if (idA[i] != idB[i]) {
            aFirst = static_cast<uint8_t>(idA[i]) < static_cast<uint8_t>(idB[i]);
            break;
        }
        if (idA[i] == 0) break;
    }
    const char* ids[2] = {aFirst ? idA : idB, aFirst ? idB : idA};
    uint32_t h = 2166136261U ^ (0x7173U * ((session & 0x3FU) + 1U));
    for (const char* id : ids) {
        for (uint8_t i = 0; i < 4 && id[i] != 0; ++i) {
            h = (h ^ static_cast<uint8_t>(id[i])) * 16777619U;   // FNV-1a
        }
    }
    return mix(h);
}

namespace Net {
bool decode(uint8_t from, uint8_t to, Move& out) {
    if (to < TO_BASE || to > TO_BASE + FLOOR) return false;
    const uint8_t source = static_cast<uint8_t>(from / 8);
    const uint8_t colour = static_cast<uint8_t>(from % 8);
    if (source > MIDDLE || colour >= COLOURS) return false;
    out = Move{source, colour, static_cast<uint8_t>(to - TO_BASE)};
    return true;
}
}   // namespace Net

/* ---- the computer ------------------------------------------------------
 *
 * One ply, scored in tenths. Greedy on purpose: a computer that plans the
 * opponent's floor is no fun to lose to at this age, and one that never
 * finishes a row is no fun to beat. */
Move chooseMove(const State& s, uint32_t seed) {
    Move moves[MAX_MOVES];
    const uint8_t n = legalMoves(s, moves, MAX_MOVES);
    const Player& pl = s.p[s.turn];
    int32_t best = -1000000;
    Move pick = n ? moves[0] : Move{MIDDLE, 0, FLOOR};
    for (uint8_t i = 0; i < n; ++i) {
        const Move& m = moves[i];
        const uint8_t take = available(s, m.source, m.colour);
        int32_t v = 0;
        uint8_t overflow = take;
        if (m.row < ROWS) {
            const uint8_t cap = static_cast<uint8_t>(m.row + 1);
            const uint8_t space = static_cast<uint8_t>(cap - pl.rowCount[m.row]);
            const uint8_t placed = take < space ? take : space;
            overflow = static_cast<uint8_t>(take - placed);
            if (pl.rowCount[m.row] + placed == cap) {
                uint8_t wall[ROWS];
                for (uint8_t r = 0; r < ROWS; ++r) wall[r] = pl.wall[r];
                const uint8_t col = wallColumn(m.row, m.colour);
                wall[m.row] = static_cast<uint8_t>(wall[m.row] | (1U << col));
                v += 40 + placementPoints(wall, m.row, col) * 25;
            } else {
                /* Progress, a little less for a row left hungry. */
                v += placed * 12 - (cap - pl.rowCount[m.row] - placed) * 4;
            }
            /* The middle columns of the wall join up more often. */
            const uint8_t col = wallColumn(m.row, m.colour);
            if (col >= 1 && col <= 3) v += 3;
        } else {
            v -= 30;   // the floor on purpose is a last resort
        }
        /* Every tile that falls costs what its slot would. */
        uint8_t slot = pl.floorCount;
        if (m.source == MIDDLE && s.tokenInMiddle) {
            v -= floorCost(slot) * 22 - 6;   // the token is worth something: you start next
            ++slot;
        }
        for (uint8_t k = 0; k < overflow; ++k, ++slot) v -= floorCost(slot) * 25 + (slot >= FLOOR_SLOTS ? 4 : 0);
        v += static_cast<int32_t>(mix(seed + i * 0x9E37U) % 9);   // a little noise
        if (v > best) {
            best = v;
            pick = m;
        }
    }
    return pick;
}

}   // namespace Mo
