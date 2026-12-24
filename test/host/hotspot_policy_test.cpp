// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

/* When the console makes a Wi-Fi network of its own for phones, when it gives
 * it up, how it sees that the network it was on has gone, and who has the
 * one radio meanwhile: host/src/HotspotPolicy.h, against the owner's decision
 * of 2026-12-22 (a fallback; WPA2 with a fresh password at each start; HDMI
 * consoles only), issue 73 (a join dropped for good) and issue 82 (a lost
 * network never noticed). own_network_join_test.cpp runs the same sequences
 * through the files that do it.
 *
 *   g++ -std=c++17 -O2 -Wall -Wextra -Werror -Ihost/src test/host/hotspot_policy_test.cpp -o hotspot_policy_test && ./hotspot_policy_test
 */

#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <set>
#include <string>

#include "HotspotPolicy.h"

#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAILED line %d: %s\n", __LINE__, #cond);       \
            std::exit(1);                                               \
        }                                                               \
    } while (0)

using namespace HotspotPolicy;

namespace {

Inputs base() {
    Inputs in;
    in.hdmi = true;
    in.canMake = true;
    return in;
}

/* A small, repeatable byte source for the credentials. */
struct Bytes {
    uint32_t state;
    uint8_t next() {
        state = state * 1664525u + 1013904223u;
        return static_cast<uint8_t>(state >> 24);
    }
};

/* The console runs the policy every half second for `ms`, as HostHotspot's
 * loop does, and says what it chose last. */
Choice run(Inputs in, uint32_t ms, Unjoined& clock, uint32_t& now) {
    Choice c = Choice::Wait;
    for (uint32_t t = 0; t <= ms; t += 500) {
        c = decide(in, clock.update(now, in.joined));
        now += 500;
        if (c != Choice::Wait) break;
    }
    return c;
}

/* The one radio over a sequence of things asked of it: each answer of turn()
 * is the state the next one is asked in, as HostWifiOs keeps it. */
struct OneRadio {
    Radio r;
    int taken = 0;   // times the console's own network was taken down

    Turn ask(Ask what) {
        const Turn t = turn(what, r);
        r.asleep = t.asleep;
        if (t.ownGoes) {
            CHECK(r.ownUp);
            r.ownUp = false;
            ++taken;
        }
        return t;
    }
    // The console's own network goes up, whatever the station was told before.
    void ownNetwork(unsigned phones) {
        r.ownUp = true;
        r.phonesOnPage = phones;
    }
};

}   // namespace

int main() {
    // HDMI, and a platform that can make one: either missing and the console
    // never makes a network, whatever else is so.
    for (int bits = 0; bits < 64; ++bits) {
        Inputs in;
        in.hdmi = bits & 1;
        in.canMake = bits & 2;
        in.saved = bits & 4;
        in.joined = bits & 8;
        in.stationBusy = bits & 16;
        in.hotspotUp = bits & 32;
        CHECK(mayMakeOne(in.hdmi, in.canMake) == (in.hdmi && in.canMake));
        if (in.hdmi && in.canMake) continue;
        CHECK(decide(in, 0) == Choice::Lan);
        CHECK(decide(in, JOIN_GRACE_MS) == Choice::Lan);
        CHECK(decide(in, 3600000) == Choice::Lan);
    }
    CHECK(!mayMakeOne(false, true));   // no HDMI: a tablet, a PC, most handhelds
    CHECK(!mayMakeOne(true, false));   // HDMI, and no script or too old an Android
    CHECK(mayMakeOne(true, true));

    // No network saved: the hotspot at once.
    {
        Inputs in = base();
        CHECK(decide(in, 0) == Choice::Hotspot);
    }

    // A saved network: wait out the grace, then the hotspot.
    {
        Inputs in = base();
        in.saved = true;
        CHECK(decide(in, 0) == Choice::Wait);
        CHECK(decide(in, JOIN_GRACE_MS - 1) == Choice::Wait);
        CHECK(decide(in, JOIN_GRACE_MS) == Choice::Hotspot);
        // "A minute or two".
        CHECK(JOIN_GRACE_MS >= 60000 && JOIN_GRACE_MS <= 120000);

        Unjoined clock;
        uint32_t now = 5000;
        CHECK(run(in, JOIN_GRACE_MS + 1000, clock, now) == Choice::Hotspot);
        CHECK(now - 5000 >= JOIN_GRACE_MS);
        CHECK(now - 5000 <= JOIN_GRACE_MS + 1000);
    }

    // Joined: no hotspot, and a hotspot that is up stops.
    {
        Inputs in = base();
        in.joined = true;
        CHECK(decide(in, 0) == Choice::Lan);
        in.saved = true;
        in.hotspotUp = true;
        CHECK(decide(in, JOIN_GRACE_MS * 10) == Choice::Lan);
    }

    // A hotspot that is up stays up while nothing is joined, busy or not.
    {
        Inputs in = base();
        in.hotspotUp = true;
        in.saved = true;
        CHECK(decide(in, 0) == Choice::Hotspot);
        in.stationBusy = true;
        CHECK(decide(in, 0) == Choice::Hotspot);
    }

    // The Wi-Fi screen holding the radio holds the hotspot back, with or
    // without a saved network, however long it has been.
    {
        Inputs in = base();
        in.stationBusy = true;
        CHECK(decide(in, 0) == Choice::Wait);
        in.saved = true;
        CHECK(decide(in, JOIN_GRACE_MS * 3) == Choice::Wait);
    }

    // The clock: joined clears it; a network lost later gets the whole grace.
    {
        Unjoined clock;
        CHECK(clock.update(1000, false) == 0);
        CHECK(clock.update(31000, false) == 30000);
        CHECK(clock.update(32000, true) == 0);
        CHECK(clock.update(500000, false) == 0);
        CHECK(clock.update(500000 + JOIN_GRACE_MS, false) == JOIN_GRACE_MS);
        // Across the 32-bit wrap of a millisecond clock.
        Unjoined w;
        CHECK(w.update(0xFFFFF000u, false) == 0);
        CHECK(w.update(0x00001000u, false) == 0x2000u);
    }

    // Phones stop being served and are served again later: a saved network
    // gets its whole grace, because nobody was waiting for it in between.
    {
        Inputs in = base();
        in.saved = true;
        Unjoined clock;
        CHECK(decide(in, clock.update(1000, false)) == Choice::Wait);
        clock.reset();
        CHECK(decide(in, clock.update(1000 + 600000, false)) == Choice::Wait);
        CHECK(decide(in, clock.update(1000 + 600000 + JOIN_GRACE_MS - 1, false)) == Choice::Wait);
        CHECK(decide(in, clock.update(1000 + 600000 + JOIN_GRACE_MS, false)) == Choice::Hotspot);
    }

    // Issue 82. The router is switched off while phones are served: the
    // station keeps its address, so only the station can say. Not at the first
    // look that misses it, nor when it is back by the third.
    {
        StationWatch w;
        CHECK(!w.lost(true));
        CHECK(!w.lost(false));
        CHECK(!w.lost(false));
        CHECK(!w.lost(true));               // it was only changing access point
        CHECK(!w.lost(false));
        CHECK(!w.lost(false));
        CHECK(w.lost(false));               // three running: gone
        CHECK(w.lost(false));               // and it stays gone until it is back
        CHECK(!w.lost(true));
        CHECK(!w.lost(false) && !w.lost(false) && w.lost(false));
        w.reset();                          // another network is looked for
        for (int i = 0; i < 100; ++i) CHECK(!w.lost(false));
        CHECK(!w.lost(true));
        CHECK(!w.lost(false) && !w.lost(false) && w.lost(false));
        // No station was ever on a network: a console on a cable loses nothing.
        StationWatch cable;
        for (int i = 0; i < 100; ++i) CHECK(!cable.lost(false));
    }

    // Lost, looked for again, and nothing comes: the console's own network,
    // the grace after the loss was seen.
    {
        Inputs in = base();
        in.saved = true;
        StationWatch w;
        Unjoined clock;
        uint32_t now = 0;
        CHECK(!w.lost(true));
        clock.update(now, true);
        while (!w.lost(false)) now += 3000;
        CHECK(now <= 15000);
        w.reset();
        const uint32_t lostAt = now;
        CHECK(run(in, JOIN_GRACE_MS * 2, clock, now) == Choice::Hotspot);
        CHECK(now - lostAt <= JOIN_GRACE_MS + 1000);
    }

    // Busy does not reset the clock: once the Wi-Fi screen lets go after
    // the grace has run out, the hotspot comes straight away.
    {
        Inputs in = base();
        in.saved = true;
        Unjoined clock;
        uint32_t now = 0;
        in.stationBusy = true;
        CHECK(run(in, JOIN_GRACE_MS * 2, clock, now) == Choice::Wait);
        in.stationBusy = false;
        CHECK(decide(in, clock.update(now, false)) == Choice::Hotspot);
    }

    // A join asked for while the hotspot is up.
    CHECK(joinTakesRadio(true, 0));
    CHECK(joinTakesRadio(true, 5));       // the owner's always does
    CHECK(joinTakesRadio(false, 0));      // a retry, with nobody on the page
    CHECK(!joinTakesRadio(false, 1));     // a retry waits while phones play
    CHECK(OWNER_WINDOW_MS >= 120000);

    // Issue 73. No network saved: the owner scans and leaves, the firmware
    // rests the station, the console's own network goes up, and the owner
    // comes back to join. Every join after the rest used to be dropped.
    for (unsigned phones = 0; phones < 3; ++phones) {
        OneRadio c;
        c.r.ownerAsked = true;
        CHECK(c.ask(Ask::Scan).go);
        CHECK(!c.ask(Ask::Rest).go);
        CHECK(c.r.asleep);
        c.ownNetwork(phones);
        CHECK(!c.ask(Ask::Wake).ownGoes);   // the Wi-Fi screen opening takes nothing
        CHECK(!c.r.asleep);
        CHECK(c.r.ownUp);
        const Turn list = c.ask(Ask::Scan);
        CHECK(list.go == (phones == 0));    // with phones on it, the list read before
        CHECK(c.r.ownUp == (phones > 0));
        CHECK(c.ask(Ask::Join).go);
        CHECK(!c.r.ownUp && !c.r.asleep && c.taken == 1);
    }

    // The same with no wake in between, and with the scan or the join first:
    // under the console's own network nothing is asleep.
    for (const Ask first : {Ask::Join, Ask::Scan}) {
        OneRadio c;
        c.ask(Ask::Rest);
        CHECK(c.r.asleep);
        c.ownNetwork(0);
        const Turn t = c.ask(first);
        CHECK(t.go && t.ownGoes && !t.asleep);
        CHECK(c.ask(Ask::Join).go);
        CHECK(c.taken == 1);
    }

    // A network saved: the firmware rests the station between its retries,
    // and the retry after the console's own network went up is made -- unless
    // phones are playing on it, and then the next one is.
    {
        OneRadio c;
        c.ask(Ask::Rest);
        c.ownNetwork(3);
        c.ask(Ask::Wake);
        Turn retry = c.ask(Ask::Join);
        CHECK(!retry.go && !retry.ownGoes && !retry.asleep && c.r.ownUp);
        c.ask(Ask::Rest);                    // the retry is over, and there is nothing to rest
        CHECK(!c.r.asleep && c.r.ownUp);
        c.r.phonesOnPage = 0;
        c.ask(Ask::Wake);
        retry = c.ask(Ask::Join);
        CHECK(retry.go && retry.ownGoes && !c.r.ownUp);
    }

    // A rest asked for while the console's own network is being made does not
    // put the interface down under it.
    {
        OneRadio c;
        c.r.keptUp = true;
        c.ask(Ask::Rest);
        CHECK(!c.r.asleep);
        c.ownNetwork(0);
        c.r.keptUp = false;
        c.ask(Ask::Rest);
        CHECK(!c.r.asleep && c.r.ownUp && c.taken == 0);
    }

    // No network of its own: a rest rests, a join waits for the wake that
    // rejoins, a wake wakes, and a scan wakes a station that is asleep.
    {
        OneRadio c;
        c.ask(Ask::Rest);
        const Turn dropped = c.ask(Ask::Join);
        CHECK(!dropped.go && dropped.asleep);
        CHECK(!c.ask(Ask::Wake).asleep);
        CHECK(c.ask(Ask::Join).go);
        c.ask(Ask::Rest);
        const Turn list = c.ask(Ask::Scan);
        CHECK(list.go && !list.asleep);
        CHECK(c.ask(Ask::Join).go);
        CHECK(c.taken == 0);
    }

    // And whatever the radio is doing: only a join or a scan takes the
    // console's own network, nothing is asleep under it, what is done is done
    // awake, and a wake followed by the owner's join always joins.
    for (int bits = 0; bits < 32; ++bits) {
        Radio r;
        r.asleep = bits & 1;
        r.ownUp = bits & 2;
        r.keptUp = bits & 4;
        r.ownerAsked = bits & 8;
        r.phonesOnPage = (bits & 16) ? 2 : 0;
        for (const Ask what : {Ask::Rest, Ask::Wake, Ask::Join, Ask::Scan}) {
            const Turn t = turn(what, r);
            CHECK(!t.ownGoes || (r.ownUp && t.go));
            CHECK(!t.go || what == Ask::Join || what == Ask::Scan);
            CHECK(!t.go || !t.asleep);
            CHECK(!r.ownUp || !t.asleep);
            CHECK(!(what == Ask::Wake && t.asleep));
        }
        OneRadio c;
        c.r = r;
        c.ask(Ask::Wake);
        c.r.ownerAsked = true;
        CHECK(c.ask(Ask::Join).go && !c.r.ownUp);
    }

    // Credentials: WPA2's 8..63, the alphabet only, fresh each time.
    {
        const std::string alphabet = ALPHABET;
        std::set<std::string> passwords, names;
        Bytes src{12345};
        for (int i = 0; i < 2000; ++i) {
            uint8_t raw[RANDOM_BYTES];
            for (uint8_t& b : raw) b = src.next();
            std::string ssid, pw;
            CHECK(credentials(raw, sizeof raw, ssid, pw));
            CHECK(ssid.size() == 11 && ssid.rfind("Braino-", 0) == 0);
            CHECK(pw.size() == 14 && pw.size() >= 8 && pw.size() <= 63);
            CHECK(pw[4] == '-' && pw[9] == '-');
            for (size_t k = 0; k < pw.size(); ++k) {
                if (k == 4 || k == 9) continue;
                CHECK(alphabet.find(pw[k]) != std::string::npos);
            }
            for (size_t k = 7; k < ssid.size(); ++k) CHECK(alphabet.find(ssid[k]) != std::string::npos);
            passwords.insert(pw);
            names.insert(ssid);
        }
        CHECK(passwords.size() == 2000);   // 31^12: a repeat in 2000 would be a fault
        CHECK(names.size() > 1500);        // 31^4 names: a few repeats are fine

        // Every letter equally likely: a byte at or past 248 is thrown away.
        uint8_t skewed[RANDOM_BYTES];
        for (size_t k = 0; k < RANDOM_BYTES; ++k) skewed[k] = static_cast<uint8_t>(k < 10 ? 250 : k);
        std::string ssid, pw;
        CHECK(credentials(skewed, sizeof skewed, ssid, pw));
        CHECK(ssid == std::string("Braino-") + ALPHABET[10 % 31] + ALPHABET[11 % 31] + ALPHABET[12 % 31] + ALPHABET[13 % 31]);

        // Run out of bytes: no credentials, nothing half-made.
        uint8_t rejects[RANDOM_BYTES];
        for (uint8_t& b : rejects) b = 255;
        std::string s2 = "unchanged", p2 = "unchanged";
        CHECK(!credentials(rejects, sizeof rejects, s2, p2));
        CHECK(s2 == "unchanged" && p2 == "unchanged");
    }

    // The code a phone camera reads carries both, escaped.
    CHECK(wifiQrText("Braino-ab3k", "abcd-efgh-jkmn") == "WIFI:T:WPA;S:Braino-ab3k;P:abcd-efgh-jkmn;;");
    CHECK(wifiQrText("a;b", "c:d\\e,f\"") == "WIFI:T:WPA;S:a\\;b;P:c\\:d\\\\e\\,f\\\";;");

    std::printf("hotspot_policy_test: all passed\n");
    return 0;
}
