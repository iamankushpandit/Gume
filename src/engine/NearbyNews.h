// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#pragma once

/* When this console says something about the others in the room, by itself.
 *
 * Every console is heard about once a second, and one that is missed for the
 * scanner's 45 seconds is dropped from the room. Each drop used to make the
 * next advertisement an arrival with a notice of its own, and each change of
 * game on another console a notice as well, so with several consoles in a
 * house the notices never stopped (issue 324). What is said now:
 *
 *   a console not heard for ABSENT_MS, or never   told within seconds
 *   a known one that drops out and comes back     nothing
 *   a change of game, or a score beaten           kept, and told in one
 *                                                 message, NEWS_EVERY_MS after
 *                                                 the last at the soonest, and
 *                                                 only if it is still so
 *
 * A person asking for somebody -- an invitation, a poke, a find -- is not
 * news and does not come through here.
 *
 * The list is RAM: gone when the console is switched off, and nothing in it
 * is transmitted. Pure C++ with no Arduino: every call is handed the time, and
 * test/host/nearby_news_test.cpp is what holds the table above. */

#include <stddef.h>
#include <stdint.h>
#include <string.h>

namespace NearbyNews {

constexpr uint32_t ABSENT_MS = 60UL * 60UL * 1000UL;       // away this long is new again
constexpr uint32_t NEWS_EVERY_MS = 15UL * 60UL * 1000UL;   // between two messages of news
constexpr uint8_t CONSOLES = 16;    // twice what the scanner can hold at once
constexpr uint8_t NO_GAME = 0xFF;

/* One message's worth. `first` and `second` are the consoles it can name. */
struct News {
    enum class Kind : uint8_t { None, Beat, Playing };
    Kind kind = Kind::None;
    uint8_t count = 0;        // consoles with a new game, for Playing
    char first[5] = {0};
    uint8_t firstGame = NO_GAME;
    uint32_t score = 0;       // for Beat
    char second[5] = {0};
    uint8_t secondGame = NO_GAME;
};

class Ledger {
public:
    /* A console is in the room, playing `game` (NO_GAME for none, or for one
     * it does not share). True when it is to be told as an arrival. */
    bool heard(const char* id, uint8_t game, uint32_t now) {
        begin(now);
        Entry* e = find(id);
        const bool known = e != nullptr;
        const bool arrives = !known || (!e->here && now - e->heardMs >= ABSENT_MS);
        if (!known) {
            e = room(now);
            *e = Entry{};
            copy(e->id, id);
            e->used = true;
        }
        if (arrives) e->toldGame = game;    // its arrival is what is told
        e->here = true;
        e->heardMs = now;
        e->game = game;
        return arrives;
    }

    /* It has not been heard for the scanner's whole wait. */
    void left(const char* id, uint32_t now) {
        Entry* e = find(id);
        if (e == nullptr || !e->here) return;
        e->here = false;
        e->heardMs = now;
    }
    void everybodyLeft(uint32_t now) {
        for (Entry& e : entries_) {
            if (e.used) left(e.id, now);
        }
    }

    /* Its game needs no message: it was in one that has just been told, or
     * its player is across the table. */
    void known(const char* id) {
        Entry* e = find(id);
        if (e != nullptr) e->toldGame = e->game;
    }

    /* Its best at `game` is ahead of this player's. The same score is told
     * once, however often the console drops out and comes back. */
    void beat(const char* id, uint8_t game, uint32_t score) {
        Entry* e = find(id);
        if (e == nullptr) return;
        if (e->beaten && e->beatGame == game && e->beatScore == score) return;
        e->beaten = true;
        e->beatWaits = true;
        e->beatGame = game;
        e->beatScore = score;
    }

    /* It was to be told as an arrival and was not: it still is one. */
    void untold(const char* id) {
        Entry* e = find(id);
        if (e != nullptr) *e = Entry{};
    }

    /* The message that is due, or none. A score was ahead when it was heard,
     * which may be fifteen minutes ago: `ahead(game, score)` says whether it is
     * ahead now, of whoever is playing now, and one that is not is dropped
     * and may be told when it is again. With `wanted` false -- the
     * administrator's switch -- there never is one, and nothing is kept for
     * when it is switched on again. */
    template <typename Ahead>
    News take(bool wanted, uint32_t now, Ahead ahead) {
        begin(now);
        News out;
        if (!wanted) {
            for (Entry& e : entries_) {
                e.toldGame = e.game;
                e.beatWaits = false;
            }
            return out;
        }
        if (now - lastMs_ < NEWS_EVERY_MS) return out;
        for (Entry& e : entries_) {
            if (!e.used || !e.here || !e.beatWaits) continue;
            e.beatWaits = false;
            if (!ahead(e.beatGame, e.beatScore)) {
                e.beaten = false;
                continue;
            }
            out.kind = News::Kind::Beat;
            out.count = 1;
            copy(out.first, e.id);
            out.firstGame = e.beatGame;
            out.score = e.beatScore;
            lastMs_ = now;
            return out;
        }
        for (Entry& e : entries_) {
            if (!e.used || !e.here || e.game == NO_GAME || e.game == e.toldGame) continue;
            e.toldGame = e.game;
            if (out.count == 0) {
                copy(out.first, e.id);
                out.firstGame = e.game;
            } else if (out.count == 1) {
                copy(out.second, e.id);
                out.secondGame = e.game;
            }
            ++out.count;
        }
        if (out.count > 0) {
            out.kind = News::Kind::Playing;
            lastMs_ = now;
        }
        return out;
    }

private:
    struct Entry {
        char id[5] = {0};
        bool used = false;
        bool here = false;
        bool beaten = false;      // a beat of this console's has been noted
        bool beatWaits = false;   // and not told yet
        uint8_t game = NO_GAME;
        uint8_t toldGame = NO_GAME;
        uint8_t beatGame = NO_GAME;
        uint32_t beatScore = 0;
        uint32_t heardMs = 0;     // while away: when it left
    };

    static void copy(char (&to)[5], const char* from) {
        size_t n = 0;
        for (; n + 1 < sizeof(to) && from[n] != '\0'; ++n) to[n] = from[n];
        to[n] = '\0';
    }

    /* The fifteen minutes run from the first thing heard, whose own message
     * is the arrivals'. */
    void begin(uint32_t now) {
        if (begun_) return;
        begun_ = true;
        lastMs_ = now;
    }

    Entry* find(const char* id) {
        for (Entry& e : entries_) {
            if (e.used && strncmp(e.id, id, sizeof(e.id)) == 0) return &e;
        }
        return nullptr;
    }

    /* A free place, or that of whoever has been away the longest. */
    Entry* room(uint32_t now) {
        Entry* oldest = nullptr;
        for (Entry& e : entries_) {
            if (!e.used) return &e;
            if (e.here) continue;
            if (oldest == nullptr || now - e.heardMs > now - oldest->heardMs) oldest = &e;
        }
        return oldest != nullptr ? oldest : &entries_[0];
    }

    Entry entries_[CONSOLES];
    uint32_t lastMs_ = 0;
    bool begun_ = false;
};

}   // namespace NearbyNews
