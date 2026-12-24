// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#pragma once

/* What an Android device says it is, in the terms a console profile matches
 * (host/src/HostConsole.h). A Linux console is matched by its device tree's
 * `compatible` strings; an Android app may read no device tree, so the
 * Android build makes the same kind of list out of the device's own name
 * (ro.product.device, Build.DEVICE) and its maker's (ro.product.manufacturer,
 * Build.MANUFACTURER): "android,<device>" first, as the most specific, then
 * "android,<maker>". Lower case, so a profile need not guess the case.
 *
 * Both are the same on every unit of a model, so they are fit for the log.
 * Pure: test/host/android_cards_test.cpp builds it on any machine. */

#include <string>
#include <vector>

namespace AndroidConsoleMatch {

inline std::string lowered(const std::string& s) {
    std::string out = s;
    for (char& c : out) {
        if (c >= 'A' && c <= 'Z') c = static_cast<char>(c - 'A' + 'a');
    }
    return out;
}

inline std::vector<std::string> compatible(const std::string& device, const std::string& maker) {
    std::vector<std::string> out;
    if (!device.empty()) out.push_back("android," + lowered(device));
    if (!maker.empty() && lowered(maker) != lowered(device)) out.push_back("android," + lowered(maker));
    return out;
}

}   // namespace AndroidConsoleMatch
