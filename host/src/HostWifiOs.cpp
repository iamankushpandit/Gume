// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

/* See HostWifiOs.h. */

#include "HostWifiOs.h"

#include "HostConsole.h"
#include "HostHotspot.h"
#include "HostSavedWifi.h"
#include "HotspotPolicy.h"

#include <arpa/inet.h>
#include <fcntl.h>
#include <ifaddrs.h>
#include <netinet/in.h>
#include <poll.h>
#include <signal.h>
#include <spawn.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <unistd.h>

#include <atomic>
#include <cctype>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <dirent.h>
#include <mutex>
#include <sstream>
#include <thread>
#include <vector>

extern char** environ;

namespace HostWifiOs {
namespace {

enum class Backend : uint8_t { None, NetworkManager, WpaSupplicant };

std::mutex stateMutex;
Link current;
JoinState joinState_ = JoinState::Idle;
std::string target;
std::atomic<uint32_t> joinGeneration{0};
/* Written once, by the starter thread, before `ready` is set; read by everyone
 * else only after seeing it set. */
Backend backend = Backend::None;
std::string iface;
std::atomic<bool> ready{false};
std::once_flag started;
/* Where this program and the image's scripts leave marks for each other and
 * for the next start: in RAM, emptied at boot. A host test builds this file
 * with a folder of its own (test/host/own_network_join_test.cpp). */
#ifndef BRAINO_RUN_DIR
#define BRAINO_RUN_DIR "/run/braino"
#endif
constexpr const char* RADIO_MARK = BRAINO_RUN_DIR "/sleep-wifi-off";
constexpr const char* FORGET_MARK = BRAINO_RUN_DIR "/forgetting";
constexpr const char* OWN_NETWORK_MARK = BRAINO_RUN_DIR "/hotspot";   // braino-hotspot's
void leaveMark(const char* path) {
    ::mkdir(BRAINO_RUN_DIR, 0755);
    if (FILE* f = std::fopen(path, "w")) std::fclose(f);
}
/* Where the DHCP client's script writes the name servers. In RAM on a card
 * image; the same host test has one of its own. */
#ifndef BRAINO_RESOLV_CONF
#define BRAINO_RESOLV_CONF "/etc/resolv.conf"
#endif
/* A network being forgotten (forget()): how many are, and how many have been.
 * networkCommands is held by whoever is telling wpa_supplicant of a network or
 * to drop them all, so that a join half way through telling it cannot put the
 * network back behind a forget. */
std::atomic<int> forgetting{0};
std::atomic<uint32_t> timesForgotten{0};
std::mutex networkCommands;
/* Whether the station is asleep: askRadio() changes it, under the lock, which
 * nothing slow is done under. The generation counts the changes, so that a
 * rest or a wake that has not reached the interface yet, or a wake that is
 * still rejoining, notices another asked for after it. stationSettled is the
 * last one whose commands have run (settle()). */
std::mutex radioLock;
std::atomic<bool> radioAsleep{false};
std::atomic<uint32_t> radioGeneration{0};
std::atomic<uint32_t> stationSettled{0};
/* See stationBusy() and keepStationUp(). */
std::atomic<int64_t> lastAskMs{-1000000};
std::atomic<bool> keepUp{false};
/* When the Wi-Fi screen last scanned (ownerAsked()). */
std::atomic<int64_t> lastScanMs{-100000000};
/* ownerSaysYes(), for the join it was said for; and tellFirst()'s moment. */
std::atomic<bool> saidYes{false};
std::atomic<int64_t> tellUntilMs{0};
/* What the last scan found, for a scan asked for while the radio is the
 * console's own network and phones are on it (scan()). Under stateMutex. */
std::vector<ScanEntry> scanCache;
int64_t nowMs() {
    return std::chrono::duration_cast<std::chrono::milliseconds>(
               std::chrono::steady_clock::now().time_since_epoch())
        .count();
}

constexpr int JOIN_TIMEOUT_S = 20;
/* A join somebody waits for on the Wi-Fi screen says that the network was not
 * found after this long without a word from it, which is two or three scans.
 * It has to come before the screen's own limit (15 s, WifiConnect.cpp), or the
 * screen gives up with no reason and blames the password. */
constexpr uint32_t NOT_FOUND_MS = 12000;
constexpr int READY_WAIT_S = 30;
/* muOS's own network script, which knows how to load this board's Wi-Fi
 * driver; and the wpa_supplicant config muOS keeps. */
constexpr const char* MUOS_NETWORK = "/opt/muos/script/init/async/S02network.sh";
constexpr const char* WPA_CONF = "/etc/wpa_supplicant.conf";

/* ------------------------------------------------------------- processes */

bool onPath(const char* name) {
    const char* path = std::getenv("PATH");
    if (!path) return false;
    std::stringstream dirs(path);
    std::string dir;
    while (std::getline(dirs, dir, ':')) {
        const std::string full = dir + "/" + name;
        if (::access(full.c_str(), X_OK) == 0) return true;
    }
    return false;
}

/* Run argv[0] with argv, no shell, stdout and stderr captured together.
 * Returns the exit status, or -1 when it could not start or ran past the
 * timeout (and was killed). */
int run(const std::vector<std::string>& args, int timeoutMs, std::string* out) {
    int pipeFds[2];
    if (::pipe(pipeFds) != 0) return -1;
    posix_spawn_file_actions_t actions;
    posix_spawn_file_actions_init(&actions);
    posix_spawn_file_actions_adddup2(&actions, pipeFds[1], STDOUT_FILENO);
    posix_spawn_file_actions_adddup2(&actions, pipeFds[1], STDERR_FILENO);
    posix_spawn_file_actions_addclose(&actions, pipeFds[0]);
    posix_spawn_file_actions_addopen(&actions, STDIN_FILENO, "/dev/null", O_RDONLY, 0);

    std::vector<char*> argv;
    for (const std::string& a : args) argv.push_back(const_cast<char*>(a.c_str()));
    argv.push_back(nullptr);

    pid_t pid = 0;
    const int rc = posix_spawnp(&pid, argv[0], &actions, nullptr, argv.data(), environ);
    posix_spawn_file_actions_destroy(&actions);
    ::close(pipeFds[1]);
    if (rc != 0) {
        ::close(pipeFds[0]);
        return -1;
    }

    const auto deadline = std::chrono::steady_clock::now() + std::chrono::milliseconds(timeoutMs);
    bool timedOut = false;
    char buf[1024];
    for (;;) {
        const auto left = std::chrono::duration_cast<std::chrono::milliseconds>(
                              deadline - std::chrono::steady_clock::now())
                              .count();
        if (left <= 0) {
            timedOut = true;
            break;
        }
        pollfd p{pipeFds[0], POLLIN, 0};
        const int ready = ::poll(&p, 1, static_cast<int>(left));
        if (ready <= 0) continue;
        const ssize_t n = ::read(pipeFds[0], buf, sizeof(buf));
        if (n <= 0) break;   // EOF: the child closed its end
        if (out) out->append(buf, static_cast<size_t>(n));
    }
    ::close(pipeFds[0]);
    if (timedOut) ::kill(pid, SIGKILL);
    int status = 0;
    ::waitpid(pid, &status, 0);
    if (timedOut || !WIFEXITED(status)) return -1;
    return WEXITSTATUS(status);
}

/* Start a program that daemonises (-b, -B) and wait only for the process we
 * started to exit, with its output sent to /dev/null.
 *
 * run() reads the child's output until EOF, and a daemon's forked copy
 * inherits that pipe and holds it open for as long as it lives -- so run()
 * would sit out its whole timeout every time. That is how the first join on
 * an RG40XXV outlasted the Wi-Fi screen's 15 s: dhcpcd had very likely got an
 * address in a second, and the join was still waiting on a pipe. */
int runQuiet(const std::vector<std::string>& args, int timeoutMs) {
    posix_spawn_file_actions_t actions;
    posix_spawn_file_actions_init(&actions);
    posix_spawn_file_actions_addopen(&actions, STDIN_FILENO, "/dev/null", O_RDONLY, 0);
    posix_spawn_file_actions_addopen(&actions, STDOUT_FILENO, "/dev/null", O_WRONLY, 0);
    posix_spawn_file_actions_addopen(&actions, STDERR_FILENO, "/dev/null", O_WRONLY, 0);
    std::vector<char*> argv;
    for (const std::string& a : args) argv.push_back(const_cast<char*>(a.c_str()));
    argv.push_back(nullptr);
    pid_t pid = 0;
    const int rc = posix_spawnp(&pid, argv[0], &actions, nullptr, argv.data(), environ);
    posix_spawn_file_actions_destroy(&actions);
    if (rc != 0) return -1;
    const auto deadline = std::chrono::steady_clock::now() + std::chrono::milliseconds(timeoutMs);
    int status = 0;
    while (std::chrono::steady_clock::now() < deadline) {
        if (::waitpid(pid, &status, WNOHANG) == pid) {
            return WIFEXITED(status) ? WEXITSTATUS(status) : -1;
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(50));
    }
    ::kill(pid, SIGKILL);
    ::waitpid(pid, &status, 0);
    return -1;
}

uint32_t sinceMs(std::chrono::steady_clock::time_point t0) {
    return static_cast<uint32_t>(std::chrono::duration_cast<std::chrono::milliseconds>(
                                     std::chrono::steady_clock::now() - t0)
                                     .count());
}

std::vector<std::string> lines(const std::string& text) {
    std::vector<std::string> out;
    std::stringstream in(text);
    std::string line;
    while (std::getline(in, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        out.push_back(line);
    }
    return out;
}

/* nmcli's terse mode separates fields with ':' and escapes literal ones as
 * "\:" -- which a BSSID is full of. */
std::vector<std::string> terseFields(const std::string& line) {
    std::vector<std::string> fields(1);
    for (size_t i = 0; i < line.size(); ++i) {
        if (line[i] == '\\' && i + 1 < line.size()) {
            fields.back() += line[++i];
        } else if (line[i] == ':') {
            fields.emplace_back();
        } else {
            fields.back() += line[i];
        }
    }
    return fields;
}

int channelOf(int mhz) {
    if (mhz >= 2412 && mhz <= 2472) return (mhz - 2407) / 5;
    if (mhz == 2484) return 14;
    if (mhz >= 5000 && mhz <= 5900) return (mhz - 5000) / 5;
    return 0;
}

/* nmcli reports signal as 0-100. The usual linear mapping back to dBm puts
 * 100% at -50 and 0% at -100, which is what the firmware's bars expect. */
int percentToDbm(int pct) { return pct / 2 - 100; }

std::string hexOf(const std::string& s) {
    static const char* digits = "0123456789abcdef";
    std::string out;
    for (unsigned char c : s) {
        out += digits[c >> 4];
        out += digits[c & 15];
    }
    return out;
}

/* ------------------------------------------------------------- discovery */

std::string findWirelessInterface() {
    DIR* dir = ::opendir("/sys/class/net");
    if (!dir) return std::string();
    std::string found;
    while (dirent* e = ::readdir(dir)) {
        if (e->d_name[0] == '.') continue;
        const std::string base = "/sys/class/net/" + std::string(e->d_name);
        struct stat st;
        if (::stat((base + "/wireless").c_str(), &st) == 0 ||
            ::stat((base + "/phy80211").c_str(), &st) == 0) {
            found = e->d_name;
            break;
        }
    }
    ::closedir(dir);
    return found;
}

bool networkManagerRunning() {
    if (!onPath("nmcli")) return false;
    std::string out;
    return run({"nmcli", "-t", "-f", "RUNNING", "general"}, 3000, &out) == 0 &&
           out.find("running") != std::string::npos;
}

bool wpaAnswers() {
    if (!onPath("wpa_cli")) return false;
    std::string out;
    return run({"wpa_cli", "-i", iface, "ping"}, 3000, &out) == 0 &&
           out.find("PONG") != std::string::npos;
}

/* On a handheld, nothing may have brought the radio up yet.
 *
 * muOS loads the Wi-Fi driver and starts wpa_supplicant only when ITS menu
 * connects a saved profile, or at boot when "connect on boot" is on -- so on a
 * console that has only ever run Braino there is no wireless interface at
 * all, and a scan would find nothing. So the radio is brought up the way the
 * OS would: the driver through muOS's own network script (it knows which
 * module this board needs), then wpa_supplicant on the interface with the
 * config file muOS keeps, created with muOS's own header if it is missing.
 * Where NetworkManager or a running wpa_supplicant already owns the radio,
 * nothing is started. This is configuration of the computer's own radio, the
 * same thing its Wi-Fi menu does; it sends nothing anywhere. */
/* Strip every network={...} block out of WPA_CONF, keeping the rest. Earlier
 * builds asked wpa_supplicant to save the network it joined, which put the
 * password there in plain text; this takes it back out, and nothing now
 * writes one in. Rewritten in place, after zeroing, so the old bytes do not
 * stay on the card behind a rename. */
void scrubSavedNetworks() {
    FILE* in = std::fopen(WPA_CONF, "r");
    if (!in) return;
    std::string kept;
    bool removed = false;
    int depth = 0;
    char line[1024];
    while (std::fgets(line, sizeof(line), in)) {
        const char* p = line;
        while (*p == ' ' || *p == '\t') ++p;
        if (depth == 0 && std::strncmp(p, "network=", 8) == 0) {
            depth = 1;
            removed = true;
            continue;
        }
        if (depth > 0) {
            if (std::strchr(line, '}')) depth = 0;
            continue;
        }
        kept += line;
    }
    const long oldSize = std::ftell(in);
    std::fclose(in);
    if (!removed) return;
    if (FILE* out = std::fopen(WPA_CONF, "r+")) {
        static const char zeros[512] = {0};
        for (long left = oldSize; left > 0; left -= static_cast<long>(sizeof(zeros))) {
            std::fwrite(zeros, 1, left < static_cast<long>(sizeof(zeros)) ? left : sizeof(zeros), out);
        }
        std::fflush(out);
        ::fsync(::fileno(out));
        std::fclose(out);
    }
    if (FILE* out = std::fopen(WPA_CONF, "w")) {
        std::fputs(kept.c_str(), out);
        std::fflush(out);
        ::fsync(::fileno(out));
        std::fclose(out);
        std::printf("[wifi] host: removed saved networks from %s\n", WPA_CONF);
        std::fflush(stdout);
    }
}

void bringUp() {
    scrubSavedNetworks();
    if (iface.empty() && ::access(MUOS_NETWORK, R_OK) == 0) {
        std::printf("[wifi] host: loading the Wi-Fi driver through muOS\n");
        std::fflush(stdout);
        runQuiet({"sh", MUOS_NETWORK, "load"}, 20000);
        for (int i = 0; i < 10 && iface.empty(); ++i) {
            std::this_thread::sleep_for(std::chrono::milliseconds(500));
            iface = findWirelessInterface();
        }
    }
    if (iface.empty() || networkManagerRunning() || wpaAnswers()) return;
    if (!onPath("wpa_supplicant")) return;

    struct stat st;
    if (::stat(WPA_CONF, &st) != 0) {
        if (FILE* f = std::fopen(WPA_CONF, "w")) {
            std::fputs("ctrl_interface=DIR=/var/run/wpa_supplicant GROUP=0\nupdate_config=1\n", f);
            std::fclose(f);
            ::chmod(WPA_CONF, 0600);
        }
    }
    std::printf("[wifi] host: starting wpa_supplicant on the radio\n");
    std::fflush(stdout);
    run({"ip", "link", "set", iface, "up"}, 3000, nullptr);
    /* muOS's own script turns power saving off on every wireless interface it
     * brings up; on these SDIO Realtek parts it is known to drop handshakes
     * and DHCP replies. */
    if (onPath("iw")) run({"iw", "dev", iface, "set", "power_save", "off"}, 3000, nullptr);
    runQuiet({"wpa_supplicant", "-B", "-i", iface, "-c", WPA_CONF, "-D", "nl80211"}, 10000);
    for (int i = 0; i < 10 && !wpaAnswers(); ++i) {
        std::this_thread::sleep_for(std::chrono::milliseconds(300));
    }
}

/* An address once associated. wpa_supplicant joins the network; getting an
 * IP from it is the DHCP client's job, which the OS's own connect script
 * would have done. dhcpcd when the system has it, BusyBox udhcpc otherwise.
 *
 * udhcpc is the card image's client, and it is told to say nothing about the
 * console: -C sends no client identifier (the default is the radio's MAC,
 * which would be recorded with the lease), -V "" sends no vendor string (the
 * default is "udhcp" and its version), and with no -F or -x it sends no
 * hostname. What is left is what DHCP cannot work without: the hardware
 * address in the request itself, which every frame on the network carries
 * anyway and which never leaves it. tools/check_privacy.py holds these. */
void requestAddress() {
    std::printf("[wifi] host: DHCP with %s\n",
                onPath("dhcpcd") ? "dhcpcd" : (onPath("udhcpc") ? "udhcpc" : "nothing (no client found)"));
    std::fflush(stdout);
    if (onPath("dhcpcd")) {
        runQuiet({"dhcpcd", "-4", "-q", "-b", iface}, 15000);
    } else if (onPath("udhcpc")) {
        runQuiet({"udhcpc", "-i", iface, "-b", "-q", "-C", "-V", ""}, 15000);
    }
}

/* The radio can be taken away while Braino runs: muOS's own sleep stops the
 * network, and nothing tells this program. Scans then come back empty with no
 * error, and a join has nothing to talk to, until the next start. So anything
 * about to use wpa_supplicant checks that it still answers, and brings the
 * radio back the way the first start did. */
void reviveRadio() {
    static std::mutex reviving;
    std::lock_guard<std::mutex> lock(reviving);
    if (backend != Backend::WpaSupplicant || wpaAnswers()) return;
    const char* forced = std::getenv("BRAINO_WIFI_IFACE");
    if (forced && *forced) return;
    std::printf("[wifi] host: the radio was stopped underneath Braino, bringing it back\n");
    std::fflush(stdout);
    const std::string device = "/sys/class/net/" + iface;
    if (::access(device.c_str(), F_OK) != 0 && ::access(MUOS_NETWORK, R_OK) == 0) {
        runQuiet({"sh", MUOS_NETWORK, "load"}, 20000);
        for (int i = 0; i < 10 && ::access(device.c_str(), F_OK) != 0; ++i) {
            std::this_thread::sleep_for(std::chrono::milliseconds(500));
        }
    }
    bringUp();
    std::printf("[wifi] host: radio %s\n", wpaAnswers() ? "back" : "did not come back");
    std::fflush(stdout);
}

void waitReady() {
    for (int i = 0; i < READY_WAIT_S * 10 && !ready; ++i) {
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
    }
}

Backend detectBackend() {
    if (iface.empty()) return Backend::None;
    if (onPath("nmcli")) {
        std::string out;
        if (run({"nmcli", "-t", "-f", "RUNNING", "general"}, 3000, &out) == 0 &&
            out.find("running") != std::string::npos) {
            return Backend::NetworkManager;
        }
    }
    if (onPath("wpa_cli")) {
        std::string out;
        if (run({"wpa_cli", "-i", iface, "ping"}, 3000, &out) == 0 &&
            out.find("PONG") != std::string::npos) {
            return Backend::WpaSupplicant;
        }
    }
    return Backend::None;
}

/* ------------------------------------------------------------- link state */

void readAddress(Link& l) {
    ifaddrs* list = nullptr;
    if (::getifaddrs(&list) != 0) return;
    for (ifaddrs* a = list; a; a = a->ifa_next) {
        if (!a->ifa_addr || a->ifa_addr->sa_family != AF_INET) continue;
        if (iface != a->ifa_name) continue;
        l.ip = reinterpret_cast<sockaddr_in*>(a->ifa_addr)->sin_addr.s_addr;
        if (a->ifa_netmask) {
            l.netmask = reinterpret_cast<sockaddr_in*>(a->ifa_netmask)->sin_addr.s_addr;
        }
        l.hasAddress = l.ip != 0;
    }
    ::freeifaddrs(list);

    /* /proc/net/route prints each address as the raw in_addr word in hex,
     * so parsing it back gives network byte order directly. */
    if (FILE* f = std::fopen("/proc/net/route", "r")) {
        char name[64];
        unsigned long dest = 0, gw = 0;
        char line[256];
        bool header = true;
        while (std::fgets(line, sizeof(line), f)) {
            if (header) {
                header = false;
                continue;
            }
            if (std::sscanf(line, "%63s %lx %lx", name, &dest, &gw) == 3 && iface == name &&
                dest == 0) {
                l.gateway = static_cast<uint32_t>(gw);
                break;
            }
        }
        std::fclose(f);
    }
    if (FILE* f = std::fopen(BRAINO_RESOLV_CONF, "r")) {
        char line[256];
        char addr[64];
        while (std::fgets(line, sizeof(line), f)) {
            if (std::sscanf(line, "nameserver %63s", addr) == 1) {
                in_addr a{};
                if (::inet_pton(AF_INET, addr, &a) == 1) {
                    l.dns = a.s_addr;
                    break;
                }
            }
        }
        std::fclose(f);
    }
}

Link readLink() {
    Link l;
    if (backend == Backend::None) return l;
    l.radio = true;

    if (backend == Backend::NetworkManager) {
        std::string out;
        if (run({"nmcli", "-t", "-f", "ACTIVE,SSID,SIGNAL,CHAN,BSSID", "device", "wifi", "list",
                 "ifname", iface, "--rescan", "no"},
                3000, &out) == 0) {
            for (const std::string& line : lines(out)) {
                const auto f = terseFields(line);
                if (f.size() >= 5 && f[0] == "yes") {
                    l.associated = true;
                    l.ssid = f[1];
                    l.rssi = percentToDbm(std::atoi(f[2].c_str()));
                    l.channel = std::atoi(f[3].c_str());
                    l.bssid = f[4];
                    break;
                }
            }
        }
    } else {
        std::string out;
        if (run({"wpa_cli", "-i", iface, "status"}, 3000, &out) == 0) {
            int freq = 0;
            bool completed = false;
            for (const std::string& line : lines(out)) {
                if (line == "wpa_state=COMPLETED") completed = true;
                if (line.rfind("ssid=", 0) == 0) l.ssid = line.substr(5);
                if (line.rfind("bssid=", 0) == 0) l.bssid = line.substr(6);
                if (line.rfind("freq=", 0) == 0) freq = std::atoi(line.c_str() + 5);
            }
            l.associated = completed;
            l.channel = channelOf(freq);
        }
        std::string sig;
        if (l.associated && run({"wpa_cli", "-i", iface, "signal_poll"}, 3000, &sig) == 0) {
            for (const std::string& line : lines(sig)) {
                if (line.rfind("RSSI=", 0) == 0) l.rssi = std::atoi(line.c_str() + 5);
            }
        }
    }
    if (!l.associated) l.ssid.clear();
    readAddress(l);
    return l;
}

/* Reads the link and passes it on -- unless the network was forgotten while it
 * was being read: what was read is then of a network the console has left. */
Link look() {
    const uint32_t before = timesForgotten;
    const Link l = readLink();
    std::lock_guard<std::mutex> lock(stateMutex);
    if (forgetting == 0 && timesForgotten == before) current = l;
    return l;
}

void poller() {
    for (;;) {
        /* Two subprocesses a second is a processor woken twice a second;
         * with the radio off there is nothing for them to find. */
        if (radioAsleep) {
            {
                std::lock_guard<std::mutex> lock(stateMutex);
                current = Link{};
                current.radio = true;
            }
            std::this_thread::sleep_for(std::chrono::seconds(1));
            continue;
        }
        look();
        std::this_thread::sleep_for(std::chrono::seconds(1));
    }
}

/* ------------------------------------------------------- leaving a network */

/* The radio is Braino's alone: a card that is nothing but Braino, whose
 * wpa_supplicant has no networks but the ones Braino gives it. On a computer
 * the Wi-Fi is the system's -- under muOS too, which has no console profiles
 * -- with networks and other programs of its own, and Braino leaves it up. */
bool ownsRadio() {
    return backend == Backend::WpaSupplicant && HostConsole::source() != HostConsole::Source::Computer;
}

/* BusyBox's DHCP script marks every line it writes with the interface it came
 * from, and takes them out when a lease ends. Nothing tells it that this one
 * has: the client went once it had an address (-q). */
void dropNameServers() {
    FILE* in = std::fopen(BRAINO_RESOLV_CONF, "r");
    if (!in) return;
    const std::string mark = "# " + iface;
    std::string kept;
    bool dropped = false;
    char line[256];
    while (std::fgets(line, sizeof(line), in)) {
        std::string text(line);
        while (!text.empty() && std::isspace(static_cast<unsigned char>(text.back()))) text.pop_back();
        if (text.size() >= mark.size() && text.compare(text.size() - mark.size(), mark.size(), mark) == 0) {
            dropped = true;
        } else {
            kept += line;
        }
    }
    std::fclose(in);
    if (!dropped) return;
    if (FILE* out = std::fopen(BRAINO_RESOLV_CONF, "w")) {
        std::fputs(kept.c_str(), out);
        std::fclose(out);
    }
}

/* Every network wpa_supplicant holds goes, with its password, and it stays off
 * the air until it is given another; then what the network gave the console.
 * The address twice, and the name servers last: a lease that was on its way
 * when the link went lands a moment later. On the console's own network only
 * the name servers are left to drop: the address is that one's, and its script
 * has ended the wpa_supplicant that held this one. */
void leaveNetwork() {
    HostHotspot::whileNotUp([] {
        {
            std::lock_guard<std::mutex> g(networkCommands);
            run({"wpa_cli", "-i", iface, "remove_network", "all"}, 3000, nullptr);
            run({"wpa_cli", "-i", iface, "disconnect"}, 3000, nullptr);
        }
        run({"ip", "addr", "flush", "dev", iface}, 3000, nullptr);
        std::this_thread::sleep_for(std::chrono::seconds(1));
        run({"ip", "addr", "flush", "dev", iface}, 3000, nullptr);
    });
    dropNameServers();
    ::unlink(FORGET_MARK);
    std::printf("[wifi] host: the network is left and forgotten\n");
    std::fflush(stdout);
}

/* wpa_supplicant outlives this program, and so does what it was told. */
bool holdsNetwork() {
    std::string list;   // a heading, and a line for each network
    return run({"wpa_cli", "-i", iface, "list_networks"}, 3000, &list) == 0 && lines(list).size() > 1;
}

/* Everything slow -- loading a driver, starting a supplicant, asking a
 * manager -- happens on this thread, never on the frame loop. Until it is
 * done the radio reads as absent, which on a board is what a radio still
 * coming up looks like too. */
void start() {
    std::thread([] {
        /* BRAINO_WIFI_IFACE names the interface outright: for a device with
         * more than one radio, and for exercising the managers' parsing on a
         * machine whose only interface is not wireless. */
        const char* forced = std::getenv("BRAINO_WIFI_IFACE");
        iface = (forced && *forced) ? std::string(forced) : findWirelessInterface();
        if (!forced || !*forced) bringUp();
        backend = detectBackend();
        std::printf("[wifi] host radio: %s%s%s\n", backendName(), iface.empty() ? "" : " on ",
                    iface.c_str());
        std::fflush(stdout);
        /* Nothing saved, and yet on a network: an earlier run was told to
         * forget it and ended first, or half way (its mark), or had not saved
         * it yet. The setup would say "No network yet" of a console that is on
         * one. */
        if (ownsRadio() && !HostSavedWifi::any() && (::access(FORGET_MARK, F_OK) == 0 || holdsNetwork())) {
            std::printf("[wifi] host: a network is left from an earlier run, and none is saved\n");
            std::fflush(stdout);
            leaveNetwork();
        }
        if (backend != Backend::None) look();
        ready = true;
        if (backend == Backend::WpaSupplicant && ::access(RADIO_MARK, F_OK) == 0) {
            std::printf("[wifi] host: a previous run left the radio off for sleep; waking it\n");
            std::fflush(stdout);
            radioAsleep = true;
            sleepRadio(false);
        }
        if (backend != Backend::None) poller();
    }).detach();
}

/* ------------------------------------------------------------- joining */

bool connectedTo(const std::string& ssid) {
    std::lock_guard<std::mutex> lock(stateMutex);
    return current.associated && current.hasAddress && current.ssid == ssid;
}

void finish(uint32_t generation, JoinState state) {
    std::lock_guard<std::mutex> lock(stateMutex);
    if (generation == joinGeneration) joinState_ = state;
}

void joinWithNetworkManager(uint32_t gen, const std::string& ssid, const std::string& password) {
    /* The password is an argument, so another local user could read it from
     * the process table for the second nmcli runs. On a single-user handheld
     * that is nobody; on a shared desktop, join from the desktop's own Wi-Fi
     * settings instead -- the firmware will see the result either way. */
    std::vector<std::string> args{"nmcli", "--wait", std::to_string(JOIN_TIMEOUT_S), "device",
                                  "wifi", "connect", ssid};
    if (!password.empty()) {
        args.push_back("password");
        args.push_back(password);
    }
    args.push_back("ifname");
    args.push_back(iface);
    std::string out;
    const int rc = run(args, (JOIN_TIMEOUT_S + 5) * 1000, &out);
    if (rc == 0) {
        finish(gen, JoinState::Idle);
    } else if (out.find("No network with SSID") != std::string::npos) {
        finish(gen, JoinState::NoSuchNetwork);
    } else {
        finish(gen, JoinState::Failed);
    }
}

void joinWithWpaSupplicant(uint32_t gen, const std::string& ssid, const std::string& password, bool waitedFor) {
    reviveRadio();
    auto cli = [](std::vector<std::string> args, std::string* out = nullptr) {
        args.insert(args.begin(), {"wpa_cli", "-i", iface});
        return run(args, 5000, out);
    };
    /* A join that stops before the first of the lines below says so. */
    auto refused = [gen](const char* what) {
        std::printf("[wifi] host: the join stops here: wpa_supplicant did not take %s\n", what);
        std::fflush(stdout);
        finish(gen, JoinState::Failed);
    };

    std::unique_lock<std::mutex> telling(networkCommands);
    if (gen != joinGeneration) return;   // forgotten, or superseded, on the way here

    /* Replace any saved entry for this SSID rather than editing it, so a
     * changed password cannot leave a half-updated network behind. */
    std::string list;
    if (cli({"list_networks"}, &list) == 0) {
        for (const std::string& line : lines(list)) {
            std::stringstream fields(line);
            std::string id, name;
            if (std::getline(fields, id, '\t') && std::getline(fields, name, '\t') &&
                name == ssid && !id.empty() && std::isdigit(static_cast<unsigned char>(id[0]))) {
                cli({"remove_network", id});
            }
        }
    }

    std::string added;
    if (cli({"add_network"}, &added) != 0) {
        refused("a new network");
        return;
    }
    const auto addedLines = lines(added);
    const std::string id = addedLines.empty() ? std::string() : addedLines.back();
    if (id.empty() || !std::isdigit(static_cast<unsigned char>(id[0]))) {
        refused("a new network");
        return;
    }
    /* The SSID goes in as hex, which wpa_supplicant accepts unquoted, so a
     * name containing a quote cannot end the string early. */
    bool ok = cli({"set_network", id, "ssid", hexOf(ssid)}) == 0;
    if (password.empty()) {
        ok = ok && cli({"set_network", id, "key_mgmt", "NONE"}) == 0;
    } else {
        ok = ok && cli({"set_network", id, "psk", "\"" + password + "\""}) == 0;
    }
    ok = ok && cli({"enable_network", id}) == 0 && cli({"select_network", id}) == 0;
    if (!ok) {
        cli({"remove_network", id});
        refused("the network's settings");
        return;
    }
    telling.unlock();
    /* Not saved to WPA_CONF. Braino's own settings hold the network, sealed
     * (HostSecret.h), and it joins from them on every start, so a second
     * copy in a file any Linux machine can read off the card would only be a
     * leak. scrubSavedNetworks() removes any an older build left there. */

    /* Every step is logged with its time, and never the network's name or
     * password -- the firmware's own rule for its serial log, which is what
     * gets pasted into bug reports. wpa_state shows where a join stops:
     * SCANNING (not found), ASSOCIATING, 4WAY_HANDSHAKE (a wrong password
     * stops here), COMPLETED. */
    const auto t0 = std::chrono::steady_clock::now();
    std::printf("[wifi] host: join network %s queued (pass len %u)\n", id.c_str(),
                static_cast<unsigned>(password.size()));
    std::fflush(stdout);
    std::string lastState;
    bool askedForAddress = false;
    bool answered = false;      // the network is there: it got as far as talking to it
    for (int i = 0; i < JOIN_TIMEOUT_S * 4; ++i) {
        if (gen != joinGeneration) return;   // superseded by a newer join, or forgotten
        std::string status;
        cli({"status"}, &status);
        std::string state;
        for (const std::string& line : lines(status)) {
            if (line.rfind("wpa_state=", 0) == 0) state = line.substr(10);
        }
        if (state != lastState) {
            std::printf("[wifi] host: +%u ms wpa_state=%s\n", sinceMs(t0), state.c_str());
            std::fflush(stdout);
            lastState = state;
        }
        const Link l = look();
        if (connectedTo(ssid)) {
            std::printf("[wifi] host: +%u ms address up, joined\n", sinceMs(t0));
            std::fflush(stdout);
            /* Power saving was off for the join, which is where it drops
             * handshakes and DHCP replies (startWpaSupplicant()). Joined, it
             * goes back on: Braino talks to the network every few hours, and
             * with it off the radio stays awake for every broadcast on the
             * network in between, hundreds a minute on a busy one. */
            if (onPath("iw")) run({"iw", "dev", iface, "set", "power_save", "on"}, 3000, nullptr);
            finish(gen, JoinState::Idle);
            return;
        }
        /* Associated with no address: nothing on this system runs DHCP for
         * us, so ask, once. */
        if (l.associated && l.ssid == ssid && !l.hasAddress && !askedForAddress) {
            askedForAddress = true;
            std::printf("[wifi] host: +%u ms associated, asking for an address\n", sinceMs(t0));
            std::fflush(stdout);
            requestAddress();
        }
        answered = answered || (l.associated && l.ssid == ssid) || state.rfind("ASSOCIAT", 0) == 0 ||
                   state == "AUTHENTICATING" || state == "4WAY_HANDSHAKE" || state == "GROUP_HANDSHAKE";
        /* Only a join that is waited for: the clock's retry of a saved network
         * has nobody to tell, and keeps its whole time. */
        if (waitedFor && !answered && sinceMs(t0) >= NOT_FOUND_MS) {
            std::printf("[wifi] host: +%u ms the network was not found\n", sinceMs(t0));
            std::fflush(stdout);
            finish(gen, JoinState::NoSuchNetwork);
            return;
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(250));
    }
    std::printf("[wifi] host: +%u ms gave up at wpa_state=%s%s\n", sinceMs(t0), lastState.c_str(),
                askedForAddress ? " (no address from DHCP)" : "");
    std::fflush(stdout);
    finish(gen, JoinState::Failed);
}

}   // namespace

void begin() { std::call_once(started, start); }

Link link() {
    begin();
    std::lock_guard<std::mutex> lock(stateMutex);
    return current;
}

JoinState joinState() {
    std::lock_guard<std::mutex> lock(stateMutex);
    return joinState_;
}

std::string joinTarget() {
    std::lock_guard<std::mutex> lock(stateMutex);
    return target;
}

namespace {

/* The Wi-Fi screen is in use: it scans before it joins. Its join holds the
 * station for a while (STATION_BUSY_MS). That is not leave to take the radio
 * from phones, which is ownerSaysYes(): the screen's Back asks for the saved
 * network again as well, and nobody was asked about that. */
bool ownerAsked() { return nowMs() - lastScanMs.load() < HotspotPolicy::OWNER_WINDOW_MS; }

/* A rest or a wake reaching the interface, on a thread of its own. One at a
 * time, and only the last one asked for: a rest and a wake close together
 * would race for the interface, and the rest coming second would leave it
 * down under a station marked awake. */
void stationFollows(bool asleep, uint32_t generation) {
    auto cli = [](const char* command) { run({"wpa_cli", "-i", iface, command}, 3000, nullptr); };
    const auto t0 = std::chrono::steady_clock::now();
    const uint32_t forgotten = timesForgotten;
    {
        static std::mutex commands;
        std::lock_guard<std::mutex> g(commands);
        if (generation != radioGeneration) return;   // another was asked for since
        if (asleep) {
            /* disconnect first, so wpa_supplicant does not try to rejoin a
             * network on an interface that is going away. */
            cli("disconnect");
            run({"ip", "link", "set", iface, "down"}, 3000, nullptr);
            std::printf("[wifi] host: radio off for sleep\n");
            std::fflush(stdout);
        } else {
            run({"ip", "link", "set", iface, "up"}, 3000, nullptr);
            if (onPath("iw")) run({"iw", "dev", iface, "set", "power_save", "off"}, 3000, nullptr);
            cli("reconnect");
        }
        stationSettled = generation;
    }
    if (asleep) return;
    bool askedForAddress = false;
    for (int i = 0; i < JOIN_TIMEOUT_S * 4; ++i) {
        if (generation != radioGeneration) return;   // asleep again already
        if (hotspotUp()) return;                     // the radio is the console's own network now
        if (forgetting > 0 || timesForgotten != forgotten) return;   // there is none to be back on
        const Link l = look();
        if (l.associated && l.hasAddress) {
            if (onPath("iw")) run({"iw", "dev", iface, "set", "power_save", "on"}, 3000, nullptr);
            std::printf("[wifi] host: +%u ms back on the network after sleep\n", sinceMs(t0));
            std::fflush(stdout);
            return;
        }
        if (l.associated && !askedForAddress) {
            askedForAddress = true;
            requestAddress();
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(250));
    }
    std::printf("[wifi] host: +%u ms not back on the network after sleep%s\n", sinceMs(t0),
                askedForAddress ? " (no address from DHCP)" : "");
    std::fflush(stdout);
}

/* One ask of the one radio: HotspotPolicy::turn() decides, and its answer is
 * marked before anything else can ask. Whatever has to follow runs on other
 * threads, so this waits for nothing and the frame loop may call it. */
HotspotPolicy::Turn askRadio(HotspotPolicy::Ask what, bool yes = false) {
    std::lock_guard<std::mutex> g(radioLock);
    HotspotPolicy::Radio r;
    r.asleep = radioAsleep;
    r.ownUp = hotspotUp();
    r.keptUp = keepUp;
    r.ownerAsked = yes;
    r.phonesOnPage = HostHotspot::phonesOnPage();
    const HotspotPolicy::Turn t = HotspotPolicy::turn(what, r);
    if (t.asleep == r.asleep) return t;

    const uint32_t generation = ++radioGeneration;
    radioAsleep = t.asleep;
    /* A run that ends asleep leaves the interface down, and nothing at the
     * next start brings it up: start() finds wpa_supplicant answering and
     * skips bringUp(). This marker is how start() knows to wake it. */
    if (t.asleep) {
        leaveMark(RADIO_MARK);
    } else {
        ::unlink(RADIO_MARK);
    }
    /* Under the console's own network there is no station to bring up, and
     * nothing to touch: only the mark goes. */
    if (r.ownUp) {
        stationSettled = generation;
    } else {
        std::thread(stationFollows, t.asleep, generation).detach();
    }
    return t;
}

/* Waits until the last rest or wake has reached the interface: a scan or a
 * join asked for right behind a wake would find it still down. And until a
 * network being forgotten is, or the next one would go with it. A moment, ten
 * seconds at the most; never on the frame loop. */
void settle() {
    for (int i = 0; i < 100 && (stationSettled != radioGeneration || forgetting > 0); ++i) {
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
    }
}

/* The console's own network goes, if it is up -- or, when its script is just
 * starting it, as soon as it is -- and wpa_supplicant, which the script
 * starts again, gets a moment to answer before it is asked for anything.
 * That is seconds, so it is for a join's own thread and for a scan, which
 * blocks anyway: never for the frame loop.
 *
 * False when the network stays, because a phone has the page open and this
 * is not the owner's join. askRadio() has said the same before, and is not
 * enough: a hotspot whose script was still starting it was no hotspot yet
 * when it was asked (HostHotspot::yieldRadio()). */
bool takeRadio(const char* why, bool evenWithPhones) {
    switch (HostHotspot::yieldRadio(why, evenWithPhones)) {
        case HostHotspot::Yield::Kept: return false;
        case HostHotspot::Yield::NotUp: return true;
        case HostHotspot::Yield::Down: break;
    }
    for (int i = 0; i < 30 && backend == Backend::WpaSupplicant && !wpaAnswers(); ++i) {
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
    }
    return true;
}

/* A join that is not made says why. */
void sayJoinWaits(const char* why) {
    std::printf("[wifi] host: a join waits: %s\n", why);
    std::fflush(stdout);
}

void waitForPhonesToRead() {
    while (nowMs() < tellUntilMs.load()) std::this_thread::sleep_for(std::chrono::milliseconds(50));
}

constexpr const char* PHONES_HAVE_THE_RADIO = "phones are on the console's own network";

}   // namespace

void join(const std::string& ssid, const std::string& password) {
    begin();
    const bool yes = saidYes.exchange(false);
    const bool owner = yes || ownerAsked();
    if (!ready || backend == Backend::None || ssid.empty()) {
        /* Still coming up: join from a thread once it is, rather than drop
         * the request or hold the frame loop -- unless another join has been
         * asked for by then, or the network forgotten. */
        if (!ready && !ssid.empty()) {
            const uint32_t gen = ++joinGeneration;
            std::thread([gen, ssid, password, yes] {
                waitReady();
                if (!ready || backend == Backend::None || gen != joinGeneration) return;
                if (yes) saidYes = true;
                join(ssid, password);
            }).detach();
        }
        return;
    }
    /* The radio may be the console's own network for phones. One radio
     * cannot be both, so a join takes it -- one somebody said yes to always,
     * which is how the console is put on a network at all; any other only
     * while no phone has the page open, so a retry of the clock
     * does not throw a room out of its game (HotspotPolicy::turn()). Phones
     * find the console again on the network it joins, or on a new hotspot if
     * the join fails (HostHotspot::start()). A join that is not made says so in
     * the log. */
    const HotspotPolicy::Turn t = askRadio(HotspotPolicy::Ask::Join, yes);
    if (!t.go) {
        sayJoinWaits(t.asleep ? "the station is asleep, and waking it rejoins" : PHONES_HAVE_THE_RADIO);
        return;
    }
    /* Only the owner's join holds the station for STATION_BUSY_MS: a retry
     * is held only while it runs (joinState()), or the hotspot would wait
     * two minutes out of every five behind the clock's retries. */
    if (owner) lastAskMs = nowMs();
    {
        std::lock_guard<std::mutex> lock(stateMutex);
        if (joinState_ == JoinState::Joining && target == ssid) return;
        target = ssid;
    }
    if (!t.ownGoes && connectedTo(ssid)) {
        finish(joinGeneration, JoinState::Idle);
        return;
    }
    const uint32_t gen = ++joinGeneration;
    {
        std::lock_guard<std::mutex> lock(stateMutex);
        joinState_ = JoinState::Joining;
    }
    std::printf("[wifi] host: joining through %s\n", backendName());
    std::fflush(stdout);
    /* Joining from here on, which keeps a new hotspot from starting
     * (stationBusy()); the caller is the frame loop, so everything that waits
     * is this thread's. It asks for the radio even when no hotspot was up a
     * moment ago: one whose script was just starting takes no notice of the
     * join, and would stop the wpa_supplicant it is about to use. Refused the
     * radio, the firmware's retry has failed, and is made again in its time. */
    std::thread([gen, ssid, password, yes] {
        if (yes) waitForPhonesToRead();
        if (!takeRadio(yes ? "a network is being joined" : "the saved network is being tried", yes)) {
            sayJoinWaits(PHONES_HAVE_THE_RADIO);
            finish(gen, JoinState::Failed);
            return;
        }
        settle();
        if (gen != joinGeneration) return;   // superseded by a newer join, or forgotten, meanwhile
        if (backend == Backend::NetworkManager) {
            joinWithNetworkManager(gen, ssid, password);
        } else {
            joinWithWpaSupplicant(gen, ssid, password, yes);
        }
    }).detach();
}

namespace {

int scanNow(ScanEntry* out, int capacity);

/* Copies the cache into `out`. */
int fromCache(ScanEntry* out, int capacity) {
    std::lock_guard<std::mutex> lock(stateMutex);
    int n = 0;
    for (const ScanEntry& e : scanCache) {
        if (n >= capacity) break;
        out[n++] = e;
    }
    return n;
}

void keep(const ScanEntry* found, int n) {
    std::lock_guard<std::mutex> lock(stateMutex);
    scanCache.assign(found, found + n);
}

}   // namespace

int scan(ScanEntry* out, int capacity) {
    begin();
    lastAskMs = nowMs();
    lastScanMs = nowMs();
    waitReady();   // a scan blocks anyway; the firmware shows "Scanning..." first
    if (backend == Backend::None || capacity <= 0) return 0;
    /* The radio may be the console's own network. With phones on it, the
     * list is the one read just before it went up, rather than take the
     * radio from a room mid-game to look; with nobody on it, the screen is
     * the owner's and the radio is theirs to scan with. */
    if (!askRadio(HotspotPolicy::Ask::Scan).go || !takeRadio("the Wi-Fi screen is scanning", false)) {
        const int n = fromCache(out, capacity);
        std::printf("[wifi] host: scan from the list read before the console's own network: %d\n", n);
        std::fflush(stdout);
        return n;
    }
    settle();
    const int n = scanNow(out, capacity);
    keep(out, n);
    return n;
}

void rememberNetworks() {
    begin();
    waitReady();
    if (backend == Backend::None || hotspotUp()) return;
    settle();   // HostHotspot::start() woke the station for this
    std::vector<ScanEntry> found(32);
    const int n = scanNow(found.data(), static_cast<int>(found.size()));
    keep(found.data(), n);
}

bool radioReady() {
    begin();
    return ready;
}

namespace {

int scanNow(ScanEntry* out, int capacity) {
    int n = 0;
    if (backend == Backend::NetworkManager) {
        std::string text;
        if (run({"nmcli", "-t", "-f", "SSID,SIGNAL,SECURITY,CHAN,BSSID", "device", "wifi", "list",
                 "ifname", iface, "--rescan", "yes"},
                15000, &text) != 0) {
            return 0;
        }
        for (const std::string& line : lines(text)) {
            const auto f = terseFields(line);
            if (f.size() < 5 || n >= capacity) continue;
            ScanEntry& e = out[n++];
            e.ssid = f[0];
            e.rssi = percentToDbm(std::atoi(f[1].c_str()));
            e.secured = !f[2].empty() && f[2] != "--";
            e.channel = std::atoi(f[3].c_str());
            e.bssid = f[4];
        }
        return n;
    }

    reviveRadio();
    run({"wpa_cli", "-i", iface, "scan"}, 5000, nullptr);
    std::string text;
    /* Results arrive a few seconds after the request; poll rather than
     * guess, and stop as soon as there is something to show. */
    for (int i = 0; i < 10; ++i) {
        std::this_thread::sleep_for(std::chrono::milliseconds(500));
        text.clear();
        run({"wpa_cli", "-i", iface, "scan_results"}, 5000, &text);
        if (lines(text).size() > 1 && i >= 5) break;
    }
    bool header = true;
    for (const std::string& line : lines(text)) {
        if (header) {   // "bssid / frequency / signal level / flags / ssid"
            header = false;
            continue;
        }
        std::stringstream fields(line);
        std::string bssid, freq, signal, flags, ssid;
        if (!std::getline(fields, bssid, '\t') || !std::getline(fields, freq, '\t') ||
            !std::getline(fields, signal, '\t') || !std::getline(fields, flags, '\t')) {
            continue;
        }
        std::getline(fields, ssid);
        if (n >= capacity) break;
        ScanEntry& e = out[n++];
        e.ssid = ssid;
        e.rssi = std::atoi(signal.c_str());
        e.secured = flags.find("WPA") != std::string::npos ||
                    flags.find("RSN") != std::string::npos ||
                    flags.find("WEP") != std::string::npos ||
                    flags.find("SAE") != std::string::npos;
        e.channel = channelOf(std::atoi(freq.c_str()));
        e.bssid = bssid;
    }
    std::printf("[wifi] host: scan found %d\n", n);
    std::fflush(stdout);
    return n;
}

}   // namespace

const char* backendName() {
    switch (backend) {
        case Backend::NetworkManager: return "NetworkManager";
        case Backend::WpaSupplicant: return "wpa_supplicant";
        default: return iface.empty() ? "none (no wireless interface)" : "none (no manager answers)";
    }
}

/* The radio is the console's own hotspot (host/rpizero2w's braino-hotspot
 * marks it): the station's work waits until it is a station again. */
bool hotspotUp() { return ::access(OWN_NETWORK_MARK, F_OK) == 0; }

bool stationBusy() {
    if (joinState() == JoinState::Joining || forgetting > 0) return true;
    return nowMs() - lastAskMs.load() < STATION_BUSY_MS;
}

void keepStationUp(bool on) { keepUp = on; }

void sleepRadio(bool asleep) {
    if (!ready || backend != Backend::WpaSupplicant || iface.empty()) return;
    askRadio(asleep ? HotspotPolicy::Ask::Rest : HotspotPolicy::Ask::Wake);
}

bool leavesWhenForgotten() { return ready && ownsRadio(); }

void ownerSaysYes() { saidYes = true; }

void tellFirst(uint32_t ms) { tellUntilMs = nowMs() + static_cast<int64_t>(ms); }

void forget() {
    begin();
    /* Nobody is choosing a network any more. What the Wi-Fi screen's last use
     * holds the station for (stationBusy()) would keep phones waiting two
     * minutes for a network of the console's own. */
    lastAskMs = nowMs() - STATION_BUSY_MS;
    ++joinGeneration;   // a join under way ends where it next looks
    {
        std::lock_guard<std::mutex> lock(stateMutex);
        joinState_ = JoinState::Idle;
        target.clear();
    }
    if (ready && !ownsRadio()) return;
    ++forgetting;
    leaveMark(FORGET_MARK);   // this program may end before it is done
    {
        std::lock_guard<std::mutex> lock(stateMutex);
        const bool radio = current.radio;
        current = Link{};
        current.radio = radio;
    }
    std::thread([] {
        waitReady();
        waitForPhonesToRead();
        if (ownsRadio()) leaveNetwork();
        ++timesForgotten;
        --forgetting;
    }).detach();
}

void waitForgotten() {
    for (int i = 0; i < 50 && forgetting > 0; ++i) {
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
    }
}

}   // namespace HostWifiOs
