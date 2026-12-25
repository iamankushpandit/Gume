// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#include "MancalaRules.h"

namespace Mancala {

void setUp(Board& board) {
    for (uint8_t i = 0; i < SLOTS; ++i) {
        board.seeds[i] = (i == STORE0 || i == STORE1) ? 0 : START_SEEDS;
    }
    board.turn = 0;
    board.over = false;
}

bool legal(const Board& board, uint8_t pit) {
    return !board.over && pit < SLOTS && ownsPit(board.turn, pit) && board.seeds[pit] > 0;
}

uint16_t legalMask(const Board& board) {
    uint16_t mask = 0;
    for (uint8_t i = 0; i < SLOTS; ++i) {
        if (legal(board, i)) {
            mask = static_cast<uint16_t>(mask | (1u << i));
        }
    }
    return mask;
}

uint8_t seedsOnSide(const Board& board, uint8_t player) {
    uint8_t sum = 0;
    for (uint8_t i = 0; i < SLOTS; ++i) {
        if (ownsPit(player, i)) {
            sum = static_cast<uint8_t>(sum + board.seeds[i]);
        }
    }
    return sum;
}

Sow startSow(Board& board, uint8_t pit) {
    Sow sow{board.turn, pit, pit, board.seeds[pit]};
    board.seeds[pit] = 0;
    return sow;
}

bool stepSow(Board& board, Sow& sow) {
    if (sow.left == 0) {
        return true;
    }
    const uint8_t skip = storeOf(static_cast<uint8_t>(1 - sow.player));
    uint8_t next = static_cast<uint8_t>((sow.at + 1) % SLOTS);
    if (next == skip) {
        next = static_cast<uint8_t>((next + 1) % SLOTS);
    }
    sow.at = next;
    ++board.seeds[next];
    --sow.left;
    return sow.left == 0;
}

Outcome finishSow(Board& board, const Sow& sow) {
    Outcome out{false, SLOTS, 0, false};
    const uint8_t me = sow.player;
    const uint8_t store = storeOf(me);

    if (sow.at == store) {
        out.extraTurn = true;
    } else if (ownsPit(me, sow.at) && board.seeds[sow.at] == 1) {
        const uint8_t across = opposite(sow.at);
        if (board.seeds[across] > 0) {
            out.captureFrom = across;
            out.captured = static_cast<uint8_t>(board.seeds[across] + 1);
            board.seeds[store] = static_cast<uint8_t>(board.seeds[store] + out.captured);
            board.seeds[across] = 0;
            board.seeds[sow.at] = 0;
        }
    }

    if (seedsOnSide(board, 0) == 0 || seedsOnSide(board, 1) == 0) {
        for (uint8_t i = 0; i < SLOTS; ++i) {
            if (ownsPit(0, i)) {
                board.seeds[STORE0] = static_cast<uint8_t>(board.seeds[STORE0] + board.seeds[i]);
                board.seeds[i] = 0;
            } else if (ownsPit(1, i)) {
                board.seeds[STORE1] = static_cast<uint8_t>(board.seeds[STORE1] + board.seeds[i]);
                board.seeds[i] = 0;
            }
        }
        board.over = true;
        out.ended = true;
        out.extraTurn = false;
        return out;
    }

    if (!out.extraTurn) {
        board.turn = static_cast<uint8_t>(1 - me);
    }
    return out;
}

Outcome play(Board& board, uint8_t pit) {
    Sow sow = startSow(board, pit);
    while (!stepSow(board, sow)) {
    }
    return finishSow(board, sow);
}

uint8_t winner(const Board& board) {
    if (board.seeds[STORE0] > board.seeds[STORE1]) return 0;
    if (board.seeds[STORE1] > board.seeds[STORE0]) return 1;
    return DRAW;
}

namespace {

/* A ceiling on one search, whatever the position. The test measures the real
 * cost of the deepest level against it; it is here so that no position can
 * hold a frame, not because one is expected to reach it. */
constexpr uint32_t NODE_LIMIT = 6000;

uint32_t mix(uint32_t x) {
    x ^= x >> 16;
    x *= 0x7feb352dU;
    x ^= x >> 15;
    x *= 0x846ca68bU;
    x ^= x >> 16;
    return x;
}

/* From `me`'s side: the stores first, and a little for seeds still on its
 * own row, which are likely to end up in its store when the game ends. */
int16_t evaluate(const Board& b, uint8_t me) {
    const uint8_t them = static_cast<uint8_t>(1 - me);
    int16_t score = static_cast<int16_t>(4 * (b.seeds[storeOf(me)] - b.seeds[storeOf(them)]));
    if (b.over) {
        const uint8_t w = winner(b);
        return static_cast<int16_t>(score + (w == me ? 1000 : (w == them ? -1000 : 0)));
    }
    score = static_cast<int16_t>(score + seedsOnSide(b, me) - seedsOnSide(b, them));
    return score;
}

struct Search {
    uint8_t me;
    uint32_t nodes;
};

int16_t search(Search& s, const Board& b, uint8_t depth, int16_t alpha, int16_t beta) {
    ++s.nodes;
    if (depth == 0 || b.over || s.nodes >= NODE_LIMIT) {
        return evaluate(b, s.me);
    }
    const bool maximising = b.turn == s.me;
    int16_t best = maximising ? -30000 : 30000;
    for (uint8_t pit = 0; pit < SLOTS; ++pit) {
        if (!legal(b, pit)) continue;
        Board next = b;
        play(next, pit);
        const int16_t v = search(s, next, static_cast<uint8_t>(depth - 1), alpha, beta);
        if (maximising) {
            if (v > best) best = v;
            if (best > alpha) alpha = best;
        } else {
            if (v < best) best = v;
            if (best < beta) beta = best;
        }
        if (alpha >= beta) break;
    }
    return best;
}

}  // namespace

uint8_t chooseMove(const Board& board, uint8_t depth, uint32_t rng, uint32_t* nodes) {
    Search s{board.turn, 0};
    uint8_t best = SLOTS;
    int16_t bestScore = -32000;
    uint32_t bestTie = 0;
    if (depth == 0) depth = 1;
    for (uint8_t pit = 0; pit < SLOTS; ++pit) {
        if (!legal(board, pit)) continue;
        Board next = board;
        play(next, pit);
        const int16_t v = search(s, next, static_cast<uint8_t>(depth - 1), -30000, 30000);
        const uint32_t tie = mix(rng ^ (pit * 0x9e3779b9U));
        if (best == SLOTS || v > bestScore || (v == bestScore && tie > bestTie)) {
            best = pit;
            bestScore = v;
            bestTie = tie;
        }
    }
    if (nodes != nullptr) *nodes = s.nodes;
    return best;
}

}  // namespace Mancala
