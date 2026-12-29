// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

/* Joining a Wi-Fi network while the radio is the console's own, and leaving
 * one for good: the two files that share the one radio, host/src/HostWifiOs.cpp
 * and HostHotspot.cpp, run as they are, over programs that only pretend.
 *
 * On a Raspberry Pi with no network saved, a join under the console's own is
 * how it is put on Wi-Fi at all, and every one failed there without a word
 * once the station had been put to rest first (issue 73). And Forget and Reset
 * device cleared Braino's own storage and no more: wpa_supplicant, which
 * outlives the program, kept the network and its password, and the setup said
 * "No network yet" on a console that was on it (issue 136).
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
 *   g++ -std=c++17 -O2 -Wall -Wextra -Werror -pthread -DGUME_HOST_TEST_HOOKS=1 '-DBRAINO_RUN_DIR="run"' '-DBRAINO_RESOLV_CONF="resolv"' -Ihost/src -Ihost/shim test/host/own_network_join_test.cpp host/src/HostWifiOs.cpp host/src/HostHotspot.cpp -o own_network_join_test && ./own_network_join_test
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
/* A card image's console, unless a case says it is a computer. */
std::atomic<HostConsole::Source> profileFrom{HostConsole::Source::Matched};
}

namespace HostConsole {
const Profile& detect() { return profile; }
Source source() { return profileFrom; }
}

bool Preferences::begin(const char*, bool, const char*) { return true; }
void Preferences::end() {}
bool Preferences::isKey(const char*) { return networkSaved; }
String Preferences::getString(const char*, const String& fallback) { return networkSaved ? String("home") : fallback; }

namespace {

/* ------------------------------------------------ the programs that pretend */

/* wpa_supplicant's one network is `wanted`, and `on` says it is to be on it:
 * it then is as soon as it can be, asked again or not, the way the real one
 * goes on trying. `far` puts the network out of reach; with `wrong` too it is
 * there and does not take the password. */
constexpr const char* WPA_CLI = R"sh(#!/bin/sh
PATH=/usr/bin:/bin
cd "@" || exit 1
shift 2
echo "wpa_cli $*" >>calls
[ -e wpa ] || { echo "Failed to connect"; exit 255; }
try() { [ -e on ] && [ -e link ] && [ -e wanted ] && [ ! -e far ] && cp wanted joined; }
case "$1" in
ping)
    n=0
    while [ -e starting ] && [ $n -lt 100 ]; do
        sleep 0.1
        n=$((n + 1))
    done
    echo PONG
    ;;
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
list_networks)
    printf 'network id / ssid / bssid / flags\n'
    [ -e wanted ] && printf '0\thome\tany\t[CURRENT]\n'
    exit 0
    ;;
remove_network) rm -f wanted joined; echo OK ;;
set_network) [ "$3" = ssid ] && echo "$4" >wanted; echo OK ;;
select_network | reconnect) : >on; try; echo OK ;;
disconnect) sleep 0.3; rm -f on joined; echo OK ;;
status)
    try
    [ -e wrong ] && { echo wpa_state=4WAY_HANDSHAKE; exit 0; }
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
    rm -f wpa joined wanted on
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

/* The join somebody said yes to on the Wi-Fi screen. */
void ownersJoin(int line) {
    HostWifiOs::ownerSaysYes();
    join(line);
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

/* What Forget and Reset device do: the name and the password go from the
 * settings, and the radio is told. */
void forget() {
    networkSaved = false;
    HostWifiOs::forget();
}

void expectNoNameServers(int line) {
    expect(count("resolv", "# lo") == 0, line, "the name servers it gave are gone");
    expect(count("resolv", "# eth0") == 1, line, "and another interface's are not");
}

/* The console is on no network, and nothing it was told of the last one is
 * left that could put it back on one: not now, and not two seconds on. (The
 * loopback's own address stays, whatever is asked of the pretend `ip`.) */
void expectForgotten(int line) {
    HostWifiOs::waitForgotten();
    expect(until([] { return HostWifiOs::link().radio; }), line, "the radio is there");
    for (int i = 0; i < 2; ++i) {
        expect(!HostWifiOs::link().associated, line, "the console is on no network");
        expect(!there("wanted") && !there("joined"), line, "and nothing holds the last one");
        std::this_thread::sleep_for(std::chrono::seconds(2));
    }
    expect(HostWifiOs::joinTarget().empty() && HostWifiOs::joinState() == HostWifiOs::JoinState::Idle, line,
           "and none is being joined");
    expectNoNameServers(line);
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
        HostWifiOs::ownerSaysYes();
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
    ownersJoin(__LINE__);
    expectJoined(__LINE__);
}

/* Phones are playing on the console's own network: the firmware's own retry
 * waits and says so. So does one in the Wi-Fi screen that nobody was asked
 * about, its Back to the saved network (issue 413); the one somebody said yes
 * to does not. */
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
    EXPECT(until([] { return count("log", "a join waits: phones are on the console's own network") == 2; }),
           "a join nobody said yes to waits, scan or no scan");
    EXPECT(HostHotspot::up() && count("script", "stopping") == 0, "and leaves them their network still");
    ownersJoin(__LINE__);
    expectJoined(__LINE__);
}

/* The phones were just told what to do: the network stays until they have
 * had the time to read it. */
void toldFirst() {
    ownNetwork(__LINE__);
    HostHotspot::notePhones(2);
    HostWifiOs::tellFirst(1500);
    ownersJoin(__LINE__);
    std::this_thread::sleep_for(std::chrono::milliseconds(900));
    EXPECT(HostHotspot::up() && count("script", "stopping") == 0, "the network is still there to read it on");
    expectJoined(__LINE__);
}

/* Why a join on the Wi-Fi screen failed. A network that never answers was not
 * found, and that is said before the screen stops waiting; one that answered
 * and let nobody on is not said to be missing. The clock's own retry has
 * nobody to tell, and goes on trying. */
void whyItFailed() {
    const auto queued = [](int n) {
        return until([n] { return count("log", "queued") == n; });
    };
    touch("far");
    ownersJoin(__LINE__);
    EXPECT(queued(1), "the join is under way");
    std::this_thread::sleep_for(std::chrono::seconds(1));
    EXPECT(HostWifiOs::joinState() == HostWifiOs::JoinState::Joining, "and goes on for a while");
    aheadS += 13;
    EXPECT(until([] { return HostWifiOs::joinState() != HostWifiOs::JoinState::Joining; }), "it ends");
    EXPECT(HostWifiOs::joinState() == HostWifiOs::JoinState::NoSuchNetwork, "and says the network was not found");
    touch("wrong");
    ownersJoin(__LINE__);
    EXPECT(queued(2), "the next is under way");
    std::this_thread::sleep_for(std::chrono::seconds(1));
    aheadS += 13;
    EXPECT(until([] { return HostWifiOs::joinState() != HostWifiOs::JoinState::Joining; }), "it ends as well");
    EXPECT(HostWifiOs::joinState() == HostWifiOs::JoinState::Failed, "and does not say that this one is missing");
    drop("wrong");
    join(__LINE__);
    EXPECT(queued(3), "a retry is under way");
    aheadS += 13;
    std::this_thread::sleep_for(std::chrono::seconds(2));
    EXPECT(HostWifiOs::joinState() == HostWifiOs::JoinState::Joining, "and is given its whole time");
}

/* Forgetting from the Wi-Fi screen, which had scanned: phones are not kept
 * waiting two minutes for the console's own network. */
void forgottenAfterAScan() {
    networkSaved = true;
    join(__LINE__);
    expectJoined(__LINE__);
    EXPECT(scan() == 2 && HostWifiOs::stationBusy(), "the Wi-Fi screen holds the station");
    forget();
    HostWifiOs::waitForgotten();
    EXPECT(!HostWifiOs::stationBusy(), "forgotten, nothing holds it");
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
        ownersJoin(__LINE__);   // and lets the script go on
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

/* The console on a network, and told to forget it. What it says follows at
 * once, the radio a moment later, and phones then get a network of its own. */
void forgottenWhileJoined() {
    networkSaved = true;
    join(__LINE__);
    expectJoined(__LINE__);
    forget();
    EXPECT(!HostWifiOs::link().associated, "the console says at once that it is on none");
    EXPECT(HostWifiOs::stationBusy(), "and no network of its own is made in the middle of it");
    EXPECT(there("run/forgetting"), "a start in the middle of it would know");
    expectForgotten(__LINE__);
    EXPECT(!there("run/forgetting"), "and one after it has nothing to do");
    EXPECT(count("calls", "ip addr flush dev lo") > 0, "the address it was given is gone too");
    EXPECT(!HostWifiOs::stationBusy(), "phones need not wait");
    ownNetwork(__LINE__);
}

/* A network the console is still trying to join, out of reach just now: what
 * is left of a join the Wi-Fi screen has given up on. It comes into reach a
 * moment later, and nothing takes the console there. */
void forgottenWhileJoining() {
    touch("far");
    join(__LINE__);
    EXPECT(until([] { return count("log", "join network 0 queued") == 1; }), "the join is under way");
    EXPECT(HostWifiOs::joinState() == HostWifiOs::JoinState::Joining, "and goes on");
    forget();
    EXPECT(HostWifiOs::joinState() == HostWifiOs::JoinState::Idle, "until it is given up on");
    HostWifiOs::waitForgotten();
    drop("far");
    expectForgotten(__LINE__);
}

/* Forgotten over the cable while the station sleeps: waking joins nothing. */
void forgottenAsleep() {
    networkSaved = true;
    join(__LINE__);
    expectJoined(__LINE__);
    rest();
    forget();
    HostWifiOs::waitForgotten();
    wake();
    EXPECT(until([] { return there("link"); }), "a wake brings the interface up");
    expectForgotten(__LINE__);
}

/* A network saved and out of reach, so the console has made its own and phones
 * are on it. Forgetting the saved one leaves them that, address and all, and
 * takes the name servers it gave; and a join afterwards works as ever. */
void forgottenUnderOwnNetwork() {
    networkSaved = true;
    ownNetwork(__LINE__);
    HostHotspot::notePhones(2);
    forget();
    HostWifiOs::waitForgotten();
    EXPECT(HostHotspot::up() && there("ap") && count("script", "stopping") == 0, "phones keep the console's own");
    EXPECT(count("calls", "flush") == 0, "and the console keeps its address on it");
    expectNoNameServers(__LINE__);
    HostHotspot::notePhones(0);
    wake();
    join(__LINE__);
    expectJoined(__LINE__);
}

/* The same while the script is still making it, too early for its mark. */
void forgottenWhileMade() {
    touch("hold");
    {
        Starter s;
        EXPECT(scriptStarts(), "the script starts");
        EXPECT(!HostWifiOs::hotspotUp(), "and has not said so yet");
        forget();
        std::this_thread::sleep_for(std::chrono::seconds(1));
        drop("hold");
        EXPECT(until([&] { return s.done.load(); }) && s.got.own, "the console's own network comes up");
    }
    HostWifiOs::waitForgotten();
    EXPECT(count("calls", "flush") == 0, "and has its address");
}

/* Forgotten, and a network chosen again right behind it: the forgetting does
 * not take the new one with it, however late it comes. */
void joinedRightAfter() {
    networkSaved = true;
    join(__LINE__);
    expectJoined(__LINE__);
    forget();
    join(__LINE__);
    expectJoined(__LINE__);
    std::this_thread::sleep_for(std::chrono::seconds(3));
    EXPECT(joined() && there("joined"), "and stays joined");
}

/* A join asked for before the radio is found is kept until it is; not when the
 * network has been forgotten meanwhile. */
void forgottenBeforeTheRadioIsFound() {
    HostWifiOs::join("home", "correct horse");
    forget();
    EXPECT(!HostWifiOs::radioReady(), "the radio is still being looked for");
    drop("starting");
    EXPECT(until([] { return HostWifiOs::radioReady(); }), "it is found");
    expectForgotten(__LINE__);
    EXPECT(count("calls", "add_network") == 0, "and no network was given to it");
}

/* A run of Braino that starts with nothing saved, and wpa_supplicant still on
 * the network an earlier one had joined: after a reset that ended first, or a
 * crash behind a join nobody had saved yet. */
void leftJoinedByAnEarlierRun() {
    EXPECT(count("log", "a network is left from an earlier run, and none is saved") == 1, "the log says so");
    expectForgotten(__LINE__);
    ownNetwork(__LINE__);
}

/* The same where the earlier run ended half way: wpa_supplicant holds nothing
 * any more, and the address and the name servers are still there. */
void leftHalfWayByAnEarlierRun() {
    EXPECT(count("calls", "ip addr flush dev lo") > 0, "the address is gone");
    EXPECT(!there("run/forgetting"), "and so is the mark");
    expectForgotten(__LINE__);
}

/* With that network saved it is the console's, as after any restart. */
void joinedByAnEarlierRunAndSaved() {
    EXPECT(until([] { return HostWifiOs::link().associated; }), "the console is on it from the start");
    EXPECT(count("calls", "remove_network") == 0 && count("calls", "flush") == 0, "and nothing was taken from it");
}

/* A computer's Wi-Fi is the system's: Braino gives up a join of its own there,
 * and leaves the network and everything else about it alone. */
void computerLeftAlone() {
    EXPECT(until([] { return HostWifiOs::link().associated; }), "the computer is on a network");
    forget();
    HostWifiOs::waitForgotten();
    std::this_thread::sleep_for(std::chrono::seconds(2));
    EXPECT(HostWifiOs::link().associated && there("joined"), "and still is");
    EXPECT(count("calls", "remove_network") == 0 && count("calls", "wpa_cli disconnect") == 0 &&
               count("calls", "flush") == 0 && count("resolv", "# lo") == 2,
           "nothing of it was touched");
}

/* The same, forgotten before Braino knows whose the radio is. */
void computerLeftAloneFromTheStart() {
    forget();
    EXPECT(!HostWifiOs::radioReady(), "the radio is still being looked for");
    drop("starting");
    computerLeftAlone();
}

/* What a case finds when it begins. */
enum class Begins : uint8_t {
    Fresh,
    OwnNetworkUp,      // an earlier run's own network still up
    Joined,            // wpa_supplicant on a network an earlier run joined, and none saved
    HalfForgotten,     // what an earlier run left of one it had begun to forget
    JoinedAndSaved,
    JoinedComputer,    // the same on a computer
    LookingForRadio,   // the radio not found yet
    LookingComputer,   // the same on a computer that is on a network
};

struct Case {
    const char* name;
    void (*run)();
    Begins begins = Begins::Fresh;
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
    {"phones told first, then the owner's join", toldFirst},
    {"why a join failed", whyItFailed},
    {"forgotten from the Wi-Fi screen", forgottenAfterAScan},
    {"a join while the own network is made", joinWhileMade},
    {"a retry while the own network is made, with a phone on the page", retryWhileMadeWithPhones},
    {"the owner's join while the own network is made, with a phone on the page", ownerWhileMadeWithPhones},
    {"a scan while the own network is made, with a phone on the page", scanWhileMadeWithPhones},
    {"the radio is known to be held while the own network is made", radioHeldWhileMade},
    {"rests and wakes one after another, join", lastAskWins},
    {"own network left up by an earlier run, join", leftUpByAnEarlierRun, Begins::OwnNetworkUp},
    {"phones served again later", servedAgainLater},
    {"no HDMI", neverWithoutHdmi},
    {"forgotten while joined", forgottenWhileJoined},
    {"forgotten while joining", forgottenWhileJoining},
    {"forgotten asleep, then woken", forgottenAsleep},
    {"forgotten under the console's own network", forgottenUnderOwnNetwork},
    {"forgotten while the own network is made", forgottenWhileMade},
    {"forgotten, and joined right after", joinedRightAfter},
    {"forgotten before the radio is found", forgottenBeforeTheRadioIsFound, Begins::LookingForRadio},
    {"on a network an earlier run joined, none saved", leftJoinedByAnEarlierRun, Begins::Joined},
    {"half way out of a network an earlier run joined", leftHalfWayByAnEarlierRun, Begins::HalfForgotten},
    {"on a network an earlier run joined, saved", joinedByAnEarlierRunAndSaved, Begins::JoinedAndSaved},
    {"a computer's own network", computerLeftAlone, Begins::JoinedComputer},
    {"a computer's own network, before the radio is found", computerLeftAloneFromTheStart, Begins::LookingComputer},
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
    /* As BusyBox's DHCP script writes it, a line marked with its interface. */
    std::ofstream("resolv") << "search lan # lo\nnameserver 127.0.0.2 # lo\nnameserver 127.0.0.3 # eth0\n";
    if (c.begins == Begins::OwnNetworkUp) {
        for (const char* state : {"run/hotspot", "ap"}) touch(state);
    }
    const bool computer = c.begins == Begins::JoinedComputer || c.begins == Begins::LookingComputer;
    const bool looking = c.begins == Begins::LookingForRadio || c.begins == Begins::LookingComputer;
    if (computer || c.begins == Begins::Joined || c.begins == Begins::JoinedAndSaved) {
        for (const char* state : {"wanted", "joined"}) std::ofstream(state) << "686f6d65\n";
        touch("on");
    }
    if (c.begins == Begins::HalfForgotten) touch("run/forgetting");
    if (looking) touch("starting");
    networkSaved = c.begins == Begins::JoinedAndSaved;
    if (computer) profileFrom = HostConsole::Source::Computer;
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
    if (!looking) {
        EXPECT(until([] { return HostWifiOs::radioReady(); }), "the radio is found");
    }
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
