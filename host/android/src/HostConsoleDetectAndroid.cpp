// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

/* Finding this device's console profile, on Android (host/src/HostConsole.h).
 * Replaces host/src/HostConsoleDetect.cpp, which reads the device tree and
 * /etc/braino/consoles -- neither of which an Android app has.
 *
 * The profiles are the .conf files in host/android/consoles/, compiled into the library
 * (BrainoAndroidConsoles.h, written by CMakeLists.txt), and the device says
 * what it is through two system properties (AndroidConsoleMatch.h). A device
 * no profile names is a tablet like any other: every control, every kind of
 * play, cards watched -- the answer every Android device had before there
 * were profiles here, so a profile is only ever an exception. Today there is
 * one, the Meta Portal+, which takes no card games. */

#include "HostConsole.h"

#include "AndroidConsoleMatch.h"
#include "HostControls.h"

#include <sys/system_properties.h>

#include <cstdio>
#include <string>
#include <vector>

#include "BrainoAndroidConsoles.h"

namespace HostConsole {
namespace {

Profile chosen;
Source chosenFrom = Source::Computer;
bool detected = false;

std::string property(const char* name) {
    char value[PROP_VALUE_MAX] = {0};
    const int n = __system_property_get(name, value);
    return n > 0 ? std::string(value, static_cast<size_t>(n)) : std::string();
}

Profile anyAndroid() {
    Profile p;
    p.name = "This Android device";
    p.controls = HostControls::ALL;
    return p;
}

void decide() {
    std::vector<Profile> profiles;
    for (size_t i = 0; BRAINO_ANDROID_CONSOLES[i] != nullptr; ++i) {
        Profile p;
        std::string error;
        if (parse(BRAINO_ANDROID_CONSOLES[i], p, error)) {
            profiles.push_back(p);
        } else {
            std::printf("[console] a built-in profile is not used: %s\n", error.c_str());
        }
    }
    const std::vector<std::string> said = AndroidConsoleMatch::compatible(
        property("ro.product.device"), property("ro.product.manufacturer"));
    const std::string model = said.empty() ? std::string("?") : said.front();
    const int index = choose(profiles, said);
    if (index < 0) {
        chosen = anyAndroid();
        chosenFrom = Source::Computer;
        std::printf("[console] %s (%s): no profile, every control\n", chosen.name.c_str(), model.c_str());
        return;
    }
    chosen = profiles[static_cast<size_t>(index)];
    chosenFrom = Source::Matched;
    std::printf("[console] %s (%s)\n", chosen.name.c_str(), model.c_str());
}

}   // namespace

const Profile& detect() {
    if (!detected) {
        detected = true;
        decide();
    }
    return chosen;
}

Source source() {
    detect();
    return chosenFrom;
}

}   // namespace HostConsole
