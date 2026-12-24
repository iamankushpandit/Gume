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
 * Pairing a phone with the console before its remote is taken.
 *
 * Any phone on the console's network can open the phones' page. Group games
 * are meant for every phone in the room, so they need nothing more. The
 * remote is different: it presses keys on the console, and typing a PIN on
 * the console is one of the things it can do. So a phone's remote keys, its
 * typing and its touch pad are taken only once that phone has typed the
 * code the television shows (the join card, About's phones page).
 *
 * The code is four digits, made when the program starts and whenever the
 * administrator asks for a new one. It lives here, in RAM, and nowhere else:
 * never stored, never logged, never sent to a phone. A phone that types it
 * right is given a key, 64 random bits, which the page keeps and offers when
 * it opens again, so reloading the page or the phone sleeping does not mean
 * typing the code again. A new code forgets every key, which is how the
 * administrator puts every phone out at once.
 *
 * Wrong codes are counted for every phone together: three in a row and no
 * phone may try for thirty seconds (engine/PinTries.h). A guesser is held to
 * 360 tries an hour however many phones they bring, against ten thousand
 * codes.
 *
 * Pure C++, no sockets and no clock of its own: test/host/phone_pairing_test.cpp.
 */

#include "engine/PinTries.h"

#include <cstdint>
#include <cstring>

class PhonePairing {
public:
    static constexpr int DIGITS = 4;
    static constexpr int KEYS = 16;   // phones paired at once; the oldest is forgotten first

    enum class Result : uint8_t { Paired, Wrong, Waiting, Malformed };

    /* A new code, from a random number the caller drew. Every key goes. */
    void renew(uint32_t random) {
        code_ = static_cast<uint16_t>(random % 10000u);
        for (uint64_t& k : keys_) k = 0;
        next_ = 0;
    }

    /* The code as the screen shows it, four digits and a NUL. */
    void codeText(char* out, unsigned size) const {
        if (size == 0) return;
        if (size < DIGITS + 1u) {
            out[0] = '\0';
            return;
        }
        unsigned v = code_;
        for (int i = DIGITS - 1; i >= 0; --i) {
            out[i] = static_cast<char>('0' + v % 10u);
            v /= 10u;
        }
        out[DIGITS] = '\0';
    }

    /* A phone typed `typed`. Paired puts freshKey among the known keys and
     * hands it back in keyOut; it must not be 0. Malformed -- not exactly
     * four digits -- is not counted, as a PIN pad does not judge a short
     * entry. */
    Result tryCode(const char* typed, uint32_t now, uint64_t freshKey, uint64_t& keyOut) {
        keyOut = 0;
        if (tries_.waiting(now)) return Result::Waiting;
        if (!typed || std::strlen(typed) != DIGITS) return Result::Malformed;
        unsigned v = 0;
        for (int i = 0; i < DIGITS; ++i) {
            if (typed[i] < '0' || typed[i] > '9') return Result::Malformed;
            v = v * 10u + static_cast<unsigned>(typed[i] - '0');
        }
        if (v != code_) {
            tries_.wrong(now);
            return Result::Wrong;
        }
        tries_.right();
        if (freshKey == 0) freshKey = 1;
        keys_[next_] = freshKey;
        next_ = (next_ + 1) % KEYS;
        keyOut = freshKey;
        return Result::Paired;
    }

    /* A key this console gave since the code was last made. */
    bool knows(uint64_t key) const {
        if (key == 0) return false;
        for (uint64_t k : keys_) {
            if (k == key) return true;
        }
        return false;
    }

    bool waiting(uint32_t now) const { return tries_.waiting(now); }
    uint32_t secondsLeft(uint32_t now) const { return tries_.secondsLeft(now); }

private:
    uint16_t code_ = 0;
    uint64_t keys_[KEYS] = {};
    int next_ = 0;
    PinTries tries_;
};
