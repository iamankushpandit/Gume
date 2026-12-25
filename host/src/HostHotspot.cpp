// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

/* See HostHotspot.h. When to make the console's own network is
 * HotspotPolicy's; this file only asks it and does what it says. */
#include "HostHotspot.h"

#include "HostConsole.h"
#include "HostSavedWifi.h"
#include "HostWifiOs.h"
#include "HotspotPolicy.h"

#include <arpa/inet.h>
#include <ifaddrs.h>
#include <net/if.h>
#include <sys/wait.h>
#include <unistd.h>

#include <atomic>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <mutex>
#include <thread>

namespace HostHotspot {
namespace {

constexpr const char* SCRIPT = "/usr/bin/braino-hotspot";
constexpr const char* OWN_ADDRESS = "192.168.4.1";   // the script's; see braino-hotspot
std::atomic<bool> isUp{false};
/* The script is making the network: not up yet, and the radio already its. */
std::atomic<bool> making{false};
std::atomic<bool> hdmiOffered{false};
std::atomic<unsigned> phones{0};
/* start() and stop() run the script one at a time: the phones' starter
 * thread and the Wi-Fi screen's join can ask at once. */
std::mutex scriptLock;
/* The network that is up, while it is: start() hands it back if asked
 * again. Cleared the moment it goes, so a password outlives its network
 * nowhere in this program. Under scriptLock. */
Network ownNet;
/* How long the station has been without a network while phones wait for one,
 * across start() calls: a retry that took the radio and failed does not buy
 * the saved network a second grace. stop() ends the wait, and the next one
 * starts from nothing. Under scriptLock. */
HotspotPolicy::Unjoined unjoined;

/* The image's script. In a test build only (-DBRAINO_TEST_HOOKS=ON),
 * BRAINO_HOTSPOT_SCRIPT names another, so the PC build can be shown the whole
 * flow with a script that only pretends (host/CLAUDE.md, "Phones",
 * tools/gen_tv_screens.py). The script runs as root and is handed the
 * network's password, so no other build lets the environment choose it
 * (issue 57). */
const char* script() {
#if GUME_HOST_TEST_HOOKS
    const char* forced = std::getenv("BRAINO_HOTSPOT_SCRIPT");
    if (forced && *forced) return forced;
#endif
    return SCRIPT;
}

/* The platform's half of HotspotPolicy::mayMakeOne(): the console's profile
 * says its radio can be an access point, and the image has the script. */
bool canMake() { return HostConsole::detect().hotspot && ::access(script(), X_OK) == 0; }

uint32_t nowMs() {
    return static_cast<uint32_t>(std::chrono::duration_cast<std::chrono::milliseconds>(
                                     std::chrono::steady_clock::now().time_since_epoch())
                                     .count());
}

/* A fresh name and password, from the kernel's random source; false when
 * it cannot be read, and then there is no hotspot rather than a guessable
 * one. */
bool drawCredentials(std::string& ssid, std::string& password) {
    uint8_t raw[HotspotPolicy::RANDOM_BYTES] = {};
    bool read = false;
    if (FILE* f = std::fopen("/dev/urandom", "rb")) {
        read = std::fread(raw, 1, sizeof raw, f) == sizeof raw;
        std::fclose(f);
    }
    const bool ok = read && HotspotPolicy::credentials(raw, sizeof raw, ssid, password);
    std::memset(raw, 0, sizeof raw);
    return ok;
}

/* `script stop`, or `script start <name>` with the password written to its
 * standard input: arguments are readable by every account on the machine,
 * a pipe is not. */
int runScript(const char* verb, const std::string* ssid, const std::string* password) {
    int pipeFds[2] = {-1, -1};
    if (password && ::pipe(pipeFds) != 0) return -1;
    const char* path = script();
    const pid_t pid = ::fork();
    if (pid == 0) {
        if (password) {
            ::dup2(pipeFds[0], STDIN_FILENO);
            ::close(pipeFds[0]);
            ::close(pipeFds[1]);
            ::execl(path, path, verb, ssid->c_str(), static_cast<char*>(nullptr));
        } else {
            ::execl(path, path, verb, static_cast<char*>(nullptr));
        }
        ::_exit(127);
    }
    if (password) {
        ::close(pipeFds[0]);
        if (pid > 0) {
            const std::string line = *password + "\n";
            size_t done = 0;
            while (done < line.size()) {
                const ssize_t n = ::write(pipeFds[1], line.data() + done, line.size() - done);
                if (n <= 0) break;
                done += static_cast<size_t>(n);
            }
        }
        ::close(pipeFds[1]);
    }
    if (pid < 0) return -1;
    int status = 0;
    ::waitpid(pid, &status, 0);
    return WIFEXITED(status) ? WEXITSTATUS(status) : -1;
}

/* Joined, as the firmware's status() counts it: associated, with an
 * address. The hotspot's own address is on the same interface, so while it
 * is up nothing counts. */
bool stationJoined() {
    if (HostWifiOs::hotspotUp()) return false;
    const HostWifiOs::Link l = HostWifiOs::link();
    return l.associated && l.hasAddress;
}

/* The network is up. One that a run of Braino left up when it ended counts:
 * its mark says the radio is not a station's, so a network joined under it
 * would never be seen as joined, and start() would leave it again. */
bool anyUp() { return isUp || HostWifiOs::hotspotUp(); }

/* It goes, if there is one; under scriptLock. */
void takeDown(const char* why) {
    if (!anyUp()) return;
    runScript("stop", nullptr, nullptr);
    isUp = false;
    ownNet = Network();
    std::printf("[hotspot] down: %s\n", why);
    std::fflush(stdout);
}

/* Keeps the station awake for as long as it lives. */
struct StationUp {
    StationUp() { HostWifiOs::keepStationUp(true); }
    ~StationUp() { HostWifiOs::keepStationUp(false); }
    StationUp(const StationUp&) = delete;
    StationUp& operator=(const StationUp&) = delete;
};

/* The network is being made for as long as it lives. It outlives the moment
 * isUp is set, so holdsRadio() never says no in between. */
struct Making {
    Making() { making = true; }
    ~Making() { making = false; }
    Making(const Making&) = delete;
    Making& operator=(const Making&) = delete;
};

Network onLan(const char* how) {
    Network n;
    n.address = lanAddress();
    std::printf("[hotspot] %s, at %s\n", how, n.address.empty() ? "(no address)" : n.address.c_str());
    std::fflush(stdout);
    return n;
}

}   // namespace

void offer(bool hdmi) { hdmiOffered = hdmi; }

bool available() { return HotspotPolicy::mayMakeOne(hdmiOffered, canMake()); }

bool managesNetwork() {
    return available() || HostConsole::detect().wifi == HostConsole::Wifi::OnDemand;
}

std::string lanAddress() {
    ifaddrs* list = nullptr;
    if (::getifaddrs(&list) != 0) return std::string();
    std::string best;
    for (ifaddrs* i = list; i; i = i->ifa_next) {
        if (!i->ifa_addr || i->ifa_addr->sa_family != AF_INET) continue;
        if (!(i->ifa_flags & IFF_UP) || (i->ifa_flags & IFF_LOOPBACK)) continue;
        char text[INET_ADDRSTRLEN] = {};
        const auto* a = reinterpret_cast<const sockaddr_in*>(i->ifa_addr);
        ::inet_ntop(AF_INET, &a->sin_addr, text, sizeof text);
        /* A container's or a VM's bridge is not where phones are; prefer a
         * wireless interface, then anything that is not a bridge. */
        const bool wireless = std::strncmp(i->ifa_name, "wl", 2) == 0;
        const bool bridge = std::strncmp(i->ifa_name, "docker", 6) == 0 || std::strncmp(i->ifa_name, "br-", 3) == 0 ||
                            std::strncmp(i->ifa_name, "virbr", 5) == 0;
        if (wireless || (best.empty() && !bridge)) best = text;
        if (wireless) break;
    }
    ::freeifaddrs(list);
    return best;
}

namespace {

using Clock = std::chrono::steady_clock;

/* A console that rests its station between its own jobs and makes no
 * network of its own: phones meet it on the network it has joined, so the
 * station is woken for them and kept up. With no network joined there is no
 * address, and the card says to join one. */
Network onDemandLan(const std::atomic<bool>& cancelled) {
    const Clock::time_point t0 = Clock::now();
    auto waited = [&t0](int s) { return Clock::now() - t0 >= std::chrono::seconds(s); };
    /* The firmware joins its saved network a few seconds in, and while the
     * Wi-Fi screen scans and joins it holds the station. */
    while (!cancelled && !waited(10) && HostWifiOs::joinTarget().empty() && !HostWifiOs::stationBusy()) {
        std::this_thread::sleep_for(std::chrono::milliseconds(500));
    }
    while (!cancelled && !waited(180) && HostWifiOs::stationBusy() && !HostWifiOs::link().hasAddress) {
        std::this_thread::sleep_for(std::chrono::milliseconds(500));
    }
    if (!cancelled && !HostWifiOs::link().hasAddress && !HostWifiOs::joinTarget().empty()) {
        HostWifiOs::keepStationUp(true);
        HostWifiOs::sleepRadio(false);
        const Clock::time_point t1 = Clock::now();
        while (!cancelled && Clock::now() - t1 < std::chrono::seconds(30) && !HostWifiOs::link().hasAddress) {
            std::this_thread::sleep_for(std::chrono::milliseconds(500));
        }
    }
    HostWifiOs::keepStationUp(HostWifiOs::link().hasAddress);
    return onLan("none: phones use the network the console is on");
}

}   // namespace

Network start(const std::atomic<bool>& cancelled) {
    if (!available()) {
        if (managesNetwork()) return onDemandLan(cancelled);
        return onLan("none: phones use this network");
    }
    bool woke = false;
    bool saidWaiting = false;
    for (;;) {
        if (cancelled) return Network();
        /* The radio's own code first: its start-up brings wpa_supplicant
         * up, and a hotspot made under it would be torn down again. */
        if (!HostWifiOs::radioReady()) {
            std::this_thread::sleep_for(std::chrono::milliseconds(500));
            continue;
        }
        HotspotPolicy::Inputs in;
        in.hdmi = hdmiOffered;
        in.canMake = canMake();
        in.saved = HostSavedWifi::any();
        in.joined = stationJoined();
        in.stationBusy = HostWifiOs::stationBusy();
        in.hotspotUp = isUp;
        uint32_t unjoinedMs = 0;
        {
            std::lock_guard<std::mutex> g(scriptLock);
            unjoinedMs = unjoined.update(nowMs(), in.joined);
        }
        const HotspotPolicy::Choice choice = HotspotPolicy::decide(in, unjoinedMs);

        if (choice == HotspotPolicy::Choice::Lan) {
            {
                std::lock_guard<std::mutex> g(scriptLock);
                takeDown("the console is on a Wi-Fi network");
            }
            /* On the owner's network: phones meet the console there, and
             * the station stays up for them. */
            HostWifiOs::keepStationUp(true);
            return onLan("none needed: phones use the network the console is on");
        }

        if (choice == HotspotPolicy::Choice::Hotspot) {
            {
                std::lock_guard<std::mutex> g(scriptLock);
                if (isUp) return ownNet;
            }
            /* The station is awake for what comes next, and stays awake until
             * the network is up. The firmware rests it between its own jobs,
             * and with no network saved it has none, so it rests for good: a
             * station asleep finds no networks to list, and one put to rest
             * from here on would take the interface down under the network
             * being made. */
            const StationUp awake;
            HostWifiOs::sleepRadio(false);
            /* What is around, for the Wi-Fi screen to list while the radio
             * is the hotspot's: a scan then would take it from the phones. */
            HostWifiOs::rememberNetworks();
            std::unique_lock<std::mutex> g(scriptLock);
            /* Asked again with the script's lock held: a join that began
             * while this thread was waiting found no hotspot to take down,
             * and starting one now would kill the join's wpa_supplicant half
             * way through its handshake -- which a card's log showed. */
            if (cancelled) return Network();
            if (HostWifiOs::stationBusy() || stationJoined()) {
                g.unlock();
                std::this_thread::sleep_for(std::chrono::milliseconds(500));
                continue;
            }
            Network n;
            if (!drawCredentials(n.ssid, n.password)) {
                std::printf("[hotspot] no random source for a password: no network of its own\n");
                std::fflush(stdout);
                g.unlock();
                return onLan("none: phones use this network");
            }
            std::printf("[hotspot] %s: starting the console's own network\n",
                        in.saved ? "the saved network was not joined" : "no Wi-Fi network is saved");
            std::fflush(stdout);
            const Making now;
            if (runScript("start", &n.ssid, &n.password) != 0) {
                std::printf("[hotspot] the radio would not become an access point\n");
                std::fflush(stdout);
                g.unlock();
                return onLan("none: phones use this network");
            }
            n.own = true;
            n.address = OWN_ADDRESS;
            ownNet = n;
            isUp = true;
            std::printf("[hotspot] up, at %s\n", OWN_ADDRESS);
            std::fflush(stdout);
            return n;
        }

        /* Wait: a saved network may still be joined. A station resting
         * between jobs is woken, so the firmware's join has a radio. */
        if (in.saved && !in.stationBusy && !woke) {
            woke = true;
            HostWifiOs::sleepRadio(false);
        }
        if (!saidWaiting) {
            saidWaiting = true;
            std::printf("[hotspot] waiting up to %u s for %s\n", HotspotPolicy::JOIN_GRACE_MS / 1000u,
                        in.stationBusy ? "the Wi-Fi screen" : "the saved network");
            std::fflush(stdout);
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(500));
    }
}

void stop() {
    HostWifiOs::keepStationUp(false);
    std::lock_guard<std::mutex> g(scriptLock);
    takeDown("phones are not being served");
    unjoined.reset();
}

Yield yieldRadio(const char* why, bool evenWithPhones) {
    std::lock_guard<std::mutex> g(scriptLock);
    if (!anyUp()) return Yield::NotUp;
    if (!HotspotPolicy::joinTakesRadio(evenWithPhones, phones)) return Yield::Kept;
    takeDown(why);
    return Yield::Down;
}

bool whileNotUp(const std::function<void()>& work) {
    std::lock_guard<std::mutex> g(scriptLock);
    if (anyUp()) return false;
    work();
    return true;
}

bool up() { return isUp; }

/* `making` first: it ends only once isUp has the answer. */
bool holdsRadio() { return making || anyUp(); }

/* One radio: the station cannot join while the network is up. */
bool joinedElsewhere() { return false; }

void notePhones(unsigned count) { phones = count; }
unsigned phonesOnPage() { return phones; }

}   // namespace HostHotspot
