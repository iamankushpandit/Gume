// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

/* See HostPhones.h. */
#include "HostPhones.h"

#include "BrainoMarkSvg.h"
#include "HostConsole.h"
#include "HostParty.h"
#include "HostPartyGame.h"
#include "HostPhoneServer.h"
#include "HostPhonesState.h"
#include "HostRuntime.h"
#include "HostTestEnv.h"
#include "HostWifiOs.h"
#include "HotspotPolicy.h"
#include "PhoneActivity.h"
#include "PhoneIdle.h"
#include "PhoneMark.h"
#include "PhonePairing.h"
#include "ui/Lang.h"

#include <Arduino.h>

#include <TFT_eSPI.h>
#include <dirent.h>
#include <unistd.h>

#include <algorithm>
#include <atomic>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <mutex>
#include <random>
#include <string>
#include <thread>
#include <vector>

namespace HostPhones {
namespace detail {

KeyFn keyFn = nullptr;
bool on = false;
std::mutex netLock;
HostHotspot::Network net;
std::atomic<bool> netReady{false};
HostQr::Code qr;
HostQr::Code qrPage;
std::string url;

std::vector<Phone> phones;
Party::Room room;
bool party = false;
bool byTile = false;                    // turned on by the launcher's tile
Phase phase = Phase::Wait;
int answerer = -1;
uint32_t phaseUntilMs = 0;
PhoneJoinCard::Card joinCard;
uint32_t lastNow = 0;
int16_t topOfScreen = 0;
int16_t headerLeftEnd = 0;
int16_t headerY0 = 0, headerY1 = 0;
int16_t screenW = 0;
int shownSecond = -1;
Box grid[4];
bool gridShown = false;
uint32_t wantGen = 1;
Box cardStops[2];
int cardStopCount = 0;
bool cardParty = false;
/* What phones have done with the console, and its own controls that the
 * firmware does not hear of, since the runtime last asked (PhoneActivity.h,
 * noteLocalUse(), takeUse()). */
PhoneLink::Use used;

void changed() { ++wantGen; }

bool coveredAt(uint32_t now) { return HostParty::up() || joinCard.drawn(now); }

}   // namespace detail

using namespace detail;

namespace {

std::thread starter;
/* Set to let a starter still deciding on a network give up (unlisten()). */
std::atomic<bool> starterCancel{false};
bool onDemand = false;
bool listening = false;
int listenPort = 0;
PhoneIdle idle(IDLE_MS);            // when a page nobody uses stops listening
uint32_t gridReadMs = 0;

/* The search for the network phones use, as the frame loop sees it. */
bool netAnnounced = false;          // it is over, and networkFound() has said so
bool netReachable = false;          // and a phone can open the page where it ended
/* Whether that network is still there, asked every NET_CHECK_MS. */
constexpr uint32_t NET_CHECK_MS = 3000;
uint32_t netCheckMs = 0;
HotspotPolicy::StationWatch stationWatch;
/* It was not, so the console looked again; and what decides whether the card
 * comes up by itself when it has an answer (PhoneJoinCard::afterChange()). */
bool lookedAgain = false;
bool phoneWasOn = false;            // a phone had the page open where phones were last met
constexpr uint32_t PHONE_WAS_ON_MS = 60000;
uint32_t phonesSeenMs = 0;          // the last time one had it open; 0, never
std::string givenAddress;           // the address phones were last given; empty for the console's own network
bool localPressed = false;          // something on the console itself has been pressed
bool wakingPress = false;           // the contact that is down began on a dark panel (claims())

/* A new code on the television: every phone has to type it. */
void renewCode() {
    std::random_device rd;
    pairing.renew(rd());
}

/* The network phones reach the page on: the console's own, or the one it is
 * on. With neither there is no address, and the card says that rather than
 * offer a code no phone can open. */
void findNetwork() {
    if (starter.joinable()) starter.join();
    starterCancel = false;
    netReady = false;
    netAnnounced = false;
    stationWatch.reset();
    {
        /* Where phones were told to come is where they are not to go now. */
        std::lock_guard<std::mutex> g(netLock);
        net = HostHotspot::Network();
        url.clear();
        qr = HostQr::Code();
        qrPage = HostQr::Code();
    }
    joinCard.lost();
    changed();
    const int port = listenPort;
    /* The hotspot takes seconds to come up; the screen must not wait for it. */
    starter = std::thread([port] {
        HostHotspot::Network n = HostHotspot::start(starterCancel);
        if (starterCancel) return;
        /* The page answers a private network alone. Sent to any other address,
         * every phone would be turned away without a word. */
        const bool reachable = HostPhoneServer::inRoom(n.address);
        if (!n.address.empty() && !reachable) {
            std::printf("[phones] this network gives the console a public address, and the page answers a "
                        "private one alone: no phone can join on it\n");
            std::fflush(stdout);
        }
        std::lock_guard<std::mutex> g(netLock);
        net = n;
        if (!reachable) {
            netReady = true;
            return;
        }
        url = "http://" + n.address + (port == 80 ? std::string() : ":" + std::to_string(port)) + "/";
        HostPhoneServer::setHome(url);
        /* RFC 8908's answer, which the hotspot's DHCP names (option 114): a
         * phone that joins the console's own network is told it is a
         * sign-in network and opens the page by itself. Older phones get
         * there through the redirect every other address answers with. */
        HostPhoneServer::addFile("/captive", "application/captive+json",
                                 "{\"captive\":true,\"user-portal-url\":\"" + url + "\"}");
        /* On the console's own network the code joins it, name and
         * password both: a phone camera reads it and offers to join. */
        qr = HostQr::encode((n.own ? HotspotPolicy::wifiQrText(n.ssid, n.password) : url).c_str());
        qrPage = n.own && !n.portal ? HostQr::encode(url.c_str()) : HostQr::Code();
        netReady = true;
    });
}

/* The page, and its network. */
bool listen() {
    if (listening) return true;
    const char* portEnv = std::getenv("BRAINO_PHONES_PORT");
    int port = portEnv ? std::atoi(portEnv) : (::geteuid() == 0 ? 80 : 8080);
    if (!HostPhoneServer::start(port) && port != 8080 && HostPhoneServer::start(8080)) port = 8080;
    if (!HostPhoneServer::running()) return false;
    listening = true;
    listenPort = port;
    HostPhoneServer::addFile("/map.svg", "image/svg+xml", HostParty::mapSvg());
    HostPhoneServer::addFile("/mark.svg", "image/svg+xml", PhoneMark::wordmark(BRAINO_MARK_SVG));
    findNetwork();
    return true;
}

/* Nobody has used it for IDLE_MS: the page and the hotspot go. */
void unlisten() {
    if (!listening) return;
    starterCancel = true;
    if (starter.joinable()) starter.join();
    HostParty::close();
    for (Phone& ph : phones) releaseKeys(ph);
    phones.clear();
    HostPhoneServer::stop();
    HostHotspot::stop();
    listening = false;
    netReady = false;
    netAnnounced = false;
    lookedAgain = phoneWasOn = false;
    party = false;
    std::printf("[phones] no phone for %u minutes: the page has stopped listening\n", IDLE_MS / 60000u);
    std::fflush(stdout);
    changed();
}

/* The network phones use can go from under them: the hotspot gives the radio
 * to the Wi-Fi screen, the console joins the owner's network, or it loses the
 * one it was on, which its station says and its address does not
 * (HotspotPolicy::StationWatch). Only where the network is this program's
 * business (managesNetwork()): elsewhere it is the computer's. A console
 * with no address and none to be had has lost nothing -- that would look
 * again every few seconds. */
bool networkGone() {
    bool own = false;
    std::string address;
    {
        std::lock_guard<std::mutex> g(netLock);
        own = net.own;
        address = net.address;
    }
    if (own) return !HostHotspot::up() || HostHotspot::joinedElsewhere();
    const HostWifiOs::Link l = HostWifiOs::link();
    return stationWatch.lost(l.associated && l.hasAddress) || HostHotspot::lanAddress() != address;
}

/* A search is over. The card can say what it found, and after a change it may
 * come up by itself (PhoneJoinCard::afterChange()). */
void networkFound(uint32_t now) {
    netAnnounced = true;
    bool same = false;
    {
        std::lock_guard<std::mutex> g(netLock);
        netReachable = !url.empty();
        if (netReachable) {
            /* The console's own network never counts as the same: each one has
             * a new name and password. */
            same = !net.own && net.address == givenAddress;
            givenAddress = net.own ? std::string() : net.address;
        }
    }
    if (lookedAgain) {
        using PhoneJoinCard::Raise;
        const Raise raise = PhoneJoinCard::afterChange(same, !onDemand && !localPressed, phoneWasOn);
        if (raise != Raise::No) joinCard.raise(raise == Raise::Stays);
    }
    lookedAgain = false;
    if (netReachable) phoneWasOn = false;   // else its phone is still waiting for a code
    joinCard.drawable(now, netReachable);
    changed();
}

/* For the stage that says how to join: what is under the first step. */
HostParty::Door wayIn() {
    HostParty::Door d;
    d.phones = static_cast<unsigned>(phones.size());
    d.looking = !netAnnounced;
    if (d.looking) return d;     // the thread that looks may be writing
    const std::string first = joinFirst();
    std::lock_guard<std::mutex> g(netLock);
    if (url.empty()) return d;
    if (!first.empty()) d.first = HostParty::fmt(Lang::tr("Join this phone to %s."), first.c_str());
    if (net.own) d.how.push_back(HostParty::fmt(Lang::tr("Wi-Fi %s, password %s"), net.ssid.c_str(), net.password.c_str()));
    d.how.push_back(net.own ? HostParty::fmt(Lang::tr("then %s"), url.c_str()) : url);
    return d;
}

}   // namespace

/* Whether this device can put its picture on a television: the kernel
 * lists an HDMI connector, plugged in or not. Phones and group games are
 * for a room looking at one big screen, so they are offered where there
 * can be one and nowhere else (the owner's decision, 2026-12-21), whatever
 * the platform. Looked for once, at start-up. */
static bool hasHdmiSocket() {
    DIR* dir = opendir("/sys/class/drm");
    if (dir == nullptr) return false;
    bool found = false;
    while (const dirent* entry = readdir(dir)) {
        if (std::strstr(entry->d_name, "HDMI") != nullptr) {
            found = true;
            break;
        }
    }
    closedir(dir);
    return found;
}

void begin(const Setup& setup) {
    keyFn = setup.keys;
    const char* env = HostTestEnv::get("BRAINO_PHONES");
    const bool hdmi = HostConsole::detect().display == HostConsole::Display::Hdmi || hasHdmiSocket();
    on = env ? std::strcmp(env, "0") != 0 : setup.always || hdmi;
    /* The console's own network is for a room round a television: HDMI or
     * none, whatever else offers phones (HotspotPolicy.h). */
    HostHotspot::offer(hdmi);
    if (!on) {
        std::printf("[phones] not offered: no HDMI socket found\n");
        std::fflush(stdout);
        return;
    }
    /* A code for this run, drawn at random. In a test build only
     * (-DBRAINO_TEST_HOOKS=ON), BRAINO_PHONE_CODE fixes it for a script
     * driving phones (tools/walk_test.py, the game maker); the log says that
     * it was fixed, never what to. Any other build never reads the variable,
     * so no environment can give every console one known code (issue 57).
     * A new code asked for later is always drawn at random. */
    renewCode();
#if GUME_HOST_TEST_HOOKS
    const char* fixed = std::getenv("BRAINO_PHONE_CODE");
    if (fixed && std::strlen(fixed) == PhonePairing::DIGITS &&
        std::strspn(fixed, "0123456789") == static_cast<size_t>(PhonePairing::DIGITS)) {
        pairing.renew(static_cast<uint32_t>(std::atoi(fixed)));
        std::printf("[phones] test hook: the pairing code was fixed by BRAINO_PHONE_CODE\n");
    }
#endif
    onDemand = setup.onDemand && !(env && std::strcmp(env, "listen") == 0);
    HostParty::attach(&room, [](int seat, const std::string& json) {
        for (const Phone& ph : phones) {
            if (ph.seat == seat) HostPhoneServer::send(ph.conn, json);
        }
    });
    if (!onDemand && !listen()) on = false;
    /* Up until a phone, or something here, is used (PhoneJoinCard.h). None
     * without a page: nothing could be done with it, and it would keep the
     * console awake. */
    if (on && !onDemand && setup.firstCard) joinCard.raise(true);
    std::printf("[phones] %s\n", !on ? "the page could not listen" : onDemand ? "the page listens once the phone button or the Group games tile is pressed" : "the page listens from start-up");
    std::fflush(stdout);
}

void shutdown() {
    starterCancel = true;
    if (starter.joinable()) starter.join();
    if (!on) return;
    HostPhoneServer::stop();
    HostHotspot::stop();
}

bool enabled() { return on; }

bool serving() { return on && listening; }

unsigned phoneCount() { return listening ? static_cast<unsigned>(phones.size()) : 0u; }

bool pairingCode(char* out, unsigned size) {
    if (!on) return false;
    pairing.codeText(out, size);
    return true;
}

void newPairingCode() {
    if (!on) return;
    renewCode();
    endPresses();
    touch(false, 0, 0);   // nobody will say that a finger on the pad has lifted
    for (Phone& ph : phones) ph.paired = false;
    std::printf("[phones] a new pairing code: every phone has to type it\n");
    std::fflush(stdout);
    for (const Phone& ph : phones) sendYou(ph);
    sendState();
    changed();   // a card that is up has the old one on it
}

PhoneLink::Use takeUse() {
    PhoneLink::Use u = used;
    used = PhoneLink::Use{};
    /* The card that waits for a first phone keeps the picture up, as a room
     * that plays does: in the dark there is no card (PhoneJoinCard.h). */
    if (joinCard.holdsAwake()) u.room = true;
    return u;
}

void noteLocalUse() {
    localPressed = true;
    /* A key pressed in the dark the firmware does see, as the press that
     * wakes it. */
    if (!panelDark()) used.controls = true;
}

bool noteLocalInput(bool worksCard) {
    noteLocalUse();
    if (!on) return false;
    if (HostParty::up()) {   // the stage is over any card
        if (!panelDark()) used.room = true;
        return false;
    }
    if (!joinCard.wanted()) return false;
    const bool taken = joinCard.pressed(lastNow, worksCard);
    if (!joinCard.wanted()) changed();
    return taken;
}

void tick(uint32_t now, TFT_eSPI* panel) {
    if (!on) return;
    watchScreen(panel);
    HostPhoneServer::Event e;
    while (HostPhoneServer::next(e)) handle(e, now);
    const int freed = room.expire(now);
    lastNow = now;
    /* A seat whose phone has been gone for a minute can go to somebody new,
     * and a phone turned away is told so when that minute is up. */
    static bool fullShown = false;
    const bool full = room.full(now);
    if (freed > 0 || full != fullShown) sendState();
    fullShown = full;
    if (!phones.empty()) phonesSeenMs = now ? now : 1;
    HostHotspot::notePhones(phoneCount());
    /* A wait starting or ending is news to every phone, and so is a PIN pad
     * opening while one runs: the page counts its seconds down there. */
    static bool pinWaitShown = false, pairWaitShown = false;
    const bool pinWait = HostRuntime::pinPadUp() && pinWaiting(), pairWait = pairing.waiting(now);
    if (pinWait != pinWaitShown || pairWait != pairWaitShown) {
        pinWaitShown = pinWait;
        pairWaitShown = pairWait;
        sendState();
    }
    if (joinCard.expire(now)) changed();
    /* Settings changed the language: the card, the badge and every phone's
     * words are in the old one. */
    static Lang::Id language = Lang::current();
    if (Lang::current() != language) {
        language = Lang::current();
        changed();
        sendState();
    }
    if (party && phase == Phase::Answering) {
        const int left = static_cast<int>((phaseUntilMs - now + 999) / 1000);
        if (left != shownSecond) {
            shownSecond = left;
            changed();
        }
    }
    /* Only a party reads the screen: a quiz's answers, and where the title
     * is. */
    if (party && panel && now - gridReadMs >= GRID_EVERY_MS) {
        gridReadMs = now;
        const bool was = gridShown;
        gridShown = quizNow();
        if (was != gridShown) changed();
    }
    if (HostParty::inviting()) HostParty::door(wayIn());
    HostParty::tick(now);
    tickMove(now);
    /* The tile was looked at and left with nobody in the room: no quiz is
     * asked to a group there is not. */
    if (byTile && !HostParty::up()) {
        byTile = false;
        if (room.connected() == 0) setParty(false);
    }
    if (HostParty::takeTell()) sendState();
    if (!HostParty::up()) tickTyping(now);
    if (party && !HostParty::up()) stepParty(now);
    if (netReady && !netAnnounced) networkFound(now);
    if (listening && netReady && now - netCheckMs >= NET_CHECK_MS && HostHotspot::managesNetwork()) {
        netCheckMs = now;
        if (networkGone()) {
            std::printf("[phones] the network changed: looking again\n");
            std::fflush(stdout);
            lookedAgain = true;
            if (phonesSeenMs != 0 && now - phonesSeenMs < PHONE_WAS_ON_MS) phoneWasOn = true;
            findNetwork();
        }
    }
    if (onDemand && listening && idle.over(now, static_cast<unsigned>(phones.size()), joinCard.wanted())) unlisten();
}

int stops(int16_t* x0, int16_t* y0, int16_t* x1, int16_t* y1, int max) {
    if (!on) return 0;
    if (HostParty::up()) return HostParty::stops(x0, y0, x1, y1, max);
    if (joinCard.drawn(lastNow)) {
        int n = 0;
        for (int i = 0; i < cardStopCount && n < max; ++i, ++n) {
            x0[n] = cardStops[i].x0;
            y0[n] = cardStops[i].y0;
            x1[n] = cardStops[i].x1;
            y1[n] = cardStops[i].y1;
        }
        return n;
    }
    return 0;
}

bool covers() { return on && coveredAt(lastNow); }

bool claims(uint32_t now, bool down, int16_t x, int16_t y) {
    if (!down) {
        const bool was = buttonHeld;
        buttonHeld = false;
        wakingPress = false;
        return was;
    }
    if (buttonHeld) return true;
    /* A dark panel shows neither a party game nor a card, so a press on one
     * is the firmware's: it wakes for it, as it does for any touch. The same
     * press is still down once the picture is back, and presses nothing. */
    if (panelDark()) {
        wakingPress = true;
        return false;
    }
    if (wakingPress) {
        buttonHeld = coveredAt(now);
        return buttonHeld;
    }
    /* A party game owns the whole screen: every press is the stage's. The
     * firmware never sees it, so say here that it was use: every contact that
     * gets this far over the stage is the console's own or a paired phone's,
     * since a group's answer is not pressed under one (tap()). */
    if (HostParty::up()) {
        buttonHeld = true;
        used.controls = used.room = true;
        HostParty::press(x, y, now);
        changed();
        return true;
    }
    /* A press while a card is up only puts the card away, what is under
     * it cannot be seen -- unless it is on Party games. */
    if (joinCard.drawn(now)) {
        if (joinCard.up(now) && cardParty && cardStopCount > 0 && x >= cardStops[0].x0 && x <= cardStops[0].x1 &&
            y >= cardStops[0].y0 && y <= cardStops[0].y1) {
            std::printf("[phones] party games from the join card\n");
            std::fflush(stdout);
            if (mayOpenGames(now)) {
                setParty(true);
                HostParty::open();
            }
        }
        joinCard.hide();
        buttonHeld = true;
        used.controls = true;
        changed();
        return true;
    }
    return false;
}

bool back() {
    if (HostParty::up()) {
        HostParty::back();
    } else if (joinCard.drawn(lastNow)) {
        joinCard.hide();
    } else {
        return false;
    }
    changed();
    return true;
}

void openCard() {
    if (!on) return;
    std::printf("[phones] the phone button: showing the join card\n");
    const bool pageUp = listen();   // which looks for a network too, if the page was not up
    if (!pageUp) std::printf("[phones] the page could not listen\n");
    std::fflush(stdout);
    if (!pageUp) return;            // so there is nothing for a card to say
    if (netAnnounced && !netReachable) findNetwork();   // none last time: there may be one now
    idle.asked(lastNow);
    joinCard.ask(lastNow, netReady);
    /* The press that asked is still down, and must not put it away again. */
    buttonHeld = true;
    changed();
}

/* The group games' tile on the launcher. The same page and the same network
 * as the card's, with nothing in front of the room but how to join. */
void openGroupGames() {
    if (!on) return;
    if (!mayOpenGames(lastNow)) {   // it would lose its players a moment later
        std::printf("[phones] no group game: the console is changing its network\n");
        std::fflush(stdout);
        return;
    }
    std::printf("[phones] group games from their tile\n");
    std::fflush(stdout);
    if (!listen()) {
        std::printf("[phones] the page could not listen\n");
        std::fflush(stdout);
        return;
    }
    if (netAnnounced && !netReachable) findNetwork();
    idle.asked(lastNow);
    joinCard.hide();
    byTile = !party;
    setParty(true);
    HostParty::invite();
    buttonHeld = true;   // the press that asked is still down
    changed();
}

}   // namespace HostPhones
