// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

/* The console changes its Wi-Fi with phones on the one it has (issue 413).
 *
 * One radio is the console's own network or a station on somebody else's, so
 * joining a network takes phones off, and so does forgetting the one the
 * console is on. The Wi-Fi screen asks first (src/games/WifiConnect.cpp), and
 * the words are made here: the question goes to every phone that typed the
 * code as well, because on a console with no buttons that phone is the only
 * thing to answer it with. Then every phone is told what to do, and has a
 * moment to read it before the network goes (HostWifiOs::tellFirst()).
 *
 * The network's name is on the television and on those phones; its password
 * is on neither, and no code here carries it. */

#include "HostHotspot.h"
#include "HostParty.h"
#include "HostPartyGame.h"
#include "HostPhonesState.h"
#include "HostWifiOs.h"
#include "hal/PhoneLink.h"
#include "ui/Lang.h"

#include <cstdio>
#include <string>

namespace HostPhones {
namespace detail {
namespace {

constexpr uint32_t TELL_MS = 1500;       // to be sent it, and to have it on the page
constexpr uint32_t GOES_MS = TELL_MS + 3000;   // and for the network to go
constexpr uint32_t BACK_MS = Party::ASLEEP_GRACE_MS;   // how long the card says how to come back

bool asking = false;
std::string askAbout;                    // the network to be joined, or "" for forgetting
unsigned askPhones = 0;
bool askOwn = false;                     // they are on the console's own Wi-Fi
std::string askTitle, askText, askYes;
PhoneLink::Answer answered = PhoneLink::Answer::None;

/* The last change that took phones off, until they are back. */
bool changedOnce = false;
uint32_t changedMs = 0;
unsigned phonesThen = 0;
bool backAgain = true;

/* Whether a join of `network`, or forgetting ("") the one it is on, takes the
 * page from a phone that has it open. */
bool cutsOff(const std::string& network) {
    if (!serving() || phones.empty()) return false;
    const bool own = HostHotspot::up();
    const HostWifiOs::Link l = HostWifiOs::link();
    if (network.empty()) return !own && l.associated && HostWifiOs::leavesWhenForgotten();
    return own || (l.associated && l.ssid != network);
}

void copy(char* out, size_t size, const std::string& s) { std::snprintf(out, size, "%s", s.c_str()); }

/* "JOIN" is the keyboard's own word on the Wi-Fi screen; "Join" is the
 * invitation's to a game, and some languages say "Play" for it. */
void composeQuestion() {
    askTitle = Lang::tr("Phones will disconnect");
    askYes = Lang::tr(askAbout.empty() ? "Forget" : "JOIN");
    askText = HostParty::fmt(Lang::tr("Phones connected now: %u."), askPhones) + " " +
              Lang::tr(askOwn ? Lang::key("They are on the console's own Wi-Fi, which stops when the console joins another.")
                              : Lang::key("They are on the network that the console is about to leave.")) +
              " " +
              (askAbout.empty() ? std::string(Lang::tr("The console then makes a Wi-Fi of its own. Each phone comes back by "
                                                       "scanning the code on this screen."))
                                : HostParty::fmt(Lang::tr("Each phone comes back by joining %s too and then scanning the new "
                                                          "code on this screen."),
                                                 askAbout.c_str()));
}

}   // namespace

std::string askJson(const Phone& p) {
    if (!asking || !p.paired) return std::string();
    using HostParty::jsonText;
    return ",\"ask\":{\"title\":" + jsonText(askTitle) + ",\"text\":" + jsonText(askText) + ",\"yes\":" +
           jsonText(askYes) + ",\"no\":" + jsonText(Lang::tr("Not now")) + "}";
}

/* Not on a dark panel: what is asked there cannot be seen. */
void sayAnswer(bool yes) {
    if (asking && !panelDark()) answered = yes ? PhoneLink::Answer::Yes : PhoneLink::Answer::No;
}

bool questionUp() { return asking; }

bool mayOpenGames(uint32_t now) { return !asking && (!changedOnce || now - changedMs >= GOES_MS); }

std::string joinFirst() {
    if (!changedOnce || backAgain || !netReady) return std::string();
    {
        std::lock_guard<std::mutex> g(netLock);
        if (net.own || url.empty()) return std::string();
    }
    return HostWifiOs::link().ssid;
}

void tickMove(uint32_t now) {
    if (!changedOnce || backAgain) return;
    /* Not before the old network has gone: they are all still there. */
    if (now - changedMs < GOES_MS) return;
    /* A phone whose Wi-Fi went closes nothing, and its connection is here for
     * twenty seconds more: back is one that has connected, or said something,
     * since the network went. */
    unsigned back = 0;
    for (const Phone& p : phones) back += static_cast<int32_t>(p.heardMs - (changedMs + GOES_MS)) >= 0;
    if (back < phonesThen && now - changedMs < BACK_MS) return;
    backAgain = true;
    changed();
}

}   // namespace detail
}   // namespace HostPhones

using namespace HostPhones;
using namespace HostPhones::detail;

bool PhoneLink::question(const char* network, Question* out) {
    if (!asking) {
        if (!cutsOff(network)) return false;
        asking = true;
        answered = Answer::None;
        askAbout = network;
        askPhones = static_cast<unsigned>(phones.size());
        askOwn = HostHotspot::up();
        composeQuestion();
        sendState();
    } else {
        composeQuestion();      // the language may have changed since
    }
    if (out) {
        copy(out->title, sizeof out->title, askTitle);
        copy(out->text, sizeof out->text, askText);
    }
    return true;
}

void PhoneLink::questionOver() {
    if (!asking) return;
    asking = false;
    answered = Answer::None;
    sendState();
}

PhoneLink::Answer PhoneLink::takeAnswer() {
    const Answer a = answered;
    answered = Answer::None;
    return a;
}

bool PhoneLink::groupGameUp() { return HostParty::up(); }

uint32_t PhoneLink::leaving(const char* network) {
    const std::string to = network;
    const bool cut = cutsOff(to);
    questionOver();
    if (!to.empty()) HostWifiOs::ownerSaysYes();
    if (!cut) return 0;
    std::string m = "{\"t\":\"moving\",\"title\":" + HostParty::jsonText(Lang::tr("The console is changing its Wi-Fi")) +
                    ",\"steps\":[";
    if (!to.empty()) m += HostParty::jsonText(HostParty::fmt(Lang::tr("Join this phone to %s."), to.c_str())) + ",";
    m += HostParty::jsonText(Lang::tr("Scan the new code on the TV."));
    if (!to.empty()) m += "," + HostParty::jsonText(Lang::tr("If the TV shows another Wi-Fi by then, join that one."));
    m += "]}";
    HostPhoneServer::sendAll(m);
    HostWifiOs::tellFirst(TELL_MS);
    changedOnce = true;
    backAgain = false;
    changedMs = lastNow;
    phonesThen = static_cast<unsigned>(phones.size());
    std::printf("[phones] the console changes its network: %u told\n", phonesThen);
    std::fflush(stdout);
    return TELL_MS;
}

const char* PhoneLink::leavingNote() {
    return changedOnce && !backAgain ? Lang::tr("The phones can come back in a moment.") : "";
}
