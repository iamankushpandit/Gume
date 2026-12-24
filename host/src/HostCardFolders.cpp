// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

/* HostCardFolders on Linux (HostCardFolders.h): $BRAINO_APPS, or apps/ in
 * the host's data directory. The card images' own scripts mount the cards
 * and name their folders before Braino starts (braino-run), so the list is
 * read once and never moves; a card taken out leaves its folder empty or
 * gone, which is how HostWasmFiles.cpp sees it. Android has its own
 * (host/android/src/HostCardFoldersAndroid.cpp). */

#if GUME_CARD_GAMES

#include "HostCardFolders.h"

#include <sys/stat.h>

#include <cstdlib>

#include "HostConsole.h"
#include "HostPlatform.h"

namespace HostCardFolders {
namespace {

/* Whether `folder` is at the top of a file system mounted there, other than
 * the one `data` is on. An empty slot's mount point is an ordinary folder,
 * on the same file system as the one above it. */
bool onItsOwnMount(const std::string& folder, dev_t data) {
    const size_t cut = folder.rfind('/');
    if (cut == std::string::npos || cut == 0) return false;
    const std::string top = folder.substr(0, cut);
    struct stat here, above;
    return stat(top.c_str(), &here) == 0 && stat((top + "/..").c_str(), &above) == 0 &&
           here.st_dev != above.st_dev && here.st_dev != data;
}

}   // namespace

void current(std::vector<std::string>& out) {
    const char* env = std::getenv("BRAINO_APPS");
    out = splitList(env && *env ? std::string(env) : std::string());
    if (out.empty()) out.push_back(HostPlatform::dataDir() + "/apps");
}

uint32_t generation() { return 1; }

bool cardIn() {
    if (HostConsole::source() == HostConsole::Source::Computer) return true;
    struct stat data;
    if (stat(HostPlatform::dataDir().c_str(), &data) != 0) return false;
    std::vector<std::string> folders;
    current(folders);
    for (const std::string& folder : folders) {
        if (onItsOwnMount(folder, data.st_dev)) return true;
    }
    return false;
}

std::string spoken(const std::string& folder) { return folder; }

/* A card mounted read and write: its games save beside their code. */
std::string savesRoot(const std::string& folder) { return folder; }

}   // namespace HostCardFolders

#endif  // GUME_CARD_GAMES
