// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#pragma once

#include <stddef.h>
#include <stdint.h>

/* When a look at the slot has to list the card again. Pure and header-only,
 * so test/host/card_look_test.cpp compiles it as it is; WasmFilesEsp32.cpp
 * looks with it.
 *
 * Listing a card reads and hashes every game on it, so a card left in is
 * listed once. What a look compares used to be whether a card was in, a yes
 * or no: one card changed for another between two looks, or while a screen
 * other than the launcher was up, answered yes both times and was never
 * listed. So a look also takes a Print of the card, cheap enough for every
 * look: each game's folder name, the size and time of its game.wasm, and
 * its game.txt whole.
 *
 * game.txt is read rather than only measured because the time says nothing
 * for the games a release ships: every file in that zip has the one fixed
 * date (tools/pack_card_games.py), so a newer game.wasm of the same size
 * would look the same. Its listing names its SHA-256, and that differs. */
namespace CardLook {

class Print {
public:
    /* One game: its folder's name, then its files as they are read. */
    void game(const char* name) {
        while (*name) byte(static_cast<uint8_t>(*name++));
        byte(0);   // "ab" + "c" is not "a" + "bc"
    }
    void file(uint32_t bytes, uint32_t modified) {
        number(bytes);
        number(modified);
    }
    void text(const uint8_t* data, size_t len) {
        for (size_t i = 0; i < len; ++i) byte(data[i]);
    }
    uint32_t value() const { return hash_; }

private:
    void byte(uint8_t b) { hash_ = (hash_ ^ b) * 16777619u; }   // FNV-1a
    void number(uint32_t n) {
        for (uint8_t shift = 0; shift < 32; shift += 8) byte(static_cast<uint8_t>(n >> shift));
    }
    uint32_t hash_ = 2166136261u;
};

/* What one look found. */
struct Seen {
    bool looked = false;    // false until the first look
    bool card = false;      // a card is in the slot
    uint32_t readers = 0;   // WasmFiles::readOnly()'s number: who may read what
    uint32_t print = 0;     // Print::value(), 0 with no card
    bool whole = true;      // the listing made for it was not cut short
};

/* Whether a listing made between two prints of a card read all of it. The
 * listing mounts the card for itself, so a card pulled, or making bad
 * contact, in the meantime gives a short list or none -- and back in the
 * slot by the next look it has the print it had. `listed` is whether the
 * listing found a card in the slot, `after` a look taken when it was done.
 * With no card before, only `listed` says anything. */
constexpr bool readWhole(const Seen& before, bool listed, const Seen& after) {
    return before.card == listed && (!before.card || (after.card && after.print == before.print));
}

/* Whether the card is listed again: the first look, a listing cut short, a
 * card in or out, another card or other files on the same one, or another
 * reader. */
constexpr bool listAgain(const Seen& last, const Seen& now) {
    return !last.looked || !last.whole || last.card != now.card || last.readers != now.readers || last.print != now.print;
}

/* Whether a card has just gone into an empty slot, which is what "Reading
 * the card" is said for: not the first look, not a change of who is
 * playing, not a card whose files changed. */
constexpr bool arrived(const Seen& last, const Seen& now) { return last.looked && !last.card && now.card; }

}  // namespace CardLook
