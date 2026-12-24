// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

/* Where a card game's saves go on Android, held off the device.
 *
 * Since Android 4.4 an app may write on a removable volume only inside its
 * own Android/data/<package>/, so on a tablet a card's saves go to
 * <volume>/Android/data/<package>/apps/<id>/saves/ on the same card. The
 * rule tested here is the one that keeps that true: BrainoCards.java tells
 * each volume's root and Braino's own folder on it, and a folder counts only
 * if it is inside that volume -- never the tablet's internal storage, never
 * another card -- so a card with no such folder keeps no saves and a card
 * taken out has nowhere to save.
 *
 * Built against host/src/HostCardFolders.h alone (pure, header-only):
 *
 *   g++ -std=c++17 -O2 -Wall -Wextra -Werror -Ihost/src test/host/card_saves_test.cpp -o card_saves_test && ./card_saves_test
 */

#include <cstdio>
#include <string>
#include <vector>

#include "HostCardFolders.h"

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

using HostCardFolders::appsOnVolumes;
using HostCardFolders::plainPath;
using HostCardFolders::savesOnVolumes;
using HostCardFolders::Volume;
using HostCardFolders::volumesIn;

const char* PKG = "/Android/data/io.github.iamankushpandit.braino";

void plainPaths() {
    CHECK(plainPath("/storage/AB12-34CD") == "/storage/AB12-34CD");
    CHECK(plainPath("/storage/AB12-34CD//") == "/storage/AB12-34CD");
    CHECK(plainPath("").empty());
    CHECK(plainPath("/").empty());
    CHECK(plainPath("storage/AB12").empty());
    CHECK(plainPath("/storage/a:b").empty());
    /* A "." or ".." piece, or an empty one, could name a folder off the
     * volume while starting with its root. */
    CHECK(plainPath("/storage/AB12/../emulated/0").empty());
    CHECK(plainPath("/storage/AB12/./x").empty());
    CHECK(plainPath("/storage//AB12").empty());
}

void aCardWithItsOwnFolder() {
    const std::string root = "/storage/AB12-34CD";
    const std::vector<Volume> v = volumesIn(root + "\t" + root + PKG + "\n");
    CHECK(v.size() == 1);
    CHECK(v[0].apps == root + "/apps");
    CHECK(v[0].saves == root + PKG + "/apps");
    /* So a game's saves are <volume>/Android/data/<package>/apps/<id>/saves,
     * on the card the game came on. */
    CHECK(savesOnVolumes(v, root + "/apps") == root + PKG + "/apps");
    /* The games are still listed from the card's own apps/. */
    CHECK((appsOnVolumes(root + "\t" + root + PKG + "\n") == std::vector<std::string>{root + "/apps"}));
}

void aCardWithoutOne() {
    /* Android gave Braino no folder on it (read-only, or not yet ready):
     * the games play and keep no saves. */
    const std::vector<Volume> v = volumesIn("/storage/AB12-34CD\n");
    CHECK(v.size() == 1);
    CHECK(v[0].saves.empty());
    CHECK(savesOnVolumes(v, "/storage/AB12-34CD/apps").empty());
}

void neverOffTheCard() {
    const std::string root = "/storage/AB12-34CD";
    /* The tablet's internal storage is Braino's too, and is no place for a
     * card's saves. */
    CHECK(volumesIn(root + "\t/storage/emulated/0" + PKG)[0].saves.empty());
    /* Nor another card. */
    CHECK(volumesIn(root + "\t/storage/9C33-6BBD" + PKG)[0].saves.empty());
    /* Nor a volume whose name begins the same. */
    CHECK(volumesIn(root + "\t" + root + "X" + PKG)[0].saves.empty());
    /* Nor a path that climbs back out. */
    CHECK(volumesIn(root + "\t" + root + "/../emulated/0" + PKG)[0].saves.empty());
    CHECK(volumesIn(root + "\t" + root + "/./x/../.." + PKG)[0].saves.empty());
    /* Nor a relative one, or one that would split a list. */
    CHECK(volumesIn(root + "\tAndroid/data/x")[0].saves.empty());
    CHECK(volumesIn(root + "\t" + root + "/a:b")[0].saves.empty());
    /* Nor the volume's root itself, which Android lets no app write. */
    CHECK(volumesIn(root + "\t" + root)[0].saves.empty());
}

void twoVolumes() {
    const std::string a = "/storage/AB12-34CD", b = "/mnt/media_rw/9C33-6BBD";
    const std::vector<Volume> v = volumesIn(a + "\t" + a + PKG + "\r\n" + b + "\n");
    CHECK(v.size() == 2);
    CHECK(savesOnVolumes(v, a + "/apps") == a + PKG + "/apps");
    CHECK(savesOnVolumes(v, b + "/apps").empty());
    /* A card taken out: its folder is no volume's, so a game pinned to it
     * has nowhere to save -- not the other card. */
    const std::vector<Volume> after = volumesIn(b + "\t" + b + PKG + "\n");
    CHECK(savesOnVolumes(after, a + "/apps").empty());
    CHECK(savesOnVolumes(after, b + "/apps") == b + PKG + "/apps");
    CHECK(savesOnVolumes(after, "").empty());
    /* A volume named twice is one, with what it was first said to have. */
    const std::vector<Volume> twice = volumesIn(a + "\t" + a + PKG + "\n" + a + "/\n");
    CHECK(twice.size() == 1);
    CHECK(twice[0].saves == a + PKG + "/apps");
}

}   // namespace

int main() {
    plainPaths();
    aCardWithItsOwnFolder();
    aCardWithoutOne();
    neverOffTheCard();
    twoVolumes();
    std::printf("card_saves_test: %d checks, %d failed\n", checks, failures);
    return failures == 0 ? 0 : 1;
}
