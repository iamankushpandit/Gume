// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

/* What the phone link draws over the picture; see HostPhones.h. */
#include "HostPhonesState.h"

#include "HostFit.h"
#include "HostParty.h"
#include "HostPartyGame.h"
#include "HostPhonesCard.h"
#include "ui/Lang.h"

#include <algorithm>

namespace HostPhones {

using namespace detail;

namespace {
std::vector<uint32_t> cardPx;
int cardW = 0, cardH = 0, cardX = 0, cardY = 0;
uint32_t cardGen = 0, builtGen = 0;
int builtFor = 0;
constexpr size_t NAMES_A_LINE = 4;   // names on one line of the card
}   // namespace

/* Nothing of the game is covered while a question is up: the party's state
 * is a strip in the top bar in the title's place, as a firmware notice
 * takes it: Home, the padlock, the speaker and the clock stay in view. When
 * the card with the QR code comes up, and when it goes, is PhoneJoinCard.h;
 * no round opens while it is up. */
bool overlay(Overlay& out, int physW, int physH, int uiScale) {
    if (!on) return false;
    if (HostParty::up()) {   // with no code in its corner while a network is looked for
        std::lock_guard<std::mutex> g(netLock);
        return HostParty::overlay(out, physW, physH, uiScale, url, qr);
    }
    const bool card = joinCard.drawn(lastNow);
    /* Asked for while a network is still being looked for. The thread that
     * looks may be writing the codes, so nothing here reads them till then. */
    const bool looking = card && joinCard.looking();
    /* A party's state goes in the top bar, in the title's place. A screen
     * with no top bar has no room for it, and the phones say it anyway. */
    const bool state = !card && party && headerLeftEnd > 0 && headerY1 > headerY0;
    if (!card && !state) return false;
    const int sizeKey = physW * 7 + physH * 13 + uiScale + (card ? 1 : 0) + (party ? 2 : 0) + (looking ? 4 : 0);
    if (builtGen != wantGen || builtFor != sizeKey) {
        if (card) {
            std::vector<std::string> lines;
            std::string title;
            bool reachable = false;
            const std::string first = joinFirst();
            {
                std::lock_guard<std::mutex> g(netLock);
                /* Every line is one sentence in the console's language,
                 * its network name, password and address filled in. */
                using HostParty::fmt;
                title = Lang::tr(party ? "Join the group games" : "Use a phone as the controller");
                reachable = !looking && !url.empty();
                if (looking) {
                    lines.push_back(Lang::tr("Looking for networks"));
                    lines.push_back(Lang::tr("Please wait..."));
                } else if (!reachable) {
                    title = Lang::tr("No network for phones");
                    lines.push_back(Lang::tr("Join a Wi-Fi network in Settings,"));
                    lines.push_back(Lang::tr("then press the phone button again"));
                } else if (net.own && qrPage.size) {
                    lines.push_back(fmt(Lang::tr("Wi-Fi %s, password %s"), net.ssid.c_str(), net.password.c_str()));
                    lines.push_back(fmt(Lang::tr("then %s"), url.c_str()));
                } else if (net.own) {
                    lines.push_back(fmt(Lang::tr("Scan with the camera, or join Wi-Fi %s"), net.ssid.c_str()));
                    lines.push_back(fmt(Lang::tr("Password %s, then open %s"), net.password.c_str(), url.c_str()));
                } else if (!first.empty()) {   // it has changed networks under the phones
                    title = Lang::tr("Bring the phones back");
                    lines.push_back("1. " + fmt(Lang::tr("Join this phone to %s."), first.c_str()));
                    lines.push_back("2. " + fmt(Lang::tr("Scan this code, or open %s"), url.c_str()));
                } else {
                    lines.push_back(Lang::tr("Scan with the camera, or open"));
                    lines.push_back(url);
                }
            }
            if (!reachable) {
                /* nothing to join, so nothing more to say */
            } else if (!party) {
                lines.push_back(Lang::tr("A phone is a remote, or a buzzer in group games"));
            } else {
                /* Who has joined, four names a line, so eight players are
                 * two lines of names rather than one too small to read. */
                std::vector<std::string> names;
                for (int s = 0; s < Party::MAX_PLAYERS; ++s) {
                    if (room.valid(s)) names.push_back(room.player(s).name);
                }
                if (names.empty()) lines.push_back(Lang::tr("Nobody has joined yet"));
                for (size_t i = 0; i < names.size(); i += NAMES_A_LINE) {
                    std::string who;
                    for (size_t k = i; k < names.size() && k < i + NAMES_A_LINE; ++k) who += (k > i ? ", " : "") + names[k];
                    lines.push_back(who);
                }
                lines.push_back(Lang::tr(gridShown ? "Phones buzz in on this quiz" : "Open a quiz to buzz in, or play group games"));
            }
            /* For a test, which of the cards this is, and the network it sends
             * phones to first: never the console's own, nor its password. */
            if (HostFit::words) {
                HostFit::wordsNow(title.c_str());
                if (!first.empty() && reachable) HostFit::wordsNow(lines.front().c_str());
            }
            /* The code a phone types before its remote is taken. Shown here
             * and on About's phones page, never logged (PhonePairing.h). */
            char code[8];
            if (reachable && keyFn && pairingCode(code, sizeof code)) {
                lines.push_back(HostParty::fmt(Lang::tr("Code for the remote: %s"), code));
            }
            cardW = physW * 11 / 20;
            cardH = physH * 17 / 20;
            const std::vector<std::string> buttons =
                reachable ? std::vector<std::string>{Lang::tr("Group games"), Lang::trc("button", "Close")}
                          : std::vector<std::string>{Lang::trc("button", "Close")};
            cardParty = reachable;
            std::vector<HostPhonesCard::Rect> rects;
            const HostQr::Code* code1 = reachable ? &qr : nullptr;
            const HostQr::Code* code2 = reachable && qrPage.size ? &qrPage : nullptr;
            const int used = HostPhonesCard::paint(cardPx, cardW, cardH, uiScale, title, code1, lines, buttons, &rects, code2);
            if (used < cardH) {   /* the card is as tall as what is on it */
                cardH = used;
                HostPhonesCard::paint(cardPx, cardW, cardH, uiScale, title, code1, lines, buttons, &rects, code2);
            }
            cardX = (physW - cardW) / 2;
            cardY = (physH - cardH) / 2;
            cardStopCount = 0;
            for (const HostPhonesCard::Rect& r : rects) {
                if (cardStopCount >= 2) break;
                cardStops[cardStopCount++] = Box{static_cast<int16_t>((cardX + r.x0) / uiScale),
                                                 static_cast<int16_t>((cardY + r.y0) / uiScale),
                                                 static_cast<int16_t>((cardX + r.x1) / uiScale - 1),
                                                 static_cast<int16_t>((cardY + r.y1) / uiScale - 1)};
            }
        } else {
            /* From the last of the bar's controls to short of the clock. */
            cardY = headerY0 * uiScale;
            cardH = (headerY1 - headerY0 + 1) * uiScale;
            cardX = (headerLeftEnd + 3) * uiScale;   // the title starts a pixel on
            cardW = physW * 79 / 100 - cardX;
            HostPhonesCard::badge(cardPx, cardW, cardH, uiScale, partyLine());
        }
        builtGen = wantGen;
        builtFor = sizeKey;
        ++cardGen;
    }
    out.x = cardX;
    out.y = cardY;
    out.w = cardW;
    out.h = cardH;
    out.argb = cardPx.data();
    out.generation = cardGen;
    return true;
}

}   // namespace HostPhones
