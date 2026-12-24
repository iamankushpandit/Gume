// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#pragma once

/* The folders that stand for cards, on the Linux platform and Android.
 *
 * HostWasmFiles.cpp lists games in these folders, first first, and a name
 * two of them hold is the first one's. Where they come from is a platform's
 * business, so this is an interface with one implementation per platform:
 *
 *   host/src/HostCardFolders.cpp            $BRAINO_APPS, folders with ':'
 *                                           between them, or <data dir>/apps.
 *                                           The image mounts the cards; the
 *                                           list is fixed for the run, and a
 *                                           folder that is not there is a
 *                                           slot with no card.
 *   host/android/src/HostCardFoldersAndroid.cpp
 *                                           apps/ at the top of each removable
 *                                           volume Android has mounted -- a
 *                                           microSD card, a USB stick --
 *                                           told by java/.../BrainoCards.java
 *                                           as cards go in and come out. No
 *                                           removable volume, no folder: the
 *                                           console has no slot, or nothing
 *                                           in it.
 *
 * The two helpers below are pure, so test/host/android_cards_test.cpp
 * holds them without a device. */

#include <cstdint>
#include <string>
#include <vector>

namespace HostCardFolders {

/* The folders now, in order; may be empty. Called on the firmware's loop
 * thread only. */
void current(std::vector<std::string>& out);

/* Moves on whenever current() would answer differently. The loop asks it
 * every time it needs the folders, so it is an atomic read. */
uint32_t generation();

/* Whether a card is in now, for the launcher's card mark
 * (WasmFiles::cardState()): asked at every paint of its header and every
 * look at the folders.
 *
 *   Linux     a folder of the list is on a card the image mounted: the
 *             folder above it is a mount of its own, and not the one the
 *             console's data is on, which is the card it started from. A
 *             computer has no such card, and its folder stands for one.
 *   Android   a removable volume is mounted. */
bool cardIn();

/* How a folder of current()'s is named in the log and the serial console's
 * replies (WasmFiles::where(), lastReadFrom()). Linux names the path, which
 * the image chose (/media/slot2/apps); Android names the volume by its place
 * in the list, because the path it mounts a card at carries the card's
 * file-system serial number, and a log is what gets pasted into an issue. */
std::string spoken(const std::string& folder);

/* Where the games of `folder` -- one of current()'s -- keep their saves:
 * <answer>/<id>/saves/. Empty when that card has nowhere Braino may write,
 * and then a game from it plays and saves nothing; never a folder off that
 * card, so what a game stores leaves with the card it came on.
 *
 *   Linux     the folder itself: <card>/apps/<id>/saves/.
 *   Android   Braino's own folder on the same volume, which Android
 *             creates and lets Braino write without asking:
 *             <volume>/Android/data/<package>/apps. Since Android 4.4 an
 *             app may write nowhere else on a removable volume, so the
 *             card's own apps/<id>/saves/ is read-only to a tablet. Other
 *             consoles do not look there, and Android deletes the folder
 *             if Braino is uninstalled. The package and the folder are
 *             Android's answer (BrainoCards.java), never typed in here. */
std::string savesRoot(const std::string& folder);

/* `list` split at ':', empty pieces dropped: $BRAINO_APPS. */
inline std::vector<std::string> splitList(const std::string& list) {
    std::vector<std::string> out;
    size_t from = 0;
    while (from <= list.size()) {
        size_t to = list.find(':', from);
        if (to == std::string::npos) to = list.size();
        if (to > from) out.push_back(list.substr(from, to - from));
        from = to + 1;
    }
    return out;
}

/* `path` without the '/'s it ends in, if it is an absolute path that holds
 * no ':' and no "." or ".." piece; else empty. */
inline std::string plainPath(std::string path) {
    while (path.size() > 1 && path.back() == '/') path.pop_back();
    if (path.size() < 2 || path[0] != '/' || path.find(':') != std::string::npos) return std::string();
    size_t from = 1;
    while (from <= path.size()) {
        size_t to = path.find('/', from);
        if (to == std::string::npos) to = path.size();
        const std::string piece = path.substr(from, to - from);
        if (piece.empty() || piece == "." || piece == "..") return std::string();
        from = to + 1;
    }
    return path;
}

/* One removable volume: where its games are, and where they save
 * (savesRoot()). `saves` is empty when the volume has nowhere Braino may
 * write. */
struct Volume {
    std::string apps;
    std::string saves;
};

/* The volumes in `roots`, as BrainoCards.java reports them: one a line,
 * the volume's root, then optionally a tab and Braino's own folder on that
 * volume (Android/data/<package>, which Android names). In the order given,
 * a volume named twice once. A root that is not a plain absolute path is no
 * volume (a ':' would split it in a $BRAINO_APPS-style list). Its own
 * folder counts only if it is a plain path INSIDE that root: a folder
 * anywhere else -- the tablet's internal storage above all -- would carry
 * a card's saves off the card, so the volume then keeps none. */
inline std::vector<Volume> volumesIn(const std::string& roots) {
    std::vector<Volume> out;
    size_t from = 0;
    while (from < roots.size()) {
        size_t to = roots.find('\n', from);
        if (to == std::string::npos) to = roots.size();
        std::string line = roots.substr(from, to - from);
        from = to + 1;
        if (!line.empty() && line.back() == '\r') line.pop_back();
        std::string own;
        const size_t tab = line.find('\t');
        if (tab != std::string::npos) {
            own = line.substr(tab + 1);
            line.erase(tab);
        }
        const std::string root = plainPath(line);
        if (root.empty()) continue;
        Volume v;
        v.apps = root + "/apps";
        own = plainPath(own);
        if (!own.empty() && own.compare(0, root.size() + 1, root + "/") == 0) v.saves = own + "/apps";
        bool seen = false;
        for (const Volume& f : out) seen = seen || f.apps == v.apps;
        if (!seen) out.push_back(v);
    }
    return out;
}

/* The apps folder at the top of each volume in `roots`: volumesIn()'s,
 * "<root>/apps" each. */
inline std::vector<std::string> appsOnVolumes(const std::string& roots) {
    std::vector<std::string> out;
    for (const Volume& v : volumesIn(roots)) out.push_back(v.apps);
    return out;
}

/* Where the games of `folder` save, among `volumes`: that volume's own
 * folder, or empty -- for a volume with none, or a folder that is no
 * volume's (a card taken out). Android's savesRoot(). */
inline std::string savesOnVolumes(const std::vector<Volume>& volumes, const std::string& folder) {
    for (const Volume& v : volumes) {
        if (!folder.empty() && v.apps == folder) return v.saves;
    }
    return std::string();
}

}   // namespace HostCardFolders
