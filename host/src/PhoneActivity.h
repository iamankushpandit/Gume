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
 * Which of a phone's messages are somebody using the console, and how.
 *
 * The console goes idle -- the screen saver, then sleep and the lock screen
 * -- when nobody has used it for the idle time, and an administrator's
 * session ends when nobody has been at its controls for as long. A touch or
 * a key is both. A group game is played on the phones, not on the console,
 * so until issue 50 a room could play one for longer than the idle time and
 * watch the saver come up over it. Its moves counted as a touch then, and a
 * seat in a group game needs no code: a phone that never typed one kept an
 * administrator's session open for as long as it sent moves (issue 83).
 *
 * So a message is use of one kind or the other (PhoneLink::Use), or none:
 *
 *   - THE ROOM is playing: a move in a group game that is up, from a phone
 *     seated in it -- every answer, guess, stroke and pin, and the leader's
 *     pick, start, next and end; and in a quiz played in groups, a buzz or an
 *     answer while the quiz is asking. It holds the saver, sleep and the lock
 *     screen off, and nothing more. A phone that typed the code plays its
 *     moves as everybody does, so they are the room's too;
 *   - THE CONTROLS: a remote key, typing or the touch pad, from a phone that
 *     typed the television's code (PhonePairing.h). It is a hand on the
 *     console, so it holds an administrator's session as well, and while a
 *     group game is up it works the game, so it is the room's use besides. An
 *     unpaired phone's remote is not taken at all, so it is no use either.
 *
 * Opening the page, saying hello again after a reload, typing a code (right
 * or wrong), joining with a name, asking for the join card and switching
 * group games on or off are not use. Any phone on the network can send
 * those, so if they counted, a stranger's phone left on the page could keep
 * a console awake for ever.
 *
 * Use only holds a time off (engine/IdleClock.h). It never wakes a console
 * that has already gone idle; what wakes one is what woke it before.
 *
 * Pure, so it is tested as it is (test/host/phone_activity_test.cpp).
 */

#include <cstring>

#include "hal/PhoneLink.h"

namespace PhoneActivity {

enum class Kind {
    Page,     // hello, show, party 0 / party 1: the page, nothing more
    Pair,     // pair <digits>
    Join,     // name <name>
    Remote,   // key, text, del, enter, t, say: the remote
    Move,     // g, pick, choose, start, next, end: a group game
    Buzz,     // buzz, answer: a quiz played in groups
    Other,
};

/* What was true when the message arrived. */
struct State {
    bool paired = false;       // the phone typed the code
    bool seated = false;       // it has a seat in the group games' room
    bool gameUp = false;       // a group game owns the screen (HostParty::up())
    bool quizAsking = false;   // a quiz in groups is taking buzzes or an answer
};

inline bool startsWith(const char* s, const char* prefix) {
    return std::strncmp(s, prefix, std::strlen(prefix)) == 0;
}

inline Kind kindOf(const char* m) {
    if (!m) return Kind::Other;
    if (startsWith(m, "key ") || startsWith(m, "text ") || startsWith(m, "t ") || std::strcmp(m, "del") == 0 ||
        std::strcmp(m, "enter") == 0 || startsWith(m, "say "))
        return Kind::Remote;
    if (startsWith(m, "g ") || startsWith(m, "pick ") || startsWith(m, "choose ") || std::strcmp(m, "start") == 0 ||
        std::strcmp(m, "next") == 0 || std::strcmp(m, "end") == 0)
        return Kind::Move;
    if (std::strcmp(m, "buzz") == 0 || startsWith(m, "answer ")) return Kind::Buzz;
    if (startsWith(m, "hello ") || std::strcmp(m, "show") == 0 || std::strcmp(m, "party 1") == 0 ||
        std::strcmp(m, "party 0") == 0)
        return Kind::Page;
    if (startsWith(m, "pair ")) return Kind::Pair;
    if (startsWith(m, "name ")) return Kind::Join;
    return Kind::Other;
}

inline PhoneLink::Use useOf(Kind k, const State& s) {
    PhoneLink::Use u;
    switch (k) {
        case Kind::Remote:
            u.controls = s.paired;
            u.room = s.paired && s.gameUp;
            break;
        case Kind::Move: u.room = s.seated && s.gameUp; break;
        case Kind::Buzz: u.room = s.seated && s.quizAsking; break;
        default: break;
    }
    return u;
}

inline PhoneLink::Use useOf(const char* message, const State& s) { return useOf(kindOf(message), s); }

}   // namespace PhoneActivity
