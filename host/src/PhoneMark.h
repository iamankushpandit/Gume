// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#pragma once

/*
 * The wordmark at the top of the phones' page: the console's own badge
 * (tools/braino-badge.svg) with its view cut to the letters, as the
 * launcher's corner shows it.
 *
 * The page fits the picture into its header by the picture's own
 * proportions. Those are the badge's width and height, a portrait's, until
 * both are gone; with only a viewBox left, they are the letters'. The two
 * were looked for before the first '>' in the file, which is inside the
 * licence's comment, so they were never found, and every phone showed a small
 * wordmark with half a brain above it (issue 82).
 *
 * Pure; test/host/phone_mark_test.cpp gives it the badge itself.
 */

#include <cstddef>
#include <string>

namespace PhoneMark {

/* The letters' ink is x 24..361, y 328..429 in the badge's own units
 * (tools/gen_logo_mask.py cuts at WORDMARK_TOP, 300), and a little round it. */
constexpr const char* VIEW = "20 324 345 109";

/* `badge` with the <svg> tag's viewBox, width and height replaced by VIEW.
 * Everything else, the licence with it, is left as it is. */
inline std::string wordmark(std::string badge) {
    const size_t tag = badge.find("<svg");
    if (tag == std::string::npos) return badge;
    for (const char* name : {"viewBox", "width", "height"}) {
        const std::string opens = std::string(name) + "=\"";
        const size_t end = badge.find('>', tag);
        size_t at = badge.find(opens, tag);
        /* A whole attribute: stroke-width is not the width. */
        while (at < end && badge[at - 1] != ' ' && badge[at - 1] != '\n') at = badge.find(opens, at + 1);
        if (at >= end) continue;   // npos is past any end
        const size_t close = badge.find('"', at + opens.size());
        if (close < end) badge.erase(at, close + 1 - at);
    }
    return badge.insert(tag + 4, std::string(" viewBox=\"") + VIEW + "\"");
}

}   // namespace PhoneMark
