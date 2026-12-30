// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

/* The Linux host's answer to HearNearby (src/hal/HearNearby.h): the radio is
 * the console's own and nothing is in the way. The Android build replaces
 * this file with host/android/src/HostHearNearbyAndroid.cpp.
 *
 * In a test build BRAINO_HEAR names a file that says what a tablet would:
 * "permission", "location" or "kind" for what is in the way, anything else or
 * no file for nothing. So the screens that say it are walked in CI
 * (tools/walk_consoles_test.py), where there is no Android to switch off. */

#include "hal/HearNearby.h"

#include "HostHearWords.h"
#include "HostTestEnv.h"

#include <cstdio>
#include <cstring>

namespace {

void tell(const char* what) {
    std::printf("[hear] %s\n", what);
    std::fflush(stdout);
}

const char* standIn() {
    static const char* const path = [] {
        const char* p = HostTestEnv::get("BRAINO_HEAR");
        if (p) tell("a stand-in for Android answers");
        return p;
    }();
    return path;
}

HearNearby::Facts look() {
    HearNearby::Facts f;
    if (standIn() == nullptr) return f;
    f.asks = f.pauses = true;
    char says[16] = {};
    if (std::FILE* file = std::fopen(standIn(), "r")) {
        if (std::fscanf(file, "%15s", says) != 1) says[0] = '\0';
        std::fclose(file);
    }
    f.permission = std::strcmp(says, "permission") != 0;
    f.missingKind = std::strcmp(says, "kind") == 0;
    f.locationOn = !f.missingKind && std::strcmp(says, "location") != 0;
    return f;
}

}   // namespace

HearNearby::Can HearNearby::now() { return decide(look()); }
bool HearNearby::mayListenNow() { return mayListen(look()); }

const char* HearNearby::words(Words w) {
    return standIn() ? HostHearWords::of(w, now()) : "";
}

void HearNearby::switchedOn() {
    if (now() == Can::NoPermission) tell("asked for the permission");
}

void HearNearby::fix() {
    const Can can = now();
    if (can == Can::Hear) return;
    tell(can == Can::NoPermission ? "asked for the permission" : "opened the location page");
}
