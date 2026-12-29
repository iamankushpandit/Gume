// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

/* What each message from a phone's page does, and what the console tells a
 * phone back (HostPhones.h). The network, the join card and what is done
 * once a frame are HostPhones.cpp's. */
#include "HostParty.h"
#include "HostPartyGame.h"
#include "HostPhonesState.h"
#include "HostRuntime.h"
#include "PhoneActivity.h"
#include "PhoneGuard.h"
#include "engine/PinTries.h"
#include "ui/Lang.h"

#include <Arduino.h>

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <random>
#include <string>
#include <vector>

namespace HostPhones {
namespace detail {

PhonePairing pairing;

namespace {

/* Join tokens and pairing keys (PhonePairing.h). Each is drawn from the
 * system's own random source, never from a generator seeded by it: a phone
 * is given what is drawn, and enough of a generator's outputs give away the
 * ones that follow, which are other phones'. BRAINO_SEED, which a test build
 * may set, does not reach them (HostSeed.h); a scripted test build fixes the
 * code with BRAINO_PHONE_CODE. */
uint32_t drawn() {
    static std::random_device source;
    return static_cast<uint32_t>(source());
}
uint64_t freshKey() {
    const uint64_t high = drawn();
    return high << 32 | drawn();
}

static_assert(PhoneGuard::KEY_COUNT == static_cast<int>(Key::Back) + 1,
              "PhoneGuard::KEY_NAMES is in the order of HostPhones::Key");

Phone* phoneOf(int conn) {
    for (Phone& p : phones) {
        if (p.conn == conn) return &p;
    }
    return nullptr;
}

}   // namespace

std::string jsonText(const char* s) {
    std::string r = "\"";
    for (const char* c = s; *c; ++c) {
        if (*c == '"' || *c == '\\') r += '\\';
        r += *c;
    }
    return r + "\"";
}

void sendYou(const Phone& p) {
    const char* name = room.valid(p.seat) ? room.player(p.seat).name : "";
    HostPhoneServer::send(p.conn, "{\"t\":\"you\",\"token\":" + std::to_string(p.token) + ",\"seat\":" +
                                      std::to_string(p.seat) + ",\"name\":" + jsonText(name) +
                                      ",\"remote\":" + (keyFn ? "true" : "false") +
                                      ",\"paired\":" + (p.paired ? "true" : "false") + "}");
}

/* Every phone's view of the room. Each is sent its own, since whether it
 * buzzed and whether it is the one answering differ. */
void sendState() {
    const int winner = phase == Phase::Answering || phase == Phase::Answered ? room.buzzSeat(answerer) : -1;
    std::string order = "[";
    for (int r = 0; r < room.buzzCount(); ++r) {
        const int s = room.buzzSeat(r);
        if (r) order += ",";
        order += "[" + jsonText(room.player(s).name) + "," + std::to_string(room.buzzBehindMs(r)) + "]";
    }
    order += "]";
    for (const Phone& p : phones) {
        std::string m = "{\"t\":\"state\",\"party\":";
        m += party ? "true" : "false";
        m += ",\"phase\":\"" + std::string(phaseName(phase)) + "\"";
        m += ",\"winner\":" + jsonText(winner >= 0 ? room.player(winner).name : "");
        m += ",\"mine\":";
        m += winner >= 0 && winner == p.seat ? "true" : "false";
        m += ",\"buzzed\":";
        m += p.seat >= 0 && room.rankOf(p.seat) >= 0 ? "true" : "false";
        m += ",\"full\":";
        m += room.full(lastNow) ? "true" : "false";
        m += ",\"order\":" + order;
        m += ",\"mode\":\"" + std::string(remoteMode()) + "\"";
        m += ",\"paired\":";
        m += p.paired ? "true" : "false";
        m += ",\"pairWait\":" + std::to_string(pairing.secondsLeft(lastNow));
        /* Only where it holds: a pad that asks for the PIN. */
        const uint32_t pinWait = HostRuntime::pinPadUp() ? PinTries::shared().secondsLeft(millis()) : 0;
        m += ",\"pinWait\":" + std::to_string(pinWait);
        m += ",\"look\":" + lookJson();
        int sw = 0, sh = 0;
        panelSize(sw, sh);
        m += ",\"sw\":" + std::to_string(sw) + ",\"sh\":" + std::to_string(sh);
        m += askJson(p);
        m += ",\"stage\":" + HostParty::phoneJson(p.seat) + "}";
        HostPhoneServer::send(p.conn, m);
    }
    changed();
}

void releaseKeys(Phone& p) {
    const uint16_t held = p.held;
    p.held = 0;
    for (int k = 0; k < PhoneGuard::KEY_COUNT; ++k) {
        if ((held & (1u << k)) && keyFn) keyFn(static_cast<Key>(k), false);
    }
}

void setParty(bool want) {
    if (party == want) return;
    party = want;
    phase = Phase::Wait;
    room.closeRound();
    std::printf("[phones] party mode %s\n", party ? "on" : "off");
    std::fflush(stdout);
    sendState();
}

/* A paired phone's remote: a key of it, typing, or a finger on its touch pad.
 * Whether the press it becomes is taken is asked as it lands
 * (HostPhonesGuard.cpp). */
static void remote(Phone& p, const PhoneGuard::Message& m) {
    using PhoneGuard::Kind;
    switch (m.kind) {
        case Kind::Key: {
            const uint16_t bit = static_cast<uint16_t>(1u << m.key);
            if (m.down == ((p.held & bit) != 0)) return;   // held already, or let go already
            p.held = static_cast<uint16_t>(p.held ^ bit);
            if (keyFn) keyFn(static_cast<Key>(m.key), m.down);
            return;
        }
        case Kind::Text: typeText(m.text); return;
        case Kind::Delete: typeText("\b"); return;
        case Kind::Enter: typeText("\n"); return;
        case Kind::TouchDown: touch(true, m.x, m.y); return;
        case Kind::TouchUp: touch(false, 0, 0); return;
        case Kind::Say: sayAnswer(m.down); return;
        default: return;
    }
}

void handle(const HostPhoneServer::Event& e, uint32_t now) {
    using HostPhoneServer::Event;
    if (e.kind == Event::Open) {
        Phone p;
        p.conn = e.conn;
        p.heardMs = now;
        phones.push_back(p);
        return;
    }
    Phone* p = phoneOf(e.conn);
    if (!p) return;
    if (e.kind == Event::Close) {
        releaseKeys(*p);
        touch(false, 0, 0);
        const int seat = p->seat;
        phones.erase(phones.begin() + (p - phones.data()));
        /* Not where the phone is back already, on a connection made before
         * this one was found to be dead: its seat is not empty. */
        const bool back = std::any_of(phones.begin(), phones.end(), [seat](const Phone& q) { return q.seat == seat; });
        if (seat >= 0 && !back) room.drop(seat, now, e.text != "left");
        sendState();
        return;
    }
    p->heardMs = now;
    const std::string& t = e.text;
    /* Read once, and only as the page writes it (PhoneGuard.h). The remote
     * is taken only from a phone that typed the code on the television.
     * Group games need none, and nor does asking for the card the code is
     * on. */
    const PhoneGuard::Message asked = PhoneGuard::read(t);
    if (asked.remote() && (!p->paired || asked.kind == PhoneGuard::Kind::Bad)) return;
    int answer = -1;
    {
        /* Playing is using the console, so the idle time is not reached
         * under a group game; a paired phone's remote is a hand on its
         * controls (PhoneActivity.h). Read before the message is acted on: an
         * answer closes the round it counts in. */
        PhoneActivity::State s;
        s.paired = p->paired;
        s.seated = p->seat >= 0;
        s.gameUp = HostParty::up();
        s.quizAsking = party && (phase == Phase::Buzz || phase == Phase::Answering);
        const PhoneLink::Use u = PhoneActivity::useOf(t.c_str(), s);
        used.room = used.room || u.room;
        used.controls = used.controls || u.controls;
    }
    /* A card that stays until a phone uses the console has done its job once
     * one does: it typed the code, has a seat in a group game, or opens one.
     * A phone that has only opened the page still needs the code on it. */
    const auto phoneUses = [] {
        if (joinCard.phoneUsed()) changed();
    };
    if (p->paired || p->seat >= 0 || t.rfind("pick ", 0) == 0 || t.rfind("name ", 0) == 0 || t == "party 1") {
        phoneUses();
    }
    if (asked.remote()) {
        remote(*p, asked);
    } else if (t.rfind("hello ", 0) == 0) {
        /* "hello <token> <key>": the seat it had in a group game, and the key
         * it was given when it last typed the code. */
        char* rest = nullptr;
        p->token = static_cast<uint32_t>(std::strtoul(t.c_str() + 6, &rest, 10));
        const uint64_t key = rest ? std::strtoull(rest, nullptr, 16) : 0;
        if (pairing.knows(key)) p->paired = true;
        int seat = -1;
        if (p->token != 0 && room.join(p->token, 0, "", now, seat) == Party::Join::Rejoined) p->seat = seat;
        if (p->seat < 0) p->token = 0;
        if (p->paired || p->seat >= 0) phoneUses();
        sendYou(*p);
        sendState();
    } else if (t.rfind("pair ", 0) == 0) {
        uint64_t key = 0;
        switch (pairing.tryCode(t.c_str() + 5, now, freshKey(), key)) {
            case PhonePairing::Result::Paired: {
                p->paired = true;
                char hex[17];
                std::snprintf(hex, sizeof hex, "%016llx", static_cast<unsigned long long>(key));
                std::string m = "{\"t\":\"paired\",\"key\":\"";
                m += hex;
                m += "\"}";
                HostPhoneServer::send(p->conn, m);
                std::printf("[phones] a phone typed the code: its remote is taken\n");
                phoneUses();
                break;
            }
            case PhonePairing::Result::Wrong:
                HostPhoneServer::send(p->conn, "{\"t\":\"pair\",\"r\":\"wrong\"}");
                std::printf("[phones] a phone typed a wrong code%s\n",
                            pairing.waiting(now) ? ": no phone may try again for 30 seconds" : "");
                break;
            case PhonePairing::Result::Waiting:
                HostPhoneServer::send(p->conn, "{\"t\":\"pair\",\"r\":\"wait\"}");
                break;
            case PhonePairing::Result::Malformed:
                break;
        }
        std::fflush(stdout);
        /* The state says whether each phone is paired. No "you" here: that
         * is a hello's answer, and a script counts on one for each. */
        sendState();
    } else if (t.rfind("name ", 0) == 0) {
        int seat = -1;
        const uint32_t fresh = (drawn() & 0x7fffffffu) | 1u;
        if (room.join(p->seat >= 0 ? p->token : 0, fresh, t.c_str() + 5, now, seat) == Party::Join::Joined) {
            p->seat = seat;
            p->token = room.player(seat).token;
            HostParty::newPlayer(seat);
        }
        sendYou(*p);
        sendState();
    } else if (t.rfind("pick ", 0) == 0 && !HostParty::up() && !mayOpenGames(now)) {
        /* It would cover the question, or lose its players a moment later. */
        std::printf("[phones] no group game: the console is changing its network\n");
        std::fflush(stdout);
        HostPhoneServer::send(p->conn, "{\"t\":\"note\",\"text\":" +
                                           HostParty::jsonText(Lang::tr("The console is changing its Wi-Fi")) + "}");
    } else if (t.rfind("pick ", 0) == 0 || t.rfind("choose ", 0) == 0 || t == "start" || t == "next" || t == "end" ||
               t.rfind("g ", 0) == 0) {
        if (!HostParty::up() && t.rfind("pick ", 0) == 0) {
            setParty(true);
            joinCard.hide();
        }
        HostParty::message(p->seat, t, now);
        changed();
    } else if (t == "party 1" || t == "party 0") {
        setParty(t == "party 1");
        if (!party) HostParty::close();
        if (party && !questionUp()) {
            joinCard.ask(now, netReady);
            changed();
        }
    } else if (t == "show") {
        if (!questionUp()) {
            joinCard.ask(now, netReady);
            changed();
        }
    } else if (t == "buzz") {
        /* Still ranked once somebody is answering: the order says who was
         * next, and the next has a go if the first runs out of time. */
        if (party && (phase == Phase::Buzz || phase == Phase::Answering) && room.buzz(p->seat, e.atMs)) sendState();
    } else if (PhoneGuard::readAnswer(t, answer)) {
        /* From the phone whose turn it is, over the quiz it buzzed in on:
         * asked again as the answer is pressed (tap()). */
        if (party && phase == Phase::Answering && p->seat >= 0 && p->seat == room.buzzSeat(answerer) &&
            answerMayLand(now)) {
            pressAnswer(answer);
            phase = Phase::Answered;
            room.closeRound();
            phaseUntilMs = now + BETWEEN_ROUNDS_MS;
            sendState();
        }
    }
}

}   // namespace detail
}   // namespace HostPhones
