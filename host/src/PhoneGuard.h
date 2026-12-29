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
 * What a phone may make the console do.
 *
 * Any phone in the room can open the phones' page (HostPhoneServer.h).
 * Without the code the television shows it can join the group games and
 * nothing more; with it (PhonePairing.h) it is the console's remote. Three
 * rules keep it at that, and each was got round once (issue 72):
 *
 *  - A message is read once, here, and only if it is exactly what the page
 *    sends. `key ok 1x` used to be no press where the PIN wait was checked
 *    and a press where the key was held.
 *  - A press is judged as it lands, not as its message arrives. A phone's
 *    typing is put in a key at a time and its presses wait their turn for a
 *    frame, so what was asked on arrival was no longer true: a PIN pad had
 *    opened, or a third wrong PIN had started the wait.
 *  - Which screen is up is the runtime's to say (HostRuntime.h). Four equal
 *    buttons used to be a quiz's answers wherever they were, and answer C
 *    in a player's menu is Remove.
 *
 * What each message can do, wherever it comes from:
 *
 *   hello, pair              say who the phone is; wrong codes are counted
 *   name, party, show        a seat, group games on or off, the join card
 *   pick, choose, start,     a group game's own, which covers the screen:
 *   next, end, g             nothing under it is pressed
 *   say                      yes or no to the console's question before it
 *                            changes networks: with the code only, and
 *                            nothing while no question is up
 *   buzz, answer             a buzzer round over a quiz: an answer presses
 *                            one of the four, in a game and nowhere else
 *   key, text, del, enter, t the remote: with the code only, and on a pad
 *                            that asks for the PIN never during the wait
 *
 * Pure: test/host/phone_guard_test.cpp. The whole console is tried from an
 * unpaired and a paired phone by tools/phone_guard_test.py.
 */

#include <cstdint>
#include <string>

namespace PhoneGuard {

/* The remote's keys as the page names them, in the order of
 * HostPhones::Key. */
constexpr const char* const KEY_NAMES[] = {"up",   "down", "left", "right", "ok",
                                           "home", "tab",  "prev", "next",  "back"};
constexpr int KEY_COUNT = static_cast<int>(sizeof(KEY_NAMES) / sizeof(KEY_NAMES[0]));

enum class Kind : uint8_t {
    Other,       // not the remote: a group game's, or the page's own
    Bad,         // the remote's by its first word, and not a message the page sends
    Key,         // key and down
    Text,        // text
    Delete,
    Enter,
    TouchDown,   // x and y
    TouchUp,
    Say,         // say: an answer to a question the console asks its remote; down is yes
};

struct Message {
    Kind kind = Kind::Other;
    int key = -1;        // into KEY_NAMES
    bool down = false;   // or yes, of Say
    int x = 0, y = 0;    // thousandths across and down the screen
    std::string text;    // what was typed

    /* Only a phone that typed the code may send it. */
    bool remote() const { return kind != Kind::Other; }
};

/* 0 to 1000, in digits and nothing else, from `at` on; `at` moves past it. */
inline bool readThousandths(const std::string& t, size_t& at, int& out) {
    const size_t from = at;
    int v = 0;
    while (at < t.size() && t[at] >= '0' && t[at] <= '9' && at - from < 4) v = v * 10 + (t[at++] - '0');
    if (at == from || v > 1000) return false;
    out = v;
    return true;
}

/* A phone's message, read once. Its first word -- the letters it starts with
 * -- says whether it is the remote's, and the rest whether it is one the
 * page sends. */
inline Message read(const std::string& t) {
    Message m;
    size_t letters = 0;
    while (letters < t.size() && t[letters] >= 'a' && t[letters] <= 'z') ++letters;
    const std::string word = t.substr(0, letters);
    if (word == "key") {
        m.kind = Kind::Bad;
        for (int i = 0; i < KEY_COUNT; ++i) {
            const std::string key = std::string("key ") + KEY_NAMES[i];
            if (t != key + " 1" && t != key + " 0") continue;
            m.kind = Kind::Key;
            m.key = i;
            m.down = t.back() == '1';
        }
    } else if (word == "text") {
        m.kind = t.size() > 5 && t[4] == ' ' ? Kind::Text : Kind::Bad;
        if (m.kind == Kind::Text) m.text = t.substr(5);
    } else if (word == "del") {
        m.kind = t == "del" ? Kind::Delete : Kind::Bad;
    } else if (word == "enter") {
        m.kind = t == "enter" ? Kind::Enter : Kind::Bad;
    } else if (word == "say") {
        m.kind = t == "say yes" || t == "say no" ? Kind::Say : Kind::Bad;
        m.down = t == "say yes";
    } else if (word == "t") {
        size_t at = 4;
        const bool landed = t.compare(0, 4, "t d ") == 0 && readThousandths(t, at, m.x) && at < t.size() &&
                            t[at++] == ' ' && readThousandths(t, at, m.y) && at == t.size();
        m.kind = landed ? Kind::TouchDown : t == "t u" ? Kind::TouchUp : Kind::Bad;
    }
    return m;
}

/* "answer 0" to "answer 3", and nothing else. */
inline bool readAnswer(const std::string& t, int& which) {
    if (t.size() != 8 || t.compare(0, 7, "answer ") != 0 || t[7] < '0' || t[7] > '3') return false;
    which = t[7] - '0';
    return true;
}

/* A press from a phone's remote, asked as it lands. */
enum class Press : uint8_t {
    Take,
    TakeAsTyped,   // on a pad that asks for the PIN: what is judged next is counted
    Refuse,        // three wrong PINs, and the wait is running
};

/* wayOut: the press is on the pad's own Back. It types nothing, and a phone
 * that is waiting may always leave. */
constexpr Press judge(bool pinPad, bool waiting, bool wayOut) {
    return !pinPad || wayOut ? Press::Take : waiting ? Press::Refuse : Press::TakeAsTyped;
}

/* A quiz a buzzer round can be played over: four answers, in a game. */
constexpr bool quizUp(bool game, bool fourAnswers) { return game && fourAnswers; }

/* An answer from a phone may press one of them: neither the join card nor a
 * group game is over them. */
constexpr bool answerLands(bool quiz, bool covered) { return quiz && !covered; }

}   // namespace PhoneGuard
