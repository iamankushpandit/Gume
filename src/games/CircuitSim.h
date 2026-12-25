// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#pragma once

/* The circuit under Circuits: a small lattice of places a part can sit, and
 * the arithmetic that says what happens when the power goes on.
 *
 * Pure C++ with no Arduino in it, so test/host/circuits_course_test.cpp can
 * build it with any compiler.
 *
 * The lattice is COLS x ROWS junctions with an edge between every pair of
 * neighbours. Every edge holds one Part. The answer is worked out the way a
 * circuit simulator does it -- nodal analysis: every part is a conductance
 * between its two junctions, a cell is a source with a very small resistance
 * of its own, and one linear system gives every junction its voltage. That
 * is what lets the same code answer the first level (is there a loop?) and
 * the last (how many amps through two resistors side by side?). */

#include <stdint.h>

namespace Circuit {

constexpr uint8_t COLS = 4;
constexpr uint8_t ROWS = 3;
constexpr uint8_t NODES = COLS * ROWS;
constexpr uint8_t H_EDGES = (COLS - 1) * ROWS;
constexpr uint8_t V_EDGES = COLS * (ROWS - 1);
constexpr uint8_t EDGES = H_EDGES + V_EDGES;

enum class Part : uint8_t {
    None,      // no trace here at all
    Gap,       // an empty socket
    Wire,
    Bulb,
    Switch,
    Cell,      // + at the edge's first junction
    CellRev,   // + at its second
    Meter,     // an ammeter: a wire that is read
    Coin,
    Nail,
    Eraser,
    Stick,
    R1,
    R2,
    R3,
    R4,
    R6,
    R12,
};

/* A cell the player places. A puzzle's own battery states its voltage. */
constexpr uint8_t CELL_VOLTS = 3;
/* A bulb is made for one cell: 3 ohms, so 1 A at 3 V is full brightness. */
constexpr double BULB_OHMS = 3.0;
/* A wire, a closed switch, a meter, a coin and a cell's own inside. Small
 * enough that a meter reads the round number, large enough to solve. */
constexpr double WIRE_OHMS = 1e-5;
constexpr double SHORT_AMPS = 100.0;
constexpr double LIVE_AMPS = 0.02;

enum Glow : uint8_t { GLOW_OFF, GLOW_DIM, GLOW_BRIGHT, GLOW_BLOWN };

constexpr bool isHorizontal(uint8_t edge) { return edge < H_EDGES; }
/* An edge's two junctions: the left or upper one first. */
constexpr uint8_t edgeA(uint8_t edge) {
    return isHorizontal(edge)
        ? static_cast<uint8_t>((edge / (COLS - 1)) * COLS + edge % (COLS - 1))
        : static_cast<uint8_t>(edge - H_EDGES);
}
constexpr uint8_t edgeB(uint8_t edge) {
    return isHorizontal(edge) ? static_cast<uint8_t>(edgeA(edge) + 1)
                              : static_cast<uint8_t>(edgeA(edge) + COLS);
}
constexpr uint8_t hEdge(uint8_t row, uint8_t col) {
    return static_cast<uint8_t>(row * (COLS - 1) + col);
}
constexpr uint8_t vEdge(uint8_t row, uint8_t col) {
    return static_cast<uint8_t>(H_EDGES + row * COLS + col);
}

constexpr bool isCell(Part p) { return p == Part::Cell || p == Part::CellRev; }
constexpr uint8_t resistorOhms(Part p) {
    return p == Part::R1 ? 1 : p == Part::R2 ? 2 : p == Part::R3 ? 3 : p == Part::R4 ? 4
         : p == Part::R6 ? 6 : p == Part::R12 ? 12 : 0;
}
/* Something that was tried in the gap and does not conduct. */
constexpr bool isInsulator(Part p) { return p == Part::Eraser || p == Part::Stick; }

/* Ohms between a part's two ends; 0 means no path. */
inline double resistance(Part p, bool switchesClosed) {
    switch (p) {
        case Part::Wire:
        case Part::Meter:
        case Part::Coin:
        case Part::Nail:
        case Part::Cell:
        case Part::CellRev:
            return WIRE_OHMS;
        case Part::Switch:
            return switchesClosed ? WIRE_OHMS : 0.0;
        case Part::Bulb:
            return BULB_OHMS;
        default:
            return static_cast<double>(resistorOhms(p));
    }
}

struct Board {
    Part part[EDGES];
    /* A socket the player fills; everything else is soldered down. */
    bool slot[EDGES];
    /* What the puzzle's own battery gives. */
    uint8_t volts;
};

struct Sim {
    float amps[EDGES];
    uint8_t glow[EDGES];
    bool shorted;
    bool flowing;
    uint8_t bright;
    uint8_t dim;
    uint8_t blown;
    /* The first meter's reading, or -1 with no meter on the board. */
    int32_t meterMilliAmps;

    bool live(uint8_t edge) const { return amps[edge] > static_cast<float>(LIVE_AMPS); }
    uint8_t lit() const { return static_cast<uint8_t>(bright + dim + blown); }
};

inline void solve(const Board& board, bool switchesClosed, Sim& out) {
    double m[NODES][NODES + 1];
    for (uint8_t i = 0; i < NODES; ++i) {
        for (uint8_t j = 0; j <= NODES; ++j) m[i][j] = 0.0;
        /* A leak to nowhere, far too small to matter, so that a junction
         * with nothing on it still has an answer. */
        m[i][i] = 1e-6;
    }
    double conductance[EDGES];
    double source[EDGES];
    for (uint8_t e = 0; e < EDGES; ++e) {
        const Part p = board.part[e];
        const double r = resistance(p, switchesClosed);
        conductance[e] = r > 0.0 ? 1.0 / r : 0.0;
        source[e] = 0.0;
        if (conductance[e] == 0.0) continue;
        const uint8_t a = edgeA(e);
        const uint8_t b = edgeB(e);
        m[a][a] += conductance[e];
        m[b][b] += conductance[e];
        m[a][b] -= conductance[e];
        m[b][a] -= conductance[e];
        if (isCell(p)) {
            const double volts = board.slot[e] ? CELL_VOLTS : board.volts;
            /* Positive drives current into junction a. */
            source[e] = (p == Part::Cell ? volts : -volts) * conductance[e];
            m[a][NODES] += source[e];
            m[b][NODES] -= source[e];
        }
    }

    /* Gaussian elimination with partial pivoting; twelve unknowns. */
    for (uint8_t col = 0; col < NODES; ++col) {
        uint8_t pivot = col;
        for (uint8_t row = col + 1; row < NODES; ++row) {
            const double a = m[row][col] < 0 ? -m[row][col] : m[row][col];
            const double best = m[pivot][col] < 0 ? -m[pivot][col] : m[pivot][col];
            if (a > best) pivot = row;
        }
        if (pivot != col) {
            for (uint8_t j = 0; j <= NODES; ++j) {
                const double t = m[col][j];
                m[col][j] = m[pivot][j];
                m[pivot][j] = t;
            }
        }
        const double d = m[col][col];
        if (d == 0.0) continue;
        for (uint8_t row = 0; row < NODES; ++row) {
            if (row == col || m[row][col] == 0.0) continue;
            const double f = m[row][col] / d;
            for (uint8_t j = col; j <= NODES; ++j) m[row][j] -= f * m[col][j];
        }
    }
    double v[NODES];
    for (uint8_t i = 0; i < NODES; ++i) v[i] = m[i][i] != 0.0 ? m[i][NODES] / m[i][i] : 0.0;

    out.shorted = false;
    out.flowing = false;
    out.bright = out.dim = out.blown = 0;
    out.meterMilliAmps = -1;
    for (uint8_t e = 0; e < EDGES; ++e) {
        double amps = conductance[e] * (v[edgeA(e)] - v[edgeB(e)]) - source[e];
        if (amps < 0) amps = -amps;
        out.amps[e] = static_cast<float>(amps);
        out.glow[e] = GLOW_OFF;
        const Part p = board.part[e];
        if (isCell(p)) {
            if (amps > SHORT_AMPS) out.shorted = true;
            if (amps > LIVE_AMPS) out.flowing = true;
        }
        if (p == Part::Meter && out.meterMilliAmps < 0) {
            out.meterMilliAmps = static_cast<int32_t>(amps * 1000.0 + 0.5);
        }
    }
    if (out.shorted) return;
    for (uint8_t e = 0; e < EDGES; ++e) {
        if (board.part[e] != Part::Bulb) continue;
        const float amps = out.amps[e];
        if (amps > 1.25f) {
            out.glow[e] = GLOW_BLOWN;
            ++out.blown;
        } else if (amps >= 0.85f) {
            out.glow[e] = GLOW_BRIGHT;
            ++out.bright;
        } else if (amps >= 0.08f) {
            out.glow[e] = GLOW_DIM;
            ++out.dim;
        }
    }
}

}  // namespace Circuit
