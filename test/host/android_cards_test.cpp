// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

/* Card games on Android, the parts that can be held off the device: which
 * folders a list of removable volumes becomes, $BRAINO_APPS split as the
 * Linux images give it, what an Android device says it is, and the console
 * profiles compiled into the Android build -- the Meta Portal+ taking no
 * cards and nothing else changed, and a tablet no profile names keeping
 * them.
 *
 * Built against host/src/HostCardFolders.h and
 * host/android/src/AndroidConsoleMatch.h (pure, header-only) and
 * host/src/HostConsole.cpp (parsing and choosing; no file is opened):
 *
 *   g++ -std=c++17 -O2 -Wall -Wextra -Werror -Ihost/src -Ihost/android/src test/host/android_cards_test.cpp host/src/HostConsole.cpp -o android_cards_test && ./android_cards_test
 *
 * Run it from the top of the repository: it opens host/android/consoles/. */

#include <dirent.h>

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

#include "AndroidConsoleMatch.h"
#include "HostCardFolders.h"
#include "HostConsole.h"
#include "HostControls.h"

namespace {

int checks = 0;
int failures = 0;

void check(bool ok, const char* what, int line) {
    ++checks;
    if (!ok) {
        ++failures;
        std::printf("FAILED line %d: %s\n", line, what);
    }
}
#define CHECK(cond) check((cond), #cond, __LINE__)

using Folders = std::vector<std::string>;

std::string readFile(const std::string& path) {
    std::string out;
    if (std::FILE* f = std::fopen(path.c_str(), "rb")) {
        char buf[1024];
        size_t n;
        while ((n = std::fread(buf, 1, sizeof(buf), f)) > 0) out.append(buf, n);
        std::fclose(f);
    }
    return out;
}

/* Every profile the Android build compiles in, as CMakeLists.txt finds them. */
std::vector<HostConsole::Profile> androidProfiles(std::vector<std::string>& names) {
    const std::string dir = "host/android/consoles";
    std::vector<std::string> files;
    if (DIR* d = opendir(dir.c_str())) {
        while (const dirent* e = readdir(d)) {
            const size_t len = std::strlen(e->d_name);
            if (len > 5 && std::strcmp(e->d_name + len - 5, ".conf") == 0) files.push_back(e->d_name);
        }
        closedir(d);
    }
    std::sort(files.begin(), files.end());
    std::vector<HostConsole::Profile> out;
    for (const std::string& f : files) {
        const std::string text = readFile(dir + "/" + f);
        HostConsole::Profile p;
        std::string error;
        const bool ok = HostConsole::parse(text, p, error);
        if (!ok) std::printf("  %s: %s\n", f.c_str(), error.c_str());
        CHECK(ok);
        /* CMakeLists.txt compiles each into R"braino( ... )braino". */
        CHECK(text.find(")braino\"") == std::string::npos);
        if (ok) {
            out.push_back(p);
            names.push_back(f);
        }
    }
    return out;
}

void volumesBecomeFolders() {
    using HostCardFolders::appsOnVolumes;
    CHECK(appsOnVolumes("").empty());
    CHECK(appsOnVolumes("\n\n").empty());
    CHECK((appsOnVolumes("/storage/AB12-34CD\n") == Folders{"/storage/AB12-34CD/apps"}));
    /* A card and a stick, in Android's order; no newline after the last. */
    CHECK((appsOnVolumes("/storage/AB12-34CD\n/mnt/media_rw/9C33-6BBD") ==
           Folders{"/storage/AB12-34CD/apps", "/mnt/media_rw/9C33-6BBD/apps"}));
    /* A trailing slash or a Windows line end is the same volume. */
    CHECK((appsOnVolumes("/storage/AB12-34CD/\r\n/storage/AB12-34CD\n") == Folders{"/storage/AB12-34CD/apps"}));
    /* Not a volume: relative, the root alone, or a ':' that would split a
     * $BRAINO_APPS-style list. */
    CHECK(appsOnVolumes("storage/AB12\n/\nC:/cards\n/storage/a:b\n").empty());
    CHECK((appsOnVolumes("bad\n/storage/1111-2222\n") == Folders{"/storage/1111-2222/apps"}));
}

void brainoAppsSplits() {
    using HostCardFolders::splitList;
    CHECK(splitList("").empty());
    CHECK((splitList("/data/apps") == Folders{"/data/apps"}));
    CHECK((splitList("/media/slot2/apps:/data/apps") == Folders{"/media/slot2/apps", "/data/apps"}));
    CHECK((splitList("::/a::/b:") == Folders{"/a", "/b"}));
}

void devicesSayWhatTheyAre() {
    using AndroidConsoleMatch::compatible;
    CHECK((compatible("aloha", "Facebook") == Folders{"android,aloha", "android,facebook"}));
    CHECK((compatible("gtaxlwifi", "samsung") == Folders{"android,gtaxlwifi", "android,samsung"}));
    CHECK((compatible("Pixel", "pixel") == Folders{"android,pixel"}));
    CHECK((compatible("", "samsung") == Folders{"android,samsung"}));
    CHECK(compatible("", "").empty());
}

void portalTakesNoCards() {
    std::vector<std::string> names;
    const std::vector<HostConsole::Profile> profiles = androidProfiles(names);
    CHECK(!profiles.empty());

    /* Every Android profile matches only what an Android device can say, so
     * none can be chosen on a Linux console by mistake or the other way. */
    for (const HostConsole::Profile& p : profiles) {
        for (const std::string& m : p.match) CHECK(m.rfind("android,", 0) == 0);
    }

    const int portal = HostConsole::choose(profiles, AndroidConsoleMatch::compatible("aloha", "Facebook"));
    CHECK(portal >= 0);
    if (portal < 0) return;
    const HostConsole::Profile& p = profiles[static_cast<size_t>(portal)];
    CHECK(p.name == "Meta Portal+");
    CHECK(p.cards == HostConsole::Cards::None);
    /* Nothing else differs from an Android device with no profile, which is
     * every control, every kind of play, a panel and Wi-Fi always joined. */
    const HostConsole::Profile none;
    CHECK(p.controls == HostControls::ALL);
    CHECK(p.plays == none.plays);
    CHECK(p.display == none.display);
    CHECK(p.wifi == none.wifi);
    CHECK(p.hotspot == none.hotspot);

    /* A tablet no profile names keeps its cards: the answer is no profile,
     * and the Android build then watches the removable volumes. The Tab A
     * (SM-T350) is "gt58wifi" by Samsung. */
    CHECK(HostConsole::choose(profiles, AndroidConsoleMatch::compatible("gt58wifi", "samsung")) < 0);
    CHECK(none.cards == HostConsole::Cards::Watch);
    /* The maker alone is not the Portal+: a profile names the device. */
    CHECK(HostConsole::choose(profiles, AndroidConsoleMatch::compatible("ripple", "Facebook")) < 0);
}

}   // namespace

int main() {
    volumesBecomeFolders();
    brainoAppsSplits();
    devicesSayWhatTheyAre();
    portalTakesNoCards();
    std::printf("android_cards_test: %d checks, %d failures\n", checks, failures);
    return failures == 0 ? 0 : 1;
}
