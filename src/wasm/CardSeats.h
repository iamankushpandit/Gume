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
#include <string.h>

#include <initializer_list>

/* The consoles nearby, as a card game is given them: seats 0 to 7.
 *
 * Every console in range hears the four characters another is known by, and
 * a game does not need them: it needs to tell one console from another, and
 * to show a player which is which. So the console keeps them here, and a game
 * gets a number that is good while it is open. It shows one with
 * near_label(), and the console draws it.
 *
 * A seat keeps its console as long as the game is open. Only when all eight
 * are taken and another console comes does one change hands, and never the
 * seat of a console this game is dealing with.
 *
 * A game saved between two consoles has to find the same one again, so the
 * console writes that seat's characters in front of what the game saves and
 * never hands them back (head(), readHead()). They are in the file, in the
 * game's own folder on the card, and not in the console.
 *
 * Pure C++, no Arduino: tested by test/host/card_seats_test.cpp. */
namespace CardSeats {

constexpr uint8_t SEATS = 8;
constexpr uint8_t ID = 4;
constexpr int8_t NOBODY = -1;

/* The head of a saved game: what it is, how many consoles, and each one's
 * characters. One or none now; a table of more would be a larger count. */
constexpr uint8_t FORMAT = 0xC1;
constexpr uint8_t HEAD_MOST = 2 + ID;

inline bool isId(const char* s) {
    if (!s) return false;
    for (uint8_t i = 0; i < ID; ++i) {
        if (!((s[i] >= '0' && s[i] <= '9') || (s[i] >= 'A' && s[i] <= 'F') || (s[i] >= 'a' && s[i] <= 'f'))) return false;
    }
    return true;
}

class Table {
public:
    /* The console in a seat, or nullptr. */
    const char* idOf(int32_t seat) const {
        return seat >= 0 && seat < SEATS && id_[seat][0] ? id_[seat] : nullptr;
    }
    int8_t find(const char* id) const {
        for (uint8_t i = 0; isId(id) && i < SEATS; ++i) {
            if (memcmp(id_[i], id, ID) == 0) return static_cast<int8_t>(i);
        }
        return NOBODY;
    }

    /* A look round the room: nobody is heard until said so. */
    void look() { heard_ = 0; }
    bool heard(int32_t seat) const { return idOf(seat) && (heard_ >> seat & 1); }
    /* A console that had a seat is heard, before any new one is given one. */
    int8_t hear(const char* id) {
        const int8_t seat = find(id);
        if (seat >= 0) heard_ = static_cast<uint8_t>(heard_ | 1u << seat);
        return seat;
    }
    /* A seat for a console: its own, a free one, or that of one that is not
     * heard. `must`: one that is, where nothing else is left. */
    int8_t sit(const char* id, bool must = false) {
        if (!isId(id)) return NOBODY;
        int8_t seat = hear(id);
        for (uint8_t pass = 0; seat < 0 && pass < (must ? 3 : 2); ++pass) {
            for (uint8_t i = 0; seat < 0 && i < SEATS; ++i) {
                const bool kept = i == partner_ || i == with_ || i == asked_;
                if (!id_[i][0] || (pass > 0 && !kept && (pass > 1 || !heard(i)))) seat = static_cast<int8_t>(i);
            }
        }
        if (seat < 0) return NOBODY;
        memcpy(id_[seat], id, ID);
        id_[seat][ID] = 0;
        heard_ = static_cast<uint8_t>(heard_ | 1u << seat);
        return seat;
    }

    /* The console this game is playing, and the one it has asked to. */
    void playing(int32_t seat) { if (idOf(seat)) with_ = static_cast<int8_t>(seat); }
    void asked(int32_t seat) { asked_ = idOf(seat) ? static_cast<int8_t>(seat) : NOBODY; }

    /* Two consoles that ask each other in the same moment: the one with the
     * greater characters takes its question back, as in every built-in game
     * (ChessGame::answerCrossedInvite()). True on exactly one of the two, and
     * only while both are asking. */
    bool giveWay(int32_t seat, const char* self) const {
        return seat >= 0 && seat == asked_ && isId(self) && memcmp(self, id_[seat], ID) > 0;
    }

    /* What is written in front of a game saved with this seat. */
    uint8_t head(int32_t seat, uint8_t (&out)[HEAD_MOST]) {
        const char* id = idOf(seat);
        partner_ = id ? static_cast<int8_t>(seat) : NOBODY;
        out[0] = FORMAT;
        out[1] = id ? 1 : 0;
        if (id) memcpy(out + 2, id, ID);
        return headBytes_ = static_cast<uint8_t>(2 + (id ? ID : 0));
    }
    /* What was found in front of one: its console has a seat from now on,
     * heard or not. */
    void readHead(const uint8_t* raw, int32_t got) {
        headBytes_ = 0;
        partner_ = NOBODY;
        if (got < 2 || raw[0] != FORMAT || got < 2 + raw[1] * ID) return;
        headBytes_ = static_cast<uint8_t>(2 + raw[1] * ID);
        const char* id = reinterpret_cast<const char*>(raw + 2);
        if (raw[1] == 0 || !isId(id)) return;
        const bool was = find(id) >= 0 && heard(find(id));
        partner_ = sit(id, true);
        if (!was && partner_ >= 0) heard_ = static_cast<uint8_t>(heard_ & ~(1u << partner_));
    }
    void forget() {
        headBytes_ = 0;
        partner_ = NOBODY;
    }
    int8_t partner() const { return partner_; }
    uint8_t headBytes() const { return headBytes_; }   // 0: no saved game of ours

private:
    char id_[SEATS][ID + 1] = {};
    uint8_t heard_ = 0;
    int8_t partner_ = NOBODY, with_ = NOBODY, asked_ = NOBODY;
    uint8_t headBytes_ = 0;
};

/* A number both consoles of a game work out alike, whichever of them asks:
 * from the game's session and both their characters. What the built-in games
 * deal and roll from (Bg::tableSeed() and its like); 0 with no console. */
inline uint32_t seed(uint8_t session, const char* a, const char* b) {
    if (!isId(a) || !isId(b)) return 0;
    const bool first = memcmp(a, b, ID) < 0;
    uint32_t h = 2166136261u ^ (0xCA4Du * ((session & 0x3Fu) + 1u));
    for (const char* id : {first ? a : b, first ? b : a}) {
        for (uint8_t i = 0; i < ID; ++i) h = (h ^ static_cast<uint8_t>(id[i])) * 16777619u;   // FNV-1a
    }
    h ^= h >> 16;
    h *= 0x7FEB352Du;
    h ^= h >> 15;
    h *= 0x846CA68Bu;
    return h ^ h >> 16;
}

}  // namespace CardSeats
