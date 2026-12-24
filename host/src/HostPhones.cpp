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
#include "HotspotPolicy.h"
#include "PhoneActivity.h"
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
int16_t tapX = 0, tapY = 0;
int tapAnswer = -1;
uint32_t tapUntilMs = 0;
uint32_t wantGen = 1;
Box cardStops[2];
int cardStopCount = 0;
bool cardParty = false;
/* Somebody used the console from a phone, or pressed a group game, since
 * the runtime last asked (PhoneActivity.h, takeUse()). */
bool used = false;
bool everUsed = false;

void changed() { ++wantGen; }

bool joinCardUp(uint32_t now) { return joinCard.up(now); }

bool coveredAt(uint32_t now) { return HostParty::up() || (joinCardUp(now) && netReady); }

}   // namespace detail

using namespace detail;

namespace {

std::thread starter;
/* Set to let a starter still deciding on a network give up (unlisten()). */
std::atomic<bool> starterCancel{false};
bool onDemand = false;
bool listening = false;
int listenPort = 0;
uint32_t busyMs = 0;                // the last time a phone, a card or a game was there
bool netAnnounced = false;
uint32_t netCheckMs = 0;            // see tick(): has the phones' network changed?
constexpr uint32_t NET_CHECK_MS = 3000;
bool cardWhenFound = false;         // show the card once the new network is found
uint32_t gridReadMs = 0;

/* A new code on the television: every phone has to type it. */
void renewCode() {
    std::random_device rd;
    pairing.renew(rd());
}

/* The wordmark alone, as the launcher's corner shows it: the badge's own
 * artwork with its view cut to the letters (gen_logo_mask.py's
 * WORDMARK_TOP is 300; the letters' ink is x 24..361, y 328..429). */
std::string wordmarkSvg() {
    std::string s = BRAINO_MARK_SVG;
    const size_t at = s.find("viewBox=\"");
    if (at != std::string::npos) {
        const size_t end = s.find('"', at + 9);
        if (end != std::string::npos) s.replace(at, end + 1 - at, "viewBox=\"20 324 345 109\"");
    }
    for (const char* attr : {"width=\"", "height=\""}) {
        const size_t a = s.find(attr);
        const size_t svgEnd = s.find('>');
        if (a != std::string::npos && a < svgEnd) {
            const size_t e = s.find('"', a + std::strlen(attr));
            if (e != std::string::npos) s.erase(a, e + 1 - a);
        }
    }
    return s;
}

/* The network phones reach the page on: the console's own, or the one it is
 * on. With neither there is no address, and the card says that rather than
 * offer a code no phone can open. */
void findNetwork() {
    if (starter.joinable()) starter.join();
    starterCancel = false;
    netReady = false;
    netAnnounced = false;
    const int port = listenPort;
    /* The hotspot takes seconds to come up; the screen must not wait for it. */
    starter = std::thread([port] {
        HostHotspot::Network n = HostHotspot::start(starterCancel);
        if (starterCancel) return;
        std::lock_guard<std::mutex> g(netLock);
        net = n;
        if (n.address.empty()) {
            url.clear();
            qr = HostQr::Code();
            qrPage = HostQr::Code();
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
    HostPhoneServer::addFile("/mark.svg", "image/svg+xml", wordmarkSvg());   // the header's wordmark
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
    party = false;
    std::printf("[phones] no phone for %u minutes: the page has stopped listening\n", IDLE_MS / 60000u);
    std::fflush(stdout);
    changed();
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
    const char* env = std::getenv("BRAINO_PHONES");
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
    if (setup.firstCard && !onDemand) joinCard.raise();
    HostParty::attach(&room, [](int seat, const std::string& json) {
        for (const Phone& ph : phones) {
            if (ph.seat == seat) HostPhoneServer::send(ph.conn, json);
        }
    });
    if (!onDemand && !listen()) on = false;
    std::printf("[phones] %s\n", !on ? "the page could not listen" : onDemand ? "the page listens once the phone button is pressed" : "the page listens from start-up");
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
    for (Phone& ph : phones) ph.paired = false;
    std::printf("[phones] a new pairing code: every phone has to type it\n");
    std::fflush(stdout);
    for (const Phone& ph : phones) sendYou(ph);
    sendState();
}

bool takeUse() {
    const bool u = used;
    used = false;
    return u;
}

void noteLocalInput() {
    if (joinCard.asked()) {
        joinCard.hide();
        changed();
    }
}

void tick(uint32_t now, TFT_eSPI* panel) {
    if (!on) return;
    watchScreen(panel);
    HostPhoneServer::Event e;
    while (HostPhoneServer::next(e)) handle(e, now);
    if (room.expire(now) > 0) sendState();
    lastNow = now;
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
    HostParty::tick(now);
    if (HostParty::takeTell()) sendState();
    if (!HostParty::up()) tickTyping(panel, now);
    if (party && !HostParty::up()) stepParty(now);
    /* The network phones use can change under them: the hotspot gives the
     * radio to the Wi-Fi screen, the console joins the owner's network, or
     * loses it. Look again, and put the card up with the new code. Only
     * where the network is this program's business (managesNetwork()):
     * elsewhere it is the computer's. A console with no address and none
     * to be had is not stale -- that would look again every few seconds. */
    if (listening && netReady && now - netCheckMs >= NET_CHECK_MS && HostHotspot::managesNetwork()) {
        netCheckMs = now;
        bool stale;
        {
            std::lock_guard<std::mutex> g(netLock);
            stale = net.own ? !HostHotspot::up() || HostHotspot::joinedElsewhere()
                            : HostHotspot::lanAddress() != net.address;
        }
        if (stale) {
            std::printf("[phones] the network changed: looking again\n");
            std::fflush(stdout);
            findNetwork();
            cardWhenFound = true;
        }
    }
    if (netReady && !netAnnounced) {   /* the card can be drawn now */
        netAnnounced = true;
        if (cardWhenFound) {
            cardWhenFound = false;
            joinCard.raise();
        }
        changed();
    }
    /* A card the console raised starts its time once it can be seen. */
    if (netReady && joinCard.drawable(now)) changed();
    if (listening && (!phones.empty() || joinCard.asked() || HostParty::up() || busyMs == 0)) busyMs = now;
    if (onDemand && listening && now - busyMs >= IDLE_MS) unlisten();
}

int stops(int16_t* x0, int16_t* y0, int16_t* x1, int16_t* y1, int max) {
    if (!on) return 0;
    if (HostParty::up()) return HostParty::stops(x0, y0, x1, y1, max);
    if (joinCardUp(lastNow) && netReady) {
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
        return was;
    }
    if (buttonHeld) return true;
    /* A party game owns the whole screen: every press is the stage's. */
    if (HostParty::up()) {
        buttonHeld = true;
        used = true;   // the firmware never sees this press, so say it was use
        HostParty::press(x, y, now);
        changed();
        return true;
    }
    /* A press while a card is up only puts the card away, what is under
     * it cannot be seen -- unless it is on Party games. */
    if (joinCardUp(now) && netReady) {
        if (cardParty && cardStopCount > 0 && x >= cardStops[0].x0 && x <= cardStops[0].x1 && y >= cardStops[0].y0 &&
            y <= cardStops[0].y1) {
            std::printf("[phones] party games from the join card\n");
            std::fflush(stdout);
            setParty(true);
            HostParty::open();
        }
        joinCard.hide();
        buttonHeld = true;
        changed();
        return true;
    }
    return false;
}

bool back() {
    if (HostParty::up()) {
        HostParty::back();
    } else if (joinCardUp(lastNow) && netReady) {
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
    if (!listening) {
        if (!listen()) std::printf("[phones] the page could not listen\n");
    } else if (netReady) {
        bool none = false;
        {
            std::lock_guard<std::mutex> g(netLock);
            none = net.address.empty();
        }
        if (none) findNetwork();   // none last time: there may be one now
    }
    std::fflush(stdout);
    busyMs = lastNow;
    joinCard.ask(lastNow);
    /* The press that asked is still down, and must not put it away again. */
    buttonHeld = true;
    changed();
}

bool padFinger(int16_t& x, int16_t& y) { return touching(x, y); }

bool tap(uint32_t now, int16_t& x, int16_t& y) {
    if (!touching(x, y)) {   // no finger on the phone's touch pad
        if (now >= tapUntilMs) return false;
        x = tapX;
        y = tapY;
        if (tapAnswer >= 0) {
            if (!answerMayLand(now)) return false;
            x = static_cast<int16_t>((grid[tapAnswer].x0 + grid[tapAnswer].x1) / 2);
            y = static_cast<int16_t>((grid[tapAnswer].y0 + grid[tapAnswer].y1) / 2);
        }
    }
    return mayPress(now, x, y);
}

}   // namespace HostPhones
