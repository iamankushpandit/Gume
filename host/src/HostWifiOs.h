// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#pragma once

/* The host's real Wi-Fi radio, through the operating system that owns it.
 *
 * Linux keeps the radio: a network manager associates, a DHCP client gets the
 * address. So the firmware's WiFi calls are answered by asking that manager,
 * never by driving the interface underneath it. Two are understood --
 * NetworkManager through `nmcli` (desktop Linux) and wpa_supplicant through
 * `wpa_cli` (muOS and most handheld images) -- and the first one present wins.
 * With neither, or with no wireless interface at all (WSL, a wired desktop),
 * the radio is absent and the firmware sees WL_NO_SHIELD, exactly as a board
 * without Wi-Fi would.
 *
 * Link state (associated SSID, signal, address) is read straight from the
 * kernel rather than from either manager, so it is the same code whichever one
 * is in charge. A background thread refreshes it once a second; the firmware
 * polls status() every frame and must never wait on a subprocess to get it.
 *
 * Every subprocess is started with an argument vector and no shell, because an
 * SSID is text a stranger chose. */

#include <cstdint>
#include <string>

namespace HostWifiOs {

struct Link {
    bool radio = false;        // a wireless interface exists and a manager answers
    bool associated = false;
    bool hasAddress = false;   // an IPv4 address on the wireless interface
    std::string ssid;
    int rssi = 0;              // dBm
    int channel = 0;
    std::string bssid;
    uint32_t ip = 0;           // network byte order, as in_addr
    uint32_t netmask = 0;
    uint32_t gateway = 0;
    uint32_t dns = 0;
};

enum class JoinState : uint8_t { Idle, Joining, Failed, NoSuchNetwork };

struct ScanEntry {
    std::string ssid;
    int rssi = -100;
    bool secured = false;
    int channel = 0;
    std::string bssid;
};

/* Start the link poller. Cheap and idempotent; called on first use. */
void begin();

Link link();
JoinState joinState();
/* The SSID the firmware last asked to join, empty when it has not. */
std::string joinTarget();

/* Ask the manager to join `ssid`. Returns at once; the work runs on its own
 * thread and joinState()/link() report how it went. A join to the network
 * already up is a no-op rather than a reconnect. While the radio is the
 * console's own network, that thread takes the network down first, and
 * joinState() says Joining from the start; one the firmware makes by itself
 * waits while phones are on it (HotspotPolicy::turn()). */
void join(const std::string& ssid, const std::string& password);

/* A fresh scan, blocking -- the firmware's own scan blocks for ~4 s on a
 * board and shows a "Scanning..." screen first for that reason. While the
 * radio is the console's own network and phones are on it, the networks
 * read just before it went up (rememberNetworks()); with nobody on it the
 * network goes, and the radio scans. */
int scan(ScanEntry* out, int capacity);

/* Reads what is around into the list scan() gives while the console's own
 * network holds the radio. Asked for by HostHotspot, not by the owner, so
 * it does not count as the station being in use. The station has to be
 * awake for it (sleepRadio(false)). Blocks. */
void rememberNetworks();

/* The radio's own start-up is done (a manager found, or none). */
bool radioReady();

/* The radio is the console's own network for phones (the image's
 * braino-hotspot leaves /run/braino/hotspot while it is). */
bool hotspotUp();

/* Which manager is in charge, for System Info and the boot log. */
const char* backendName();

/* The panel is going to sleep (true) or waking (false); see HostSleep.h.
 * Asleep the interface is taken down and nothing is asked of the manager: the
 * once-a-second link poll stops and a join the firmware asks for is dropped,
 * since waking rejoins the network wpa_supplicant already holds. Waking
 * brings the interface up, rejoins with power saving off as at start, and
 * puts power saving back on once there is an address. Returns at once.
 * While the radio is the console's own network there is no interface to take
 * down or to bring up, and waking still ends the sleep: the station is awake
 * once the network goes, and a join is not dropped.
 * wpa_supplicant only: NetworkManager is a desktop's, and left alone. */
void sleepRadio(bool asleep);

/* The firmware is using the station: a join or a forget() in progress, or a
 * scan or join asked for within STATION_BUSY_MS. The console's hotspot waits
 * while it is (HostHotspot::start()), so it does not take the radio from the
 * Wi-Fi screen while the owner types a password. */
constexpr int64_t STATION_BUSY_MS = 120000;
bool stationBusy();

/* sleepRadio(true) leaves the station up while this is set: phones reach the
 * console over the network it is on, or the console's own network is just
 * being made (HostHotspot::start()). */
void keepStationUp(bool on);

/* The console leaves the network it is on, or is joining, and nothing of it
 * stays: what Wi-Fi's Forget, Settings' Reset device and a join the Wi-Fi
 * screen gave up on ask of the radio (WiFi.disconnect(false, true)).
 * wpa_supplicant outlives this program -- a reset starts the program again,
 * not the computer -- so it kept the network and its password, and the console
 * was back on it with nothing saved (issue 136). Its networks go, and the
 * address and the name servers the last one gave. link() says so at once; the
 * rest is a thread's, and a join, a scan or the console's own network asked
 * for behind it waits for that. While the radio is the console's own network
 * there is nothing to leave, and phones keep it.
 *
 * Only where the radio is Braino's alone, on a card image. A computer's Wi-Fi,
 * and a tablet's, is the system's: there a join under way is given up on, and
 * the network the system is on stays, one Braino had it join included. */
void forget();
/* Whether forget() takes the console off a network it is on: not where the
 * network is the operating system's. */
bool leavesWhenForgotten();

/* The next join() was asked for by somebody at the console, who has been told
 * of the phones on the console's own network if there are any (issue 413). It
 * alone takes the radio from them: every other join waits. */
void ownerSaysYes();
/* The next join() or forget() leaves the network phones are on, and gives them
 * this long first, to read what they were just sent. */
void tellFirst(uint32_t ms);
/* Waits until that is done, five seconds at the most: for the restart behind
 * Reset device, and never on the frame loop but there. */
void waitForgotten();

}   // namespace HostWifiOs
