// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

// Host-side test of whether a console may listen for others, and why not
// (src/hal/HearNearby.h, issue 437), and of what is done about its scan. The
// second half runs those decisions against a stand-in for Android 9's
// Bluetooth service as it is on the Meta Portal+: it pauses a scan while
// location or the screen is off, says nothing about it, and cleans up after
// an app that dies only among the scans that are running.
//
// From the repository root:
//   g++ -std=c++17 -Wall -Wextra -Isrc test/host/hear_nearby_test.cpp -o /tmp/hear_nearby && /tmp/hear_nearby

#include <cstdio>
#include <set>

#include "hal/HearNearby.h"

#define CHECK(cond)                                                     \
    do {                                                                \
        ++checks;                                                       \
        if (!(cond)) {                                                  \
            std::printf("FAILED line %d: %s\n", __LINE__, #cond);       \
            ++failures;                                                 \
        }                                                               \
    } while (0)

static int checks = 0;
static int failures = 0;

using HearNearby::Can;
using HearNearby::decide;
using HearNearby::Facts;
using HearNearby::mayListen;
using HearNearby::Step;

struct Android {
    bool location = true;
    bool screen = true;
    bool permission = true;
    bool answers = true;        // false: a call to the service fails
    int nextId = 1, started = 0, stopped = 0;
    std::set<int> running, paused;

    void settle() {
        if (location && screen) {
            running.insert(paused.begin(), paused.end());
            paused.clear();
        } else {
            paused.insert(running.begin(), running.end());
            running.clear();
        }
    }
    int start() {
        if (!answers) return 0;
        ++started;
        running.insert(nextId);
        settle();
        return nextId++;
    }
    bool stop(int id) {
        if (!answers) return false;
        ++stopped;
        running.erase(id);
        paused.erase(id);
        return true;
    }
    void died(int id) { running.erase(id); }      // never looks among the paused
    Facts facts() const {
        Facts f;
        f.asks = f.pauses = true;
        f.permission = permission;
        f.locationOn = location;
        f.screenOn = screen;
        return f;
    }
    size_t held() const { return running.size() + paused.size(); }
};

/* Braino, asking once a frame, as BleScan does. */
struct Braino {
    Android& a;
    bool wanted = true;
    int scan = 0;
    void frame() {
        a.settle();
        switch (HearNearby::next(wanted, mayListen(a.facts()), scan != 0)) {
            case Step::Start: scan = a.start(); break;
            case Step::Stop: if (a.stop(scan)) scan = 0; break;
            case Step::Stay: break;
        }
    }
    void killed() {
        a.died(scan);
        scan = 0;
    }
    bool hears() const { return a.permission && a.running.count(scan) != 0; }
};

int main() {
    // A board, and Linux: nothing is ever in the way.
    CHECK(decide(Facts{}) == Can::Hear && mayListen(Facts{}));

    // Every case of a platform that asks for location.
    for (int bits = 0; bits < 16; ++bits) {
        Facts f;
        f.asks = true;
        f.permission = bits & 1;
        f.locationOn = bits & 2;
        f.missingKind = bits & 4;
        f.heardLately = bits & 8;
        const Can want = !f.permission                     ? Can::NoPermission
                         : f.locationOn || f.heardLately ? Can::Hear
                         : f.missingKind                 ? Can::MissingKind
                                                         : Can::LocationOff;
        CHECK(decide(f) == want);
        CHECK(mayListen(f));                      // an Android that pauses nothing keeps its scan
        f.pauses = true;
        CHECK(mayListen(f) == (want == Can::Hear));
        f.screenOn = false;
        CHECK(!mayListen(f));
        CHECK(decide(f) == want);                 // a dark screen is no reason to tell anybody
    }

    // Location off: the stop arrives, nothing is left, and it hears again by
    // itself once location is on. The same for the permission and the screen.
    Android a;
    Braino b{a};
    b.frame();
    CHECK(b.hears() && a.started == 1);
    for (bool Android::*what : {&Android::location, &Android::permission, &Android::screen}) {
        const int before = a.stopped;
        a.*what = false;
        for (int i = 0; i < 5; ++i) b.frame();
        CHECK(a.stopped == before + 1 && a.held() == 0 && !b.hears());
        a.*what = true;
        b.frame();
        CHECK(b.hears() && a.held() == 1);
    }

    // Killed and started again, over and over, under a dark screen and with
    // location off, as an install does: nothing is left behind.
    for (int i = 0; i < 20; ++i) {
        a.screen = (i % 3) != 0;
        a.location = (i % 4) != 0;
        b.frame();
        b.killed();
        b.frame();
        CHECK(a.held() <= 1);
    }
    a.screen = a.location = true;
    b.frame();
    CHECK(b.hears() && a.held() == 1);

    // A stop that fails is said again until it arrives.
    a.answers = false;
    a.location = false;
    b.frame();
    CHECK(b.scan != 0 && a.held() == 1);
    a.answers = true;
    b.frame();
    CHECK(b.scan == 0 && a.held() == 0);

    // Nearby switched off stops it too, whatever else is so.
    a.location = true;
    b.frame();
    b.wanted = false;
    b.frame();
    b.frame();
    CHECK(a.held() == 0);

    std::printf("%d checks, %d failures\n", checks, failures);
    return failures == 0 ? 0 : 1;
}
