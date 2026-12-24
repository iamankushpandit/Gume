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
 * Where phones find the console: the network it is on, or, as a fallback,
 * a Wi-Fi network of its own.
 *
 * The owner's decision of 2026-12-22, which HotspotPolicy.h states and its
 * test holds: a console with HDMI whose platform can make an access point
 * makes one when no Wi-Fi network is saved, or when the saved one has not
 * been joined for a minute and a half, and gives it up once it joins one.
 * It is WPA2, with a name and a password drawn afresh at each start (never
 * from the MAC), shown on the join card with a code a phone camera reads.
 * DHCP for the phones, and every name resolving to the console, so each
 * phone's captive-portal check lands on the controller page. Nothing is
 * routed anywhere: the network has no way out. While it is up the Wi-Fi
 * station cannot run, so the station's on-demand jobs wait.
 *
 * Linux makes it with the image's /usr/bin/braino-hotspot, where the
 * console profile says `hotspot = yes`; Android asks for a local-only
 * hotspot. A console without HDMI, a PC, a device without the script:
 * phones use the network it is already on, and the address is that
 * network's.
 *
 * The password is never logged, written to the settings or kept past the
 * hotspot it belongs to. On Linux it reaches the script on its standard
 * input, never in its arguments, which any account can read.
 */

#include <atomic>
#include <cstdint>
#include <functional>
#include <string>

namespace HostHotspot {

struct Network {
    bool own = false;        // the console's own hotspot, not a network it is on
    bool portal = true;      // own, and every address leads to the page (false: a second code for it)
    std::string ssid;        // own only
    std::string password;    // own only
    std::string address;     // dotted IPv4 phones reach the console at; empty if none
};

/* Whether phones are offered here because the device has HDMI
 * (HostPhones::begin()). Without it no console makes a network of its own,
 * whatever its profile says; BRAINO_PHONES=1 in a PC test build offers phones and
 * still makes none. */
void offer(bool hdmi);

/* The console can make a network of its own: HDMI, and a platform that
 * can (HotspotPolicy::mayMakeOne()). */
bool available();

/* Which network phones use is this program's business: it can make one, or
 * it rests the station between its own jobs (wifi = on-demand) and so has to
 * keep it up for them. Elsewhere the network is the computer's. */
bool managesNetwork();

/* The network phones are to use, decided by HotspotPolicy: the one the
 * console is on, or the console's own -- made now, with a fresh name and
 * password, when the policy says so. With a saved network not yet joined
 * it waits up to HotspotPolicy::JOIN_GRACE_MS. Blocks; call it off the
 * frame loop. Returns an empty Network as soon as `cancelled` is set. */
Network start(const std::atomic<bool>& cancelled);
/* Phones are not being served any more: the console's own network goes, and
 * the next start() gives a saved network its whole grace again. Waits for
 * the script. */
void stop();
bool up();

/* The station has joined a network while the console's own was up (only
 * where the two can be up at once, Android): the own network is to go. */
bool joinedElsewhere();

/* How many phones have the page open, from HostPhones every frame. A join
 * the firmware makes by itself waits while there are any
 * (HotspotPolicy::joinTakesRadio()). */
void notePhones(unsigned count);
unsigned phonesOnPage();

/* What became of the console's own network when a join or a scan asked for
 * the radio. */
enum class Yield : uint8_t {
    NotUp,   // there was none
    Down,    // it has gone, and the radio is a station's again
    Kept,    // phones have the page open, and this may not take it from them
};

/* A join or a scan is taking the radio: the hotspot goes so the radio can be
 * a station. Phones come back through start(), on that network or on a new
 * hotspot. `why` is for the log. Waits for the script -- seconds, and longer
 * when one is just starting the hotspot -- so never on the frame loop.
 *
 * Whether it may is asked here, once that wait is over, and not only where
 * the join or the scan began: a hotspot that was still being started then was
 * none to ask about, and is one now. `evenWithPhones` is the owner's join;
 * anything else takes it only while no phone has the page open
 * (HotspotPolicy::joinTakesRadio()). */
Yield yieldRadio(const char* why, bool evenWithPhones);

/* The radio is the console's own network: up, being made just now, or left up
 * by a run of Braino that ended. A join asked for now has that to stop first,
 * and up() alone does not say so. */
bool holdsRadio();

/* Runs `work` if the radio is not the console's own network, with none being
 * made until it is done; false, and nothing run, if it is. For what is done to
 * the station's interface and would undo that network (HostWifiOs::forget()).
 * Waits for the script like yieldRadio(), so never on the frame loop. */
bool whileNotUp(const std::function<void()>& work);

/* The console's IPv4 address on the network it is on, or empty. */
std::string lanAddress();

}   // namespace HostHotspot
