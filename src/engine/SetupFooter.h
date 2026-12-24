// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#pragma once

#include <stdint.h>

/* The row of buttons under a step of the first-time setup: Back, Leave setup,
 * Skip and Next (which of them a step has is SetupFlow.h's).
 *
 * Four have to stand in one row on a panel 240 pixels wide, in every language,
 * so no width is typed in. The buttons are all as wide as each other, but for
 * one whose words need more, which takes what it needs and leaves the others
 * to share the rest. The same four words share the row out on every step,
 * whether the step shows all of them or not, so a button is in the same place
 * on each.
 *
 * Pure C++ with no Arduino, so test/host/setup_footer_test.cpp checks it on a
 * PC. SetupDraw.cpp measures the words and draws; this is the arithmetic. */
namespace SetupFooter {

enum Button : uint8_t { Back, Leave, Skip, Next, COUNT };

constexpr int16_t GAP = 6;
constexpr int16_t AIR = 12;     // beside a button's words, what Ui::drawButton() keeps clear

struct Span {
    int16_t x = 0;
    int16_t w = 0;
};

/* What is left for the four once the gaps are out. */
constexpr int16_t shared(int16_t room) { return static_cast<int16_t>(room - (COUNT - 1) * GAP); }

/* Whether buttons with words this wide stand in a row of `room` pixels. Where
 * they do not, the words are written at the next size down, all four. */
inline bool fits(const int16_t (&words)[COUNT], int16_t room) {
    int32_t need = 0;
    for (const int16_t w : words) need += w + AIR;
    return need <= shared(room);
}

/* The row from `x0`, shared out. */
inline void share(const int16_t (&words)[COUNT], int16_t x0, int16_t room, Span (&out)[COUNT]) {
    /* An even share each; then an even share, among the rest, of what the
     * ones that need more than that have left; until nobody else does. */
    int16_t even = static_cast<int16_t>(shared(room) / COUNT);
    for (uint8_t round = 0; round < COUNT; ++round) {
        int32_t left = shared(room);
        uint8_t rest = COUNT;
        for (const int16_t w : words) {
            if (w + AIR <= even) continue;
            left -= w + AIR;
            --rest;
        }
        if (rest == 0 || left / rest >= even) break;
        even = static_cast<int16_t>(left / rest);
    }
    int32_t used = 0;
    for (uint8_t i = 0; i < COUNT; ++i) {
        out[i].w = words[i] + AIR > even ? static_cast<int16_t>(words[i] + AIR) : even;
        used += out[i].w;
    }
    /* The odd pixels go to Leave setup, which is therefore never narrower than
     * a Next with no longer a word: from where Skip stands on another step,
     * Next is the nearer of the two, and the selector goes to it. */
    if (used < shared(room)) {
        out[Leave].w = static_cast<int16_t>(out[Leave].w + shared(room) - used);
    }
    int16_t x = x0;
    for (Span& s : out) {
        s.x = x;
        x = static_cast<int16_t>(x + s.w + GAP);
    }
}

/* Next's place under words of its own, Start or Finish, `words` wide: no
 * narrower than Next, and where the words need more it grows over Skip's
 * place, which is empty on the pages that say either. */
constexpr Span grown(const Span& next, const Span& skip, int16_t words) {
    const int16_t end = static_cast<int16_t>(next.x + next.w);
    const int16_t most = static_cast<int16_t>(end - skip.x);
    const int16_t want = static_cast<int16_t>(words + AIR);
    const int16_t w = want <= next.w ? next.w : (want < most ? want : most);
    return Span{static_cast<int16_t>(end - w), w};
}

}   // namespace SetupFooter
