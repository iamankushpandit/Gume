// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

/* Joining a Wi-Fi network while the radio is the console's own: the two files
 * that share the one radio, host/src/HostWifiOs.cpp and HostHotspot.cpp, run
 * as they are, over programs that only pretend (issue 73). On a Raspberry Pi
 * with no network saved this is how the console is put on Wi-Fi at all, and
 * every join failed there without a word once the station had been put to
 * rest first.
 *
 * wpa_cli, ip, iw and the image's braino-hotspot are small scripts here, and
 * what each would do to the radio is a file in the case's own folder: `link`
 * while the interface is up, `wpa` while wpa_supplicant answers, `joined`
 * while a network is, `ap` while phones have theirs. Nothing here depends on
 * the machine being quick: a script that has to be in the middle of its work
 * when something is asked is held there by a file, `hold`, and the clock the
 * files under test read goes at a tenth of its speed, so that a command a busy
 * machine holds up for some seconds is not given up on. Every case is a
 * process of its own, because the files under test start once and stay
 * started, and they run side by side, because most of each is waiting for a
 * radio.
 *
 * What it cannot show: a real radio's handshake, and how long a real Pi takes.
 *
 *   g++ -std=c++17 -O2 -Wall -Wextra -Werror -pthread -DGUME_HOST_TEST_HOOKS=1 '-DBRAINO_RUN_DIR="run"' -Ihost/src -Ihost/shim test/host/own_network_join_test.cpp host/src/HostWifiOs.cpp host/src/HostHotspot.cpp -o own_network_join_test && ./own_network_join_test
 */

#include <signal.h>
#include <sys/stat.h>
#include <sys/syscall.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

#include <atomic>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>
#include <thread>
#include <vector>

#include <Preferences.h>

#include "HostConsole.h"
#include "HostHotspot.h"
#include "HostWifiOs.h"
#include "HotspotPolicy.h"

/* ------------------------------------- the clock, slowed and moved on by hand */

namespace {
std::atomic<long> aheadS{0};
}

/* The files under test read std::chrono::steady_clock, which asks this. A
 * minute and a half of patience is then a line here, not a minute and a half.
 * They sleep in real time, which this does not touch. */
extern "C" int clock_gettime(clockid_t id, timespec* t) noexcept {
    constexpr long long SECOND_NS = 1000000000;
    constexpr long SLOWED = 10;
    const long rc = ::syscall(SYS_clock_gettime, id, t);
    if (rc == 0 && id == CLOCK_MONOTONIC) {
        const long left = t->tv_sec % SLOWED;
        t->tv_sec = t->tv_sec / SLOWED + aheadS.load();
        t->tv_nsec = (left * SECOND_NS + t->tv_nsec) / SLOWED;
    }
    return static_cast<int>(rc);
}

/* ------------------------------------ what the rest of the host would answer */

namespace {
std::atomic<bool> networkSaved{false};
HostConsole::Profile profile;
}

namespace HostConsole {
const Profile& detect() { return profile; }
}

bool Preferences::begin(const char*, bool, const char*) { return true; }
void Preferences::end() {}
bool Preferences::isKey(const char*) { return networkSaved; }
String Preferences::getString(const char*, const String& fallback) { return networkSaved ? String("home") : fallback; }

namespace {

/* ------------------------------------------------ the programs that pretend */

constexpr const char* WPA_CLI = R"sh(#!/bin/sh
PATH=/usr/bin:/bin
cd "@" || exit 1
shift 2
echo "wpa_cli $1" >>calls
[ -e wpa ] || { echo "Failed to connect"; exit 255; }
case "$1" in
ping) echo PONG ;;
scan_results)
    echo "bssid / frequency / signal level / flags / ssid"
    [ -e link ] || exit 0
    printf 'a\t2437\t-50\t[WPA2-PSK-CCMP][ESS]\thome\n'
    printf 'b\t2412\t-70\t[WPA2-PSK-CCMP][ESS]\tnext door\n'
    ;;
add_network)
    [ -e refuse ] && { echo FAIL; exit 1; }
    echo 0
    ;;
set_network) [ "$3" = ssid ] && echo "$4" >wanted; echo OK ;;
select_network | reconnect) [ -e link ] && [ -e wanted ] && cp wanted joined; echo OK ;;
disconnect) sleep 0.3; rm -f joined; echo OK ;;
status)
    [ -e link ] && [ -e joined ] || { echo wpa_state=DISCONNECTED; exit 0; }
    echo wpa_state=COMPLETED
    case "$(cat joined)" in 686f6d65 | 686F6D65) echo ssid=home ;; esac
    ;;
*) echo OK ;;
esac
)sh";

constexpr const char* IP = R"sh(#!/bin/sh
PATH=/usr/bin:/bin
cd "@" || exit 1
echo "ip $*" >>calls
case "$*" in
*down) rm -f link joined ;;
*up) : >link ;;
esac
)sh";

/* braino-hotspot, as far as the radio can tell: its start kills
 * wpa_supplicant and its stop starts it again. Held for ten seconds at most:
 * a join that waited for it would otherwise wait for ever. */
constexpr const char* HOTSPOT = R"sh(#!/bin/sh
PATH=/usr/bin:/bin
cd "@" || exit 1
held() {
    n=0
    while [ -e hold ] && [ $n -lt 100 ]; do
        sleep 0.1
        n=$((n + 1))
    done
}
case "$1" in
start)
    read -r PASS
    [ "${#PASS}" -ge 8 ] || exit 1
    echo starting >>script
    held
    : >run/hotspot
    rm -f wpa joined wanted
    sleep 0.5
    : >link
    : >ap
    echo started >>script
    ;;
stop)
    echo stopping >>script
    held
    sleep 0.5
    rm -f ap run/hotspot
    : >link
    : >wpa
    echo stopped >>script
    ;;
esac
)sh";

void put(const std::string& path, std::string text, const std::string& dir) {
    for (size_t at = text.find('@'); at != std::string::npos; at = text.find('@')) text.replace(at, 1, dir);
    std::ofstream(path) << text;
    ::chmod(path.c_str(), 0755);
}

/* --------------------------------------------------------- looking and waiting */

const char* caseName = "";
int failures = 0;

void expect(bool ok, int line, const char* what) {
    if (ok) return;
    ++failures;
    std::fprintf(stderr, "FAILED line %d (%s): %s\n", line, caseName, what);
}
#define EXPECT(cond, what) expect((cond), __LINE__, what)

bool there(const char* file) { return ::access(file, F_OK) == 0; }
void touch(const char* file) { std::ofstream(file) << ""; }
void drop(const char* file) { ::unlink(file); }

/* Lines of `file` with `text` in them. */
int count(const char* file, const std::string& text) {
    std::ifstream in(file);
    std::string line;
    int n = 0;
    while (std::getline(in, line)) n += line.find(text) != std::string::npos;
    return n;
}

/* Waits for something to become so. The limit is for a console where it never
 * does: no case waits this long when all is well. */
template <class Is>
bool until(Is is, int seconds = 120) {
    for (int i = 0; i < seconds * 20; ++i) {
        if (is()) return true;
        std::this_thread::sleep_for(std::chrono::milliseconds(50));
    }
    return is();
}

/* -------------------------------------------------- what the console does */

/* The phones' starter: HostHotspot::start() on a thread of its own, as
 * HostPhones runs it. */
struct Starter {
    std::atomic<bool> cancelled{false};
    std::atomic<bool> done{false};
    HostHotspot::Network got;
    std::thread thread;

    Starter() : thread([this] {
        got = HostHotspot::start(cancelled);
        done = true;
    }) {}
    ~Starter() { cancel(); }
    void cancel() {
        cancelled = true;
        if (thread.joinable()) thread.join();
    }
};

/* The console's own network, made. With a network saved it is waited for
 * first, unless the console has already waited (`waited`). */
void ownNetwork(int line, bool waited = false) {
    Starter s;
    if (networkSaved && !waited) {
        expect(until([] { return count("log", "waiting up to") > 0; }), line, "a saved network is waited for");
        expect(!HostHotspot::up() && !there("script"), line, "and no other is made meanwhile");
        aheadS += HotspotPolicy::JOIN_GRACE_MS / 1000 + 1;
    }
    expect(until([&] { return s.done.load(); }), line, "the console's own network comes up");
    expect(s.got.own && HostHotspot::up() && there("ap"), line, "phones have the console's own network");
}

/* The script has begun to make the console's own network. */
bool scriptStarts() {
    return until([] { return count("script", "starting") > 0; });
}

/* The firmware's rest between its jobs, and the wake before the next one. */
void rest() {
    HostWifiOs::sleepRadio(true);
    EXPECT(until([] { return !there("link"); }), "a rest puts the interface down");
}
void wake() { HostWifiOs::sleepRadio(false); }

int scan() {
    HostWifiOs::ScanEntry found[8];
    return HostWifiOs::scan(found, 8);
}

/* A join, asked for on the frame loop: it comes back while the script that
 * stops the console's own network is still at it. */
void join(int line) {
    const int stopped = count("script", "stopped");
    touch("hold");
    HostWifiOs::join("home", "correct horse");
    expect(count("script", "stopped") == stopped, line, "a join comes back before the script has stopped");
    drop("hold");
}

bool joined() {
    const HostWifiOs::Link l = HostWifiOs::link();
    return !HostHotspot::up() && !HostWifiOs::hotspotUp() && l.associated && l.ssid == "home" &&
           HostWifiOs::joinState() == HostWifiOs::JoinState::Idle;
}

void expectJoined(int line) {
    expect(until(joined), line, "the network is joined");
    expect(!there("run/sleep-wifi-off"), line, "no mark says the station is asleep");
}

/* ------------------------------------------------------------- the cases */

/* A station at rest when the console's own network goes up, and then woken to
 * join. With a scan first there is a phone on the page, as when the phone is
 * the remote: the list is the one read before the network went up, and the
 * join is the owner's and takes the radio all the same. */
void restedThenJoined(bool saved, bool scanned) {
    networkSaved = saved;
    rest();
    ownNetwork(__LINE__);
    EXPECT(!there("run/sleep-wifi-off"), "no station is asleep under the console's own network");
    if (scanned) HostHotspot::notePhones(1);
    wake();
    if (scanned) {
        EXPECT(scan() == 2, "the networks seen before the console's own went up are listed");
        EXPECT(HostHotspot::up(), "a scan leaves the phones their network");
    }
    join(__LINE__);
    expectJoined(__LINE__);
}

/* The issue as it was reported. Nothing saved: somebody scans and leaves
 * without joining, the firmware rests the station, two minutes later the
 * console's own network is back, and then they come to join. */
void scannedAndLeft() {
    ownNetwork(__LINE__);
    wake();
    EXPECT(scan() == 2, "a scan with nobody on the page takes the radio and lists");
    EXPECT(!HostHotspot::up() && count("script", "stopped") == 1, "for that the console's own network went");
    rest();
    aheadS += 121;
    ownNetwork(__LINE__);
    wake();
    EXPECT(scan() == 2, "the next scan lists as well");
    join(__LINE__);
    expectJoined(__LINE__);
}

/* A network saved and out of reach: the firmware's retry takes the radio and
 * fails, the station rests, the console's own network comes back at once
 * because the wait for the saved one is over, and the next retry joins. */
void savedAndRetried() {
    networkSaved = true;
    ownNetwork(__LINE__);
    touch("refuse");
    wake();
    join(__LINE__);
    EXPECT(until([] { return HostWifiOs::joinState() == HostWifiOs::JoinState::Failed; }), "the retry fails");
    EXPECT(count("log", "the join stops here") == 1, "and the log says so");
    EXPECT(!HostHotspot::up(), "and had taken the radio");
    rest();
    ownNetwork(__LINE__, true);
    drop("refuse");
    wake();
    join(__LINE__);
    expectJoined(__LINE__);
}

/* The firmware asks for a rest while the console's own network is being made:
 * the station is up for it, and its interface does not go down under it. */
void restedWhileMade() {
    {
        Starter s;
        EXPECT(until([] { return count("calls", "wpa_cli scan") > 0; }), "the networks around are read first");
        while (!s.done) {
            HostWifiOs::sleepRadio(true);
            std::this_thread::sleep_for(std::chrono::milliseconds(100));
        }
        EXPECT(s.got.own, "the console's own network comes up");
    }
    EXPECT(count("calls", "down") == 0, "the interface was never put down under it");
    HostHotspot::notePhones(1);
    wake();
    EXPECT(scan() == 2, "the networks seen before it went up are listed");
    join(__LINE__);
    expectJoined(__LINE__);
}

/* Phones are playing on the console's own network: the firmware's own retry
 * waits and says so, and the owner's join, after a scan, does not. */
void retryWithPhones() {
    ownNetwork(__LINE__);
    HostHotspot::notePhones(3);
    HostWifiOs::sleepRadio(true);   // refused: there is no station to rest
    wake();
    join(__LINE__);
    EXPECT(until([] { return count("log", "a join waits: phones are on the console's own network") == 1; }),
           "a retry waits while phones play");
    EXPECT(HostHotspot::up() && count("script", "stopping") == 0, "and leaves them their network");
    EXPECT(scan() == 2, "the owner sees what is around");
    join(__LINE__);
    expectJoined(__LINE__);
}

/* A join asked for while the script is starting the console's own network, too
 * early for its mark: the script stops the wpa_supplicant the join is about to
 * use, so the join waits for it and then takes the radio back. */
void joinWhileMade() {
    touch("hold");
    {
        Starter s;
        EXPECT(scriptStarts(), "the script starts");
        EXPECT(!HostWifiOs::hotspotUp(), "and has not said so yet");
        join(__LINE__);   // and lets the script go on
        EXPECT(until([&] { return s.done.load(); }), "the starter comes back");
    }
    expectJoined(__LINE__);
}

/* The same moment with a phone's page open. The firmware's retry was let go
 * ahead because there was no network yet for a phone to be on; once the
 * script is done there is, and the retry gives way as it does to any other
 * phone on the page. */
void retryWhileMadeWithPhones() {
    touch("hold");
    {
        Starter s;
        EXPECT(scriptStarts(), "the script starts");
        HostHotspot::notePhones(1);
        HostWifiOs::join("home", "correct horse");
        EXPECT(HostWifiOs::joinState() == HostWifiOs::JoinState::Joining, "the retry is under way");
        drop("hold");
        EXPECT(until([&] { return s.done.load(); }) && s.got.own, "the console's own network comes up");
    }
    EXPECT(until([] { return HostWifiOs::joinState() != HostWifiOs::JoinState::Joining; }), "the retry ends");
    EXPECT(HostWifiOs::joinState() == HostWifiOs::JoinState::Failed, "as one that failed");
    EXPECT(HostHotspot::up() && count("script", "stopping") == 0, "and the phone keeps its network");
    EXPECT(count("log", "a join waits: phones are on the console's own network") == 1, "and the log says why");
}

/* The same moment again, and it is the owner who joins: after a scan, and
 * after two minutes of putting in a password with a d-pad, which is how long
 * the console waits for them before it makes a network. Theirs takes the
 * radio, whoever has the page open. */
void ownerWhileMadeWithPhones() {
    EXPECT(scan() == 2, "the owner sees what is around");
    aheadS += 121;
    touch("hold");
    {
        Starter s;
        EXPECT(scriptStarts(), "the script starts");
        HostHotspot::notePhones(1);
        join(__LINE__);   // and lets the script go on
        EXPECT(until([&] { return s.done.load(); }), "the starter comes back");
    }
    expectJoined(__LINE__);
}

/* And a scan: it waits for the script like a join, and then leaves a phone
 * its network and lists what was seen before that went up. */
void scanWhileMadeWithPhones() {
    touch("hold");
    Starter s;
    EXPECT(scriptStarts(), "the script starts");
    HostHotspot::notePhones(1);
    std::thread goOn([] {
        until([] { return HostWifiOs::stationBusy(); });   // the scan has been asked for
        std::this_thread::sleep_for(std::chrono::milliseconds(500));
        drop("hold");
    });
    EXPECT(scan() == 2, "the networks seen before are listed");
    goOn.join();
    EXPECT(until([&] { return s.done.load(); }) && s.got.own, "the console's own network comes up");
    EXPECT(HostHotspot::up() && count("script", "stopping") == 0, "and the phone keeps it");
}

/* What the Wi-Fi screen asks before a join, to know how long to wait for one:
 * whether there is a network of the console's own to stop first. */
void radioHeldWhileMade() {
    EXPECT(!HostHotspot::holdsRadio(), "there is nothing to stop at first");
    touch("hold");
    {
        Starter s;
        EXPECT(scriptStarts(), "the script starts");
        EXPECT(!HostHotspot::up() && !HostWifiOs::hotspotUp(), "and has not said so yet");
        EXPECT(HostHotspot::holdsRadio(), "a join has it to stop already");
        drop("hold");
        EXPECT(until([&] { return s.done.load(); }) && s.got.own, "the console's own network comes up");
    }
    EXPECT(HostHotspot::holdsRadio(), "and a join has that to stop");
    join(__LINE__);
    expectJoined(__LINE__);
    EXPECT(!HostHotspot::holdsRadio(), "and the next one has nothing to");
}

/* Rests and wakes asked for faster than the radio can follow: it ends where
 * the last one said, awake, and no earlier one arrives late. */
void lastAskWins() {
    for (int i = 0; i < 5; ++i) {
        HostWifiOs::sleepRadio(true);
        std::this_thread::sleep_for(std::chrono::milliseconds(20));
        HostWifiOs::sleepRadio(false);
        std::this_thread::sleep_for(std::chrono::milliseconds(20));
    }
    join(__LINE__);
    expectJoined(__LINE__);
    std::this_thread::sleep_for(std::chrono::seconds(2));
    EXPECT(there("link") && joined(), "and it stays joined");
}

/* A run of Braino ended with its own network up, so its mark is still there
 * when the next one starts and has wpa_supplicant running again. The saved
 * network is joined, and stays joined: the console does not take it for its
 * own and leave it again. */
void leftUpByAnEarlierRun() {
    networkSaved = true;
    EXPECT(HostWifiOs::hotspotUp(), "the earlier run's mark is there");
    EXPECT(!HostHotspot::up() && HostHotspot::holdsRadio(), "so a join has it to stop, though this run made none");
    join(__LINE__);
    expectJoined(__LINE__);
    Starter s;
    EXPECT(until([&] { return s.done.load(); }), "phones are given a network");
    s.cancel();
    EXPECT(!s.got.own && count("script", "starting") == 0, "and it is the one that was joined");
}

/* Phones stop being served and are served again later: the saved network gets
 * its whole minute and a half again, not what was left of the last one. */
void servedAgainLater() {
    networkSaved = true;
    {
        Starter s;
        EXPECT(until([] { return count("log", "waiting up to") == 1; }), "a saved network is waited for");
    }
    HostHotspot::stop();
    aheadS += HotspotPolicy::JOIN_GRACE_MS / 1000 + 10;
    Starter again;
    EXPECT(until([] { return count("log", "waiting up to") == 2 || HostHotspot::up(); }),
           "phones are served again");
    EXPECT(count("log", "waiting up to") == 2, "a saved network is waited for again");
    EXPECT(!HostHotspot::up() && count("script", "starting") == 0, "and no other is made at once");
}

/* No HDMI, no script, or a radio that cannot: the console never makes one,
 * however long it goes without a network. */
void neverWithoutHdmi() {
    EXPECT(HostHotspot::available(), "HDMI, a radio that can, and the script: this console may");
    profile.hotspot = false;
    EXPECT(!HostHotspot::available(), "not with a radio that cannot");
    profile.hotspot = true;
    ::chmod("hotspot", 0644);
    EXPECT(!HostHotspot::available(), "not without the script");
    ::chmod("hotspot", 0755);
    HostHotspot::offer(false);
    EXPECT(!HostHotspot::available(), "not without HDMI");
    Starter s;
    std::this_thread::sleep_for(std::chrono::milliseconds(700));
    for (int i = 0; i < 4; ++i) {
        aheadS += HotspotPolicy::JOIN_GRACE_MS / 1000;
        std::this_thread::sleep_for(std::chrono::milliseconds(700));
    }
    EXPECT(until([&] { return s.done.load(); }), "phones are told of whatever network there is");
    EXPECT(!s.got.own && !there("script"), "and none was made for them");
}

struct Case {
    const char* name;
    void (*run)();
    bool leftUp = false;   // begins with an earlier run's own network still up
};

const Case CASES[] = {
    {"rested, own network, join; none saved", [] { restedThenJoined(false, false); }},
    {"rested, own network, scan, join; none saved", [] { restedThenJoined(false, true); }},
    {"rested, own network, join; one saved", [] { restedThenJoined(true, false); }},
    {"rested, own network, scan, join; one saved", [] { restedThenJoined(true, true); }},
    {"scanned and left, rested, own network, join", scannedAndLeft},
    {"saved network retried, rested, own network, join", savedAndRetried},
    {"rested while the own network is made, join", restedWhileMade},
    {"a retry with phones playing, then the owner's join", retryWithPhones},
    {"a join while the own network is made", joinWhileMade},
    {"a retry while the own network is made, with a phone on the page", retryWhileMadeWithPhones},
    {"the owner's join while the own network is made, with a phone on the page", ownerWhileMadeWithPhones},
    {"a scan while the own network is made, with a phone on the page", scanWhileMadeWithPhones},
    {"the radio is known to be held while the own network is made", radioHeldWhileMade},
    {"rests and wakes one after another, join", lastAskWins},
    {"own network left up by an earlier run, join", leftUpByAnEarlierRun, true},
    {"phones served again later", servedAgainLater},
    {"no HDMI", neverWithoutHdmi},
};

/* One case, in a process and a folder of its own. */
int runCase(const Case& c, const std::string& dir) {
    caseName = c.name;
    ::setpgid(0, 0);   // so that its scripts can be ended with it
    ::alarm(600);      // a case that hangs fails, and does not hang the rest
    if (::chdir(dir.c_str()) != 0) return 1;
    ::mkdir("bin", 0755);
    ::mkdir("run", 0755);
    put("bin/wpa_cli", WPA_CLI, dir);
    put("bin/ip", IP, dir);
    put("bin/iw", "#!/bin/sh\nexit 0\n", dir);
    put("hotspot", HOTSPOT, dir);
    for (const char* state : {"wpa", "link", "calls"}) touch(state);
    if (c.leftUp) {
        for (const char* state : {"run/hotspot", "ap"}) touch(state);
    }
    ::setenv("PATH", (dir + "/bin").c_str(), 1);
    ::setenv("BRAINO_WIFI_IFACE", "lo", 1);
    ::setenv("BRAINO_HOTSPOT_SCRIPT", (dir + "/hotspot").c_str(), 1);
    if (!std::freopen("log", "w", stdout)) return 1;

    const auto before = std::chrono::steady_clock::now();
    aheadS += 1000;
    EXPECT(std::chrono::steady_clock::now() - before > std::chrono::seconds(999), "this test can move the clock");

    profile.hotspot = true;
    profile.wifi = HostConsole::Wifi::OnDemand;
    profile.display = HostConsole::Display::Hdmi;
    HostHotspot::offer(true);
    EXPECT(until([] { return HostWifiOs::radioReady(); }), "the radio is found");
    c.run();
    std::fflush(stdout);
    return failures ? 1 : 0;
}

/* What a case that failed leaves: what the console said, what it asked of the
 * radio and what the script did. A line repeated at once is shown once. */
void show(const std::string& dir) {
    for (const char* file : {"log", "calls", "script"}) {
        std::printf("  %s:\n", file);
        std::ifstream in(dir + "/" + file);
        std::string line, last;
        while (std::getline(in, line)) {
            if (line != last) std::printf("    %s\n", line.c_str());
            last = line;
        }
    }
}

}   // namespace

int main() {
    namespace fs = std::filesystem;
    struct Running {
        const Case* c;
        std::string dir;
        pid_t pid;
    };
    std::vector<Running> all;
    for (const Case& c : CASES) {
        std::string dir = (fs::temp_directory_path() / "braino-own-network-XXXXXX").string();
        if (!::mkdtemp(&dir[0])) {
            std::printf("FAILED: no temporary folder\n");
            return 1;
        }
        const pid_t pid = ::fork();
        if (pid == 0) ::_exit(runCase(c, dir));   // _exit: its threads are still running
        all.push_back({&c, dir, pid});
    }
    int failed = 0;
    for (const Running& r : all) {
        int status = 0;
        const bool ended = r.pid > 0 && ::waitpid(r.pid, &status, 0) == r.pid;
        const bool ok = ended && WIFEXITED(status) && WEXITSTATUS(status) == 0;
        std::printf("%s: %s\n", ok ? "ok" : "FAILED", r.c->name);
        if (!ok) {
            ++failed;
            show(r.dir);
        }
        if (r.pid > 0) ::kill(-r.pid, SIGKILL);
        std::error_code ignored;
        fs::remove_all(r.dir, ignored);
    }
    if (failed) {
        std::printf("own_network_join_test: %d of %d cases failed\n", failed, static_cast<int>(all.size()));
        return 1;
    }
    std::printf("own_network_join_test: all passed\n");
    return 0;
}
