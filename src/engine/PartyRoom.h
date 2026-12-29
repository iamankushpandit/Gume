// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#pragma once

/*
 * Party mode's room: who is holding a phone, and who pressed first.
 *
 * Party mode turns the phones in the room into controllers, through a page
 * the console serves on its own network. This is the part of it that is the
 * same whatever game is played and whatever carries the taps: seats, names,
 * a phone coming back after its connection dropped, and the order of a
 * round's buzzes. It knows nothing about sockets, pages or screens, and it
 * is pure C++ with no Arduino, so test/host/party_room_test.cpp proves it.
 *
 * Four rules are load-bearing:
 *  - **A seat belongs to a token, not a connection.** The page keeps the
 *    token its first join was given, and a phone that comes back with it --
 *    a reload, a locked screen, Wi-Fi that dropped for a moment -- takes the
 *    same seat, name and points. A seat is held RECONNECT_GRACE_MS after
 *    its phone left, and ASLEEP_GRACE_MS after one that only went quiet -- it
 *    fell asleep, or is out of range -- because that one comes back; after
 *    that it is free for somebody new. In a full room somebody new need not
 *    wait so long: makeRoom() gives up the seat longest empty.
 *  - **The console's clock decides who was first**, never the phone's. A
 *    buzz is timestamped by whoever receives it, as it arrives, and the
 *    order is the order of those stamps. A phone cannot claim an earlier
 *    time.
 *  - **One buzz per seat per round**, and none outside a round. Pressing
 *    twice changes nothing; a press from a seat not connected is refused.
 *  - **Names are short printable ASCII, and no two are alike.** A name the
 *    room already has gets a number after it, so the screen can always tell
 *    two players apart. Names live in RAM only: the room is never saved.
 */

#include <cstdint>
#include <cstring>

namespace Party {

constexpr int MAX_PLAYERS = 8;
constexpr int NAME_CHARS = 12;                       // characters, without the NUL
constexpr uint32_t RECONNECT_GRACE_MS = 60000;     // the seat of a phone that left is kept
constexpr uint32_t ASLEEP_GRACE_MS = 600000;       // and of one that only went quiet

struct Player {
    bool used = false;
    bool connected = false;
    bool asleep = false;                             // gone without leaving
    uint32_t token = 0;
    uint32_t goneSinceMs = 0;
    uint16_t points = 0;
    char name[NAME_CHARS + 1] = {};
};

enum class Join : uint8_t { Joined, Rejoined, Full, NoName };

class Room {
public:
    void reset() { *this = Room(); }

    /* A phone asks for a seat. `token` is what it was given before, or 0;
     * `newToken` is what a phone without one is given (the caller makes it
     * random). On Joined or Rejoined, `seat` says which. In a full room
     * somebody new, with a name, gets the seat makeRoom() gives up. */
    Join join(uint32_t token, uint32_t newToken, const char* name, uint32_t now, int& seat) {
        if (token != 0) {
            for (int i = 0; i < MAX_PLAYERS; ++i) {
                if (players_[i].used && players_[i].token == token) {
                    players_[i].connected = true;
                    players_[i].goneSinceMs = 0;
                    seat = i;
                    return Join::Rejoined;
                }
            }
        }
        char clean[NAME_CHARS + 1];
        if (!cleanName(name, clean)) return Join::NoName;
        makeRoom(now);   // only now: a name that is none takes nobody's seat
        int free = -1;
        for (int i = 0; i < MAX_PLAYERS && free < 0; ++i) {
            if (!players_[i].used) free = i;
        }
        if (free < 0) return Join::Full;
        Player& p = players_[free];
        p = Player();
        p.used = true;
        p.connected = true;
        p.token = newToken != 0 ? newToken : 1;
        uniqueName(clean, p.name, free);
        seat = free;
        return Join::Joined;
    }

    /* The seat's phone went: it left (its page was closed), or it is only not
     * heard any more, and then its seat is kept for longer. */
    void drop(int seat, uint32_t now, bool asleep = false) {
        if (!valid(seat) || !players_[seat].connected) return;
        players_[seat].connected = false;
        players_[seat].asleep = asleep;
        players_[seat].goneSinceMs = now == 0 ? 1 : now;
    }

    /* A player asked to leave: the seat is free at once. */
    void leave(int seat) {
        if (!valid(seat)) return;
        players_[seat] = Player();
        removeBuzz(seat);
    }

    /* Frees every seat whose phone has been gone past the grace. Returns how
     * many were freed. */
    int expire(uint32_t now) {
        int freed = 0;
        for (int i = 0; i < MAX_PLAYERS; ++i) {
            Player& p = players_[i];
            if (p.used && !p.connected && now - p.goneSinceMs >= (p.asleep ? ASLEEP_GRACE_MS : RECONNECT_GRACE_MS)) {
                leave(i);
                ++freed;
            }
        }
        return freed;
    }

    /* Somebody new is here and every seat is taken: the one whose phone has
     * been gone longest is free, if that is RECONNECT_GRACE_MS or more. */
    bool makeRoom(uint32_t now) {
        const int seat = spare(now);
        if (seated() < MAX_PLAYERS || seat < 0) return false;
        leave(seat);
        return true;
    }
    /* Whether a new phone would be turned away. */
    bool full(uint32_t now) const { return seated() >= MAX_PLAYERS && spare(now) < 0; }

    /* -- Buzzer rounds ------------------------------------------------------ */

    void openRound() {
        open_ = true;
        buzzes_ = 0;
        ++round_;
    }
    void closeRound() { open_ = false; }
    bool roundOpen() const { return open_; }
    uint32_t round() const { return round_; }

    /* A buzz from `seat`, stamped `atMs` by the console as it arrived.
     * False if no round is open, the seat is not playing, or it already
     * buzzed this round. */
    bool buzz(int seat, uint32_t atMs) {
        if (!open_ || !valid(seat) || !players_[seat].connected) return false;
        for (int i = 0; i < buzzes_; ++i) {
            if (order_[i] == seat) return false;
        }
        /* Arrivals are handled in order, but a caller that batches them may
         * hand them over out of order: insert by stamp, earliest first. */
        int at = buzzes_;
        while (at > 0 && times_[at - 1] > atMs) {
            order_[at] = order_[at - 1];
            times_[at] = times_[at - 1];
            --at;
        }
        order_[at] = static_cast<int8_t>(seat);
        times_[at] = atMs;
        ++buzzes_;
        return true;
    }

    int buzzCount() const { return buzzes_; }
    /* The seat that buzzed `rank`-th (0 = first), or -1. */
    int buzzSeat(int rank) const { return rank >= 0 && rank < buzzes_ ? order_[rank] : -1; }
    /* How long after the first buzz the `rank`-th arrived. */
    uint32_t buzzBehindMs(int rank) const {
        return rank > 0 && rank < buzzes_ ? times_[rank] - times_[0] : 0;
    }
    /* Where `seat` came in this round, or -1. */
    int rankOf(int seat) const {
        for (int i = 0; i < buzzes_; ++i) {
            if (order_[i] == seat) return i;
        }
        return -1;
    }

    void award(int seat, uint16_t points = 1) {
        if (valid(seat)) players_[seat].points = static_cast<uint16_t>(players_[seat].points + points);
    }

    /* -- Reading ------------------------------------------------------------ */

    const Player& player(int seat) const { return players_[seat]; }
    bool valid(int seat) const { return seat >= 0 && seat < MAX_PLAYERS && players_[seat].used; }
    int seated() const {
        int n = 0;
        for (const Player& p : players_) n += p.used ? 1 : 0;
        return n;
    }
    int connected() const {
        int n = 0;
        for (const Player& p : players_) n += p.used && p.connected ? 1 : 0;
        return n;
    }

    /* Printable ASCII, spaces folded and trimmed, at most NAME_CHARS. False when
     * nothing is left. */
    static bool cleanName(const char* in, char out[NAME_CHARS + 1]) {
        int n = 0;
        bool space = false;
        for (const char* c = in ? in : ""; *c && n < NAME_CHARS; ++c) {
            const unsigned char ch = static_cast<unsigned char>(*c);
            if (ch == ' ' || ch == '\t') {
                space = n > 0;
                continue;
            }
            if (ch < 33 || ch > 126 || ch == '"' || ch == '\\' || ch == '<' || ch == '>') continue;
            if (space && n < NAME_CHARS - 1) out[n++] = ' ';
            space = false;
            out[n++] = static_cast<char>(ch);
        }
        out[n] = '\0';
        return n > 0;
    }

private:
    int spare(uint32_t now) const {
        int seat = -1;
        for (int i = 0; i < MAX_PLAYERS; ++i) {
            const Player& p = players_[i];
            if (!p.used || p.connected || now - p.goneSinceMs < RECONNECT_GRACE_MS) continue;
            if (seat < 0 || now - p.goneSinceMs > now - players_[seat].goneSinceMs) seat = i;
        }
        return seat;
    }

    void removeBuzz(int seat) {
        int w = 0;
        for (int i = 0; i < buzzes_; ++i) {
            if (order_[i] == seat) continue;
            order_[w] = order_[i];
            times_[w] = times_[i];
            ++w;
        }
        buzzes_ = w;
    }

    bool nameTaken(const char* name, int except) const {
        for (int i = 0; i < MAX_PLAYERS; ++i) {
            if (i != except && players_[i].used && std::strcmp(players_[i].name, name) == 0) return true;
        }
        return false;
    }

    /* `clean`, or `clean` with " 2", " 3"... after it, cut so it still fits. */
    void uniqueName(const char* clean, char out[NAME_CHARS + 1], int seat) const {
        std::strncpy(out, clean, NAME_CHARS);
        out[NAME_CHARS] = '\0';
        for (int n = 2; nameTaken(out, seat) && n <= MAX_PLAYERS + 1; ++n) {
            char suffix[4] = {' ', static_cast<char>('0' + n % 10), '\0', '\0'};
            const int room = NAME_CHARS - 2;
            int len = static_cast<int>(std::strlen(clean));
            if (len > room) len = room;
            std::memcpy(out, clean, static_cast<size_t>(len));
            std::memcpy(out + len, suffix, 3);
        }
    }

    Player players_[MAX_PLAYERS];
    bool open_ = false;
    uint32_t round_ = 0;
    int buzzes_ = 0;
    int8_t order_[MAX_PLAYERS] = {};
    uint32_t times_[MAX_PLAYERS] = {};
};

}   // namespace Party
