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

#include "wasm/CardSaves.h"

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
 * never hands them back (save(), load()). They are in the file, in the
 * game's own folder on the card, and not in the console.
 *
 * A game between two consoles has a number from 0 to 63, and what another
 * console last said is found by who it is and that number, whichever game it
 * was said in. So the console also keeps which numbers this game came by: it
 * invited that seat with it, was shown an invitation or a Join from it, or
 * has it in its saved game. It hears nothing said under another, and says
 * nothing under one (hold(), shown(), holds()). A new list for each game opened.
 *
 * Pure C++, no Arduino: tested by test/host/card_seats_test.cpp. */
namespace CardSeats {

constexpr uint8_t SEATS = 8;
constexpr uint8_t ID = 4;
constexpr int8_t NOBODY = -1;

constexpr uint8_t PAIRS = 8;
constexpr uint8_t NO_NUMBER = 0xFF;

/* The head of a saved game: what it is, how many consoles, and for each its
 * characters and the number of the game with it. One or none now; a table of
 * more would be a larger count. */
constexpr uint8_t FORMAT = 0xC2;
constexpr uint8_t EACH = ID + 1;
constexpr uint8_t HEAD_MOST = 2 + EACH;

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
        if (memcmp(id_[seat], id, ID) != 0) leave(seat);
        memcpy(id_[seat], id, ID);
        id_[seat][ID] = 0;
        heard_ = static_cast<uint8_t>(heard_ | 1u << seat);
        return seat;
    }

    /* This game came by this number with that seat: it asked with it, or has
     * it in its saved game. The one last used is last. With all eight taken
     * the one not used for longest goes, but never the last used, which is the
     * game in play, nor the saved game's. */
    void hold(int32_t seat, int32_t number) {
        if (!idOf(seat) || number < 0 || number > 63) return;
        if (number == fresh_) fresh_ = NO_NUMBER;
        if (shown_[seat] == number) shown_[seat] = NO_NUMBER;
        if (!has(seat, number)) {
            if (held_ == PAIRS) {
                const uint8_t goes = pairs_[0].seat == partner_ && pairs_[0].number == saved_ ? 1 : 0;
                uint8_t n = 0;
                drop([&](const Pair&) { return n++ == goes; });
            }
            pairs_[held_++] = {static_cast<uint8_t>(seat), static_cast<uint8_t>(number)};
        }
        use([&](const Pair& p) { return p.seat == seat && p.number == number; });
    }
    /* It was shown this number, in that seat's invitation. A console asks one
     * thing at a time, so each seat has one place for it, which its next
     * invitation takes. It is apart from the numbers that are used: nothing
     * shown puts any of them off, and none of them an invitation. */
    void shown(int32_t seat, int32_t number) {
        if (!idOf(seat) || number < 0 || number > 63) return;
        if (number == fresh_) fresh_ = NO_NUMBER;
        if (!has(seat, number)) shown_[seat] = static_cast<uint8_t>(number);
    }
    /* A number drawn for this game: its own, with the first seat it is used for. */
    void drew(int32_t number) { fresh_ = number >= 0 && number <= 63 ? static_cast<uint8_t>(number) : NO_NUMBER; }
    /* May it hear that seat under this number? Asking is using it. */
    bool holds(int32_t seat, int32_t number) {
        if (!idOf(seat) || number < 0 || number > 63) return false;
        if (number == fresh_ || number == shown_[seat]) hold(seat, number);
        return use([&](const Pair& p) { return p.seat == seat && p.number == number; });
    }
    /* May it say anything under this number? The same. */
    bool holdsNumber(int32_t number) {
        if (number < 0 || number > 63) return false;
        for (uint8_t seat = 0; seat < SEATS; ++seat) {
            if (number == shown_[seat]) hold(seat, number);
        }
        return use([&](const Pair& p) { return p.number == number; }) || number == fresh_;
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
    uint8_t head(int32_t seat, uint8_t (&out)[HEAD_MOST]) const {
        const char* id = idOf(seat);
        out[0] = FORMAT;
        out[1] = id ? 1 : 0;
        if (id) {
            memcpy(out + 2, id, ID);
            out[2 + ID] = shown_[seat];      // where none was used yet
            for (uint8_t i = 0; i < held_; ++i) {
                if (pairs_[i].seat == seat) out[2 + ID] = pairs_[i].number;
            }
        }
        return static_cast<uint8_t>(2 + (id ? EACH : 0));
    }
    /* Saves a game with this seat: write(head, bytes) puts both on the card and
     * says whether they are there. Until they are, the saved game is with whom
     * it was before. */
    template <typename Write>
    bool save(int32_t seat, Write write) {
        uint8_t raw[HEAD_MOST];
        const uint8_t bytes = head(seat, raw);
        if (!write(raw, bytes)) return false;
        headBytes_ = bytes;
        partner_ = raw[1] ? static_cast<int8_t>(seat) : NOBODY;
        saved_ = raw[1] ? raw[2 + ID] : NO_NUMBER;
        return true;
    }
    /* Looks at what is in front of the saved game: read(to, most, from) gives
     * what CardSaves.h says. One that cannot be read now changes nothing. */
    template <typename Read>
    int32_t look(Read read) {
        uint8_t raw[HEAD_MOST];
        const int32_t got = read(raw, static_cast<uint32_t>(sizeof(raw)), 0u);
        if (got != CardSaves::NOT_READ) readHead(raw, got);
        return got;
    }
    /* Reads the game itself. How much is in front of it is asked of the file
     * each time and not remembered: a card may refuse a save and have taken it
     * all the same, and what is in front is never the game's to see. */
    template <typename Read>
    int32_t load(uint8_t* to, uint32_t most, Read read) {
        const int32_t got = look(read);
        if (got == CardSaves::NOT_READ) return got;
        return headBytes_ ? read(to, most, static_cast<uint32_t>(headBytes_)) : 0;
    }
    /* What was found in front of one: its console has a seat from now on,
     * heard or not. */
    void readHead(const uint8_t* raw, int32_t got) {
        headBytes_ = 0;
        partner_ = NOBODY;
        saved_ = NO_NUMBER;
        /* A later Braino! may write more consoles than one: the game is still
         * there, and the first of them is who it is with. */
        if (got < 2 || raw[0] != FORMAT || raw[1] > SEATS || got < 2 + (raw[1] ? EACH : 0)) return;
        headBytes_ = static_cast<uint8_t>(2 + raw[1] * EACH);
        const char* id = reinterpret_cast<const char*>(raw + 2);
        if (raw[1] == 0 || !isId(id)) return;
        const bool was = find(id) >= 0 && heard(find(id));
        partner_ = sit(id, true);
        saved_ = raw[2 + ID];
        /* It counts as used from now on. Not again: the one last used is what
         * the next save is under. */
        if (!has(partner_, saved_)) hold(partner_, saved_);
        if (!was && partner_ >= 0) heard_ = static_cast<uint8_t>(heard_ & ~(1u << partner_));
    }
    void forget() {
        headBytes_ = 0;
        partner_ = NOBODY;
        saved_ = NO_NUMBER;
    }
    int8_t partner() const { return partner_; }
    uint8_t headBytes() const { return headBytes_; }   // 0: no saved game of ours

private:
    struct Pair { uint8_t seat, number; };
    bool has(int32_t seat, int32_t number) const {
        for (uint8_t i = 0; i < held_; ++i) {
            if (pairs_[i].seat == seat && pairs_[i].number == number) return true;
        }
        return false;
    }
    /* Those go to the end, in the order they have. Were there any? */
    template <typename Which> bool use(Which which) {
        Pair used[PAIRS];
        uint8_t n = 0;
        for (uint8_t i = 0; i < held_; ++i) {
            if (which(pairs_[i])) used[n++] = pairs_[i];
        }
        if (n == 0) return false;
        drop(which);
        memcpy(pairs_ + held_, used, sizeof(Pair) * n);
        held_ = static_cast<uint8_t>(held_ + n);
        return true;
    }
    template <typename Which> void drop(Which which) {
        uint8_t kept = 0;
        for (uint8_t i = 0; i < held_; ++i) {
            if (!which(pairs_[i])) pairs_[kept++] = pairs_[i];
        }
        held_ = kept;
    }
    /* Another console sits here now: what was held with the last one goes. */
    void leave(int8_t seat) {
        drop([&](const Pair& p) { return p.seat == seat; });
        shown_[seat] = NO_NUMBER;
    }

    /* Those used, the one last used at the end; and what each seat's
     * invitation says, until it is used. */
    Pair pairs_[PAIRS] = {};
    uint8_t shown_[SEATS] = {NO_NUMBER, NO_NUMBER, NO_NUMBER, NO_NUMBER, NO_NUMBER, NO_NUMBER, NO_NUMBER, NO_NUMBER};
    uint8_t held_ = 0, fresh_ = NO_NUMBER, saved_ = NO_NUMBER;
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
