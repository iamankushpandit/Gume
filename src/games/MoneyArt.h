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

#include "MoneyCourse.h"

/* WHAT EACH COIN AND NOTE LOOKS LIKE, in the colour it has in circulation.
 *
 * A player who knows their money by its colour -- the lavender hundred-rupee
 * note, the blue twenty-euro, the copper penny -- should find the same colour
 * here. Only the colour is theirs: every note is drawn as a plain card with a
 * blank oval and its value, every coin as a disc, so nothing here is a copy
 * of any country's design. Where a shape is a plain fact a player uses to
 * tell coins apart it is kept: the two-tone euro, pound, rupee and 500-yen
 * coins, and the holes in the 5 and 50 yen.
 *
 * Index-aligned with MoneyCourse::CURRENCIES[c].denoms. tools/gen_screens.py
 * restates these (MONEY_ART); change both. */
namespace MoneyArt {

constexpr uint16_t rgb565(uint8_t r, uint8_t g, uint8_t b) {
    return static_cast<uint16_t>(((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3));
}

/* The metals, as they read on a screen. */
constexpr uint16_t COPPER = rgb565(184, 104, 64);
constexpr uint16_t BRONZE = rgb565(170, 112, 72);
constexpr uint16_t BRASS = rgb565(214, 176, 86);    // nickel-brass, Nordic gold: "gold" coins
constexpr uint16_t STEEL = rgb565(196, 202, 208);   // cupronickel, steel: "silver" coins
constexpr uint16_t ALU = rgb565(214, 218, 222);
constexpr uint16_t PALE_BRASS = rgb565(226, 196, 120);

struct Piece {
    uint16_t body;      // a coin's metal, or a note's colour
    uint16_t centre;    // a two-tone coin's centre; 0 for one metal
    bool hole;          // a coin with a hole through it
};

constexpr Piece coin(uint16_t body) { return Piece{body, 0, false}; }
constexpr Piece twoTone(uint16_t ring, uint16_t centre) { return Piece{ring, centre, false}; }
constexpr Piece holed(uint16_t body) { return Piece{body, 0, true}; }
constexpr Piece note(uint8_t r, uint8_t g, uint8_t b) { return Piece{rgb565(r, g, b), 0, false}; }

constexpr Piece ART[MoneyCourse::CURRENCY_COUNT][MoneyCourse::MAX_DENOMS] = {
    // USD: 1c 5c 10c 25c 50c | $1 $5 $10 $20 $50 $100
    {coin(COPPER), coin(STEEL), coin(STEEL), coin(STEEL), coin(STEEL),
     note(150, 172, 140), note(176, 160, 196), note(226, 176, 120), note(170, 196, 160),
     note(210, 160, 176), note(130, 190, 200)},
    // EUR: 1c 2c 5c 10c 20c 50c 1 2 | 5 10 20 50 100 200
    {coin(COPPER), coin(COPPER), coin(COPPER), coin(BRASS), coin(BRASS), coin(BRASS),
     twoTone(BRASS, STEEL), twoTone(STEEL, BRASS),
     note(170, 172, 176), note(214, 98, 92), note(96, 140, 206), note(236, 150, 72),
     note(110, 178, 120), note(220, 184, 96)},
    // JPY: 1 5 10 50 100 500 | 1000 5000 10000
    {coin(ALU), holed(BRASS), coin(BRONZE), holed(STEEL), coin(STEEL), twoTone(BRASS, PALE_BRASS),
     note(100, 150, 206), note(176, 140, 190), note(176, 140, 100)},
    // GBP: 1p 2p 5p 10p 20p 50p 1 2 | 5 10 20 50
    {coin(COPPER), coin(COPPER), coin(STEEL), coin(STEEL), coin(STEEL), coin(STEEL),
     twoTone(BRASS, STEEL), twoTone(STEEL, BRASS),
     note(96, 176, 170), note(232, 150, 76), note(150, 110, 180), note(210, 90, 90)},
    // CNY: 1 jiao, 5 jiao, 1 yuan | 5 10 20 50 100
    {coin(ALU), coin(BRASS), coin(STEEL),
     note(160, 110, 170), note(80, 110, 160), note(170, 120, 90), note(90, 150, 110),
     note(214, 90, 96)},
    // INR: 1 2 5 10 20 | 50 100 200 500
    {coin(STEEL), coin(STEEL), coin(BRASS), twoTone(BRASS, STEEL), twoTone(BRASS, STEEL),
     note(110, 200, 220), note(176, 160, 210), note(236, 196, 80), note(170, 170, 162)},
};

inline const Piece& piece(uint8_t cur, uint8_t index) {
    return ART[MoneyCourse::clampCurrency(cur)][index < MoneyCourse::MAX_DENOMS ? index : 0];
}

/* Writing on a piece: dark on a light colour, light on a dark one. */
constexpr uint16_t inkOn(uint16_t c) {
    return (((c >> 11) & 0x1F) * 299 / 31 + ((c >> 5) & 0x3F) * 587 / 63 + (c & 0x1F) * 114 / 31) > 470
        ? rgb565(20, 20, 28) : rgb565(245, 245, 245);
}

/* What a coin's or a note's edge is drawn in. */
constexpr uint16_t EDGE = rgb565(8, 8, 24);

/* A colour a little darker, for the line inside a coin's rim or a note's
 * frame. */
constexpr uint16_t darker(uint16_t c) {
    return static_cast<uint16_t>((((c >> 11) & 0x1F) * 3 / 4) << 11 | (((c >> 5) & 0x3F) * 3 / 4) << 5 |
                                 ((c & 0x1F) * 3 / 4));
}
constexpr uint16_t lighter(uint16_t c) {
    return static_cast<uint16_t>((((c >> 11) & 0x1F) + (31 - ((c >> 11) & 0x1F)) / 3) << 11 |
                                 (((c >> 5) & 0x3F) + (63 - ((c >> 5) & 0x3F)) / 3) << 5 |
                                 ((c & 0x1F) + (31 - (c & 0x1F)) / 3));
}

}   // namespace MoneyArt
