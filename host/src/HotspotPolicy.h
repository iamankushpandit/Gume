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
 * When a console makes a Wi-Fi network of its own for phones, and when it
 * gives it up. Pure: no clock, no radio, no file. HostHotspot (one per
 * platform) asks it and does what it says; test/host/hotspot_policy_test.cpp
 * holds it to the owner's decision of 2026-12-22:
 *
 *   - the hotspot is a fallback. It starts when no Wi-Fi network is saved,
 *     or when the saved one has not been joined for JOIN_GRACE_MS, and it
 *     stops once the console is on Wi-Fi;
 *   - it is a WPA2 network with a name and a password drawn afresh at each
 *     start, shown on the join card with a code a phone camera reads, the
 *     code carrying both;
 *   - only a console with HDMI makes one (both Raspberry Pis, the RG40XX V,
 *     an Android device with an HDMI socket); any other never does.
 *
 * One radio is the station or the hotspot, never both, so one more answer
 * lives here: what a rest, a wake, a join or a scan of the station does
 * while the radio may be the hotspot's (turn(), which HostWifiOs asks).
 */

#include <cstddef>
#include <cstdint>
#include <string>

namespace HotspotPolicy {

/* "A minute or two": how long a saved network may go unjoined before the
 * console makes its own. Long enough for a start-up join (association,
 * DHCP) on a slow router; short enough that a room is not kept waiting. */
constexpr uint32_t JOIN_GRACE_MS = 90000;

/* The Wi-Fi screen is in use for this long after it last scanned: typing a
 * long password takes a while. A join in it holds the station
 * (HostWifiOs::stationBusy()); it takes no radio from phones by itself. */
constexpr uint32_t OWNER_WINDOW_MS = 600000;

struct Inputs {
    bool hdmi = false;         // phones are offered because of an HDMI socket (HostHotspot::offer())
    bool canMake = false;      // the platform can make one: the image's script, or Android 8
    bool saved = false;        // a Wi-Fi network is saved in Settings
    bool joined = false;       // the station is on a network, with an address
    bool stationBusy = false;  // the Wi-Fi screen is scanning or joining
    bool hotspotUp = false;
};

enum class Choice : uint8_t {
    Wait,      // not yet: ask again shortly
    Lan,       // phones use the network the console is on; no hotspot
    Hotspot,   // make the console's own network (or keep it)
};

/* The owner's condition, in one place: HDMI, and a platform that can. It is
 * HostHotspot::available() and the first thing decide() asks, so the test
 * of the one is the test of the other. */
constexpr bool mayMakeOne(bool hdmi, bool canMake) { return hdmi && canMake; }

/* `unjoinedMs` is how long the station has gone without a network, from
 * Unjoined below. */
constexpr Choice decide(const Inputs& in, uint32_t unjoinedMs) {
    if (!mayMakeOne(in.hdmi, in.canMake)) return Choice::Lan;
    if (in.joined) return Choice::Lan;            // and the hotspot stops
    if (in.hotspotUp) return Choice::Hotspot;
    if (in.stationBusy) return Choice::Wait;      // the Wi-Fi screen has the radio
    if (!in.saved) return Choice::Hotspot;        // nothing to wait for
    return unjoinedMs >= JOIN_GRACE_MS ? Choice::Hotspot : Choice::Wait;
}

/* How long the station has been without a network. Started the first time
 * it is seen without one and cleared the moment it has one, so a network
 * that drops later gets the whole grace again. The station being busy does
 * not stop it: the Wi-Fi screen holding the radio delays the hotspot, it
 * does not buy the saved network more time. */
struct Unjoined {
    bool counting = false;
    uint32_t since = 0;

    uint32_t update(uint32_t now, bool joined) {
        if (joined) {
            counting = false;
            return 0;
        }
        if (!counting) {
            counting = true;
            since = now;
        }
        return now - since;
    }

    /* Phones are not being served any more, so nobody is waiting for a
     * network. The next time somebody is, the saved one gets its whole
     * grace again: the time in between was never a wait for it. */
    void reset() { counting = false; }
};

/* Whether the network phones meet the console on has gone, where the console
 * is a station on it. Its address says nothing: a router that is switched off
 * leaves the station with the one it was given for as long as the lease runs,
 * which is hours, and phones were sent there all that time (issue 82). So the
 * station itself is looked at every few seconds while phones are served, and
 * its network has gone once it has been seen on one and then not for
 * LOST_AFTER looks running: one or two are a change of access point, or a
 * router's own moment. Where no station was ever seen on a network -- a
 * console on a cable -- nothing is ever said to be lost. */
struct StationWatch {
    static constexpr int LOST_AFTER = 3;
    bool seen = false;
    int missed = 0;

    /* One look: whether the network has gone. `joined`, the station is on a
     * network, with an address. */
    bool lost(bool joined) {
        if (joined) {
            seen = true;
            missed = 0;
        } else if (seen && missed < LOST_AFTER) {
            ++missed;
        }
        return missed >= LOST_AFTER;
    }

    /* Another network is being looked for: nothing has been seen of it. */
    void reset() {
        seen = false;
        missed = 0;
    }
};

/* A join asked for while the hotspot is up. The one somebody at the console
 * said yes to (HostWifiOs::ownerSaysYes()) always takes the radio: it is the
 * way to put the console on a network, and the Wi-Fi screen has asked first
 * if there are phones (issue 413). Any other takes it only while no phone
 * has the page open; with phones playing it waits, and the console keeps
 * the network they are on. */
constexpr bool joinTakesRadio(bool ownerAsked, unsigned phonesOnPage) {
    return ownerAsked || phonesOnPage == 0;
}

/* What is asked of the station. */
enum class Ask : uint8_t {
    Rest,   // the firmware has no work for it, or the panel is going to sleep
    Wake,   // it has work again, or the panel is waking
    Join,   // join a network
    Scan,   // list what is around, for the Wi-Fi screen
};

/* What the one radio is doing as it is asked. */
struct Radio {
    bool asleep = false;       // the station was put to rest and not woken since
    bool ownUp = false;        // the radio is the console's own network
    bool keptUp = false;       // no rest: phones are on the station, or its scan
                               // comes just before the console's own network
    bool ownerAsked = false;   // somebody said yes to this very join
    unsigned phonesOnPage = 0;
};

/* What is done about it. */
struct Turn {
    bool go = false;        // a join or a scan: now, with the station's radio
    bool ownGoes = false;   // and the console's own network is taken down for it
    bool asleep = false;    // whether the station is asleep from here on
};

/* Who has the radio after each ask.
 *
 * While the console's own network has it there is no station to put down or
 * to bring up, and none is asleep, whatever was asked before the network went
 * up. That is the rule the owner's join depends on: a join asked of a
 * station that is asleep is dropped, because waking it rejoins, and a wake
 * asked for while the network was up used to be answered with nothing -- so
 * a station put to rest first stayed "asleep" for good, and every join after
 * it was dropped without a word (issue 73). */
constexpr Turn turn(Ask ask, const Radio& r) {
    if (r.ownUp) {
        /* A scan leaves the phones their network and is given the list read
         * just before it went up; with nobody on it the radio is the
         * owner's to look with. */
        const bool taken = (ask == Ask::Join && joinTakesRadio(r.ownerAsked, r.phonesOnPage)) ||
                           (ask == Ask::Scan && r.phonesOnPage == 0);
        return Turn{taken, taken, false};
    }
    switch (ask) {
        case Ask::Rest: return Turn{false, false, r.asleep || !r.keptUp};
        case Ask::Wake: return Turn{false, false, false};
        case Ask::Join: return Turn{!r.asleep, false, r.asleep};
        case Ask::Scan: break;
    }
    return Turn{true, false, false};   // a scan needs the station awake
}

/* Letters and digits nobody misreads off a television: no 0/o, 1/l/i. */
constexpr char ALPHABET[] = "abcdefghjkmnpqrstuvwxyz23456789";
constexpr unsigned ALPHABET_SIZE = sizeof ALPHABET - 1;   // 31

/* How many random bytes credentials() may need. Rejection sampling throws
 * away a byte at or above the largest multiple of 31 (248) so that every
 * letter is equally likely; 64 bytes is the 16 letters wanted with room for
 * a run of rejects far past any that happens (8 in 256 per byte). */
constexpr size_t RANDOM_BYTES = 64;

/* The network's name and password, from fresh random bytes. "Braino-" and
 * four letters, so a room with two consoles can tell them apart; the
 * password three groups of four, 31^12 (about 2^59) to guess. WPA2 asks
 * for 8 to 63 characters; this is 14. False when the bytes ran out, which
 * a working random source never makes happen. */
inline bool credentials(const uint8_t* raw, size_t n, std::string& ssid, std::string& password) {
    size_t at = 0;
    auto next = [&](char& c) {
        while (at < n) {
            const uint8_t b = raw[at++];
            if (b >= 248) continue;
            c = ALPHABET[b % ALPHABET_SIZE];
            return true;
        }
        return false;
    };
    std::string s = "Braino-", p;
    for (int i = 0; i < 4; ++i) {
        char c = 0;
        if (!next(c)) return false;
        s += c;
    }
    for (int i = 0; i < 12; ++i) {
        char c = 0;
        if (!next(c)) return false;
        if (i == 4 || i == 8) p += '-';
        p += c;
    }
    ssid = s;
    password = p;
    return true;
}

/* What the join card's code says: the Wi-Fi QR format every phone camera
 * reads (WIFI:T:WPA;S:<name>;P:<password>;;), so one scan joins the
 * network. Characters the format reserves are escaped with a backslash. */
inline std::string wifiQrText(const std::string& ssid, const std::string& password) {
    auto escaped = [](const std::string& in) {
        std::string out;
        for (char c : in) {
            if (c == '\\' || c == ';' || c == ',' || c == ':' || c == '"') out += '\\';
            out += c;
        }
        return out;
    };
    return "WIFI:T:WPA;S:" + escaped(ssid) + ";P:" + escaped(password) + ";;";
}

}   // namespace HotspotPolicy
