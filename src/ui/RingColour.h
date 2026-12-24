// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#pragma once

/* The colour of the d-pad selector's ring, and of the keyline inside it.
 *
 * Pure C++ with no Arduino, so the PC build and test/host/ring_colour_test.cpp
 * run exactly this; engine/AppRuntimeSelector.cpp is the only caller on a
 * board.
 *
 * WHY IT IS MEASURED AND NOT CHOSEN
 *
 * The first ring took whichever of five theme colours was furthest, by a
 * weighted RGB distance, from the control's fill and outline. Two things went
 * wrong with that on the Attaky Core's small panel. Distance is not contrast:
 * a yellow and a pale grey are far apart in RGB and almost the same to the
 * eye, so a ring could be "furthest" and still vanish into a tile. And it
 * only looked at the fill and the outline: never at the ground beside the
 * control, nor at the glyph a header ring goes round, so it could come out
 * the colour of the padlock it was meant to frame.
 *
 * So the ring is judged the way check_contrast.py judges the palette -- WCAG
 * relative luminance and contrast ratio -- against two lists the caller
 * gives it:
 *
 *   must   what the ring sits on and beside: the fill inside it, the ground
 *          outside it, the glyph it frames. Each has to be at least FLOOR.
 *   soft   what the ring REPLACES (a control's outline). A ring the colour
 *          of the outline it replaced shows no change, but the outline was
 *          never meant to stand out, so it only has to be told apart:
 *          SOFT_FLOOR.
 *
 * And it is chosen in this order, so that it still looks like this theme
 * whenever the theme can afford it:
 *
 *   1. the first of the theme's hues -- accent, warning, success, error --
 *      that clears PREFER against everything: a coloured ring, plainly seen;
 *   2. otherwise whichever theme colour (those, text, barText, bg) scores
 *      best, if that clears FLOOR;
 *   3. otherwise whichever of those hues, taken a quarter, a half or three
 *      quarters of the way to white or to black, scores best, if that
 *      clears FLOOR -- the theme's own hue at the lightness the ground needs;
 *   4. otherwise the best-scoring colour of all, black and white included.
 *      test/host/ring_colour_test.cpp fails if any theme gets here.
 *
 * forControl() and forGlyph() at the end say which colours each kind of ring
 * is measured against; the firmware and the test both call them, so the
 * rule is stated once.
 *
 * The keyline is the second tone: a line just inside the ring, in the
 * theme's bg or text, whichever parts it best. Whatever a control holds -- an icon drawn in the very colour the ring came out, a
 * label -- the ring is framed by a line that is not that colour, so it reads
 * as a ring round the control and never as part of its art. */

#include <math.h>
#include <stdint.h>

namespace RingColour {

/* What the ring must clear against what it sits on: the WCAG floor for a
 * graphic you have to see but not read (check_contrast.py's GRAPHIC). */
constexpr float FLOOR = 3.0f;
/* What a hue must clear to be chosen over a plain one: the floor for body
 * text. A selector is the one thing on the panel the player is looking for. */
constexpr float PREFER = 4.5f;
/* What the ring must clear against the outline it replaces. */
constexpr float SOFT_FLOOR = 1.5f;
/* A soft colour counts this many times over, so SOFT_FLOOR is scored as
 * FLOOR: a soft colour only matters once it is nearly the ring's own. */
constexpr float SOFT_WEIGHT = FLOOR / SOFT_FLOOR;

/* How thick the ring is on a control: two rows and the keyline inside them,
 * or, on one with a side under SMALL -- a stop of the launcher's rail -- one
 * row and the keyline. A letter there starts on the third row in, so the
 * thicker ring hid part of it, and a board, taking the ring off by painting
 * the fill back, would have left the letter with a row missing. */
constexpr int SMALL = 14;
constexpr int rows(int w, int h) { return w < SMALL || h < SMALL ? 1 : 2; }

/* The theme colours the ring and keyline may be. */
struct Theme {
    uint16_t accent, warning, success, error;   // the hues, in preference order
    uint16_t text, barText, bg;
};

/* A channel of an RGB565 colour, widened to 8 bits as the panel does: high
 * bits replicated into the low ones. */
inline float channel(uint32_t v, uint32_t bits) {
    const uint32_t wide = bits == 5 ? (v << 3) | (v >> 2) : (v << 2) | (v >> 4);
    const float c = static_cast<float>(wide) / 255.0f;
    return c <= 0.04045f ? c / 12.92f : powf((c + 0.055f) / 1.055f, 2.4f);
}

inline float luminance(uint16_t c) {
    return 0.2126f * channel((c >> 11) & 0x1F, 5) + 0.7152f * channel((c >> 5) & 0x3F, 6) +
           0.0722f * channel(c & 0x1F, 5);
}

inline float contrast(uint16_t a, uint16_t b) {
    const float la = luminance(a), lb = luminance(b);
    const float hi = la > lb ? la : lb, lo = la > lb ? lb : la;
    return (hi + 0.05f) / (lo + 0.05f);
}

/* The weakest contrast `c` has against the must list, with the soft list
 * weighted in. */
inline float score(uint16_t c, const uint16_t* must, int nMust, const uint16_t* soft, int nSoft) {
    float worst = 21.0f;
    for (int i = 0; i < nMust; ++i) {
        const float r = contrast(c, must[i]);
        if (r < worst) worst = r;
    }
    for (int i = 0; i < nSoft; ++i) {
        const float r = contrast(c, soft[i]) * SOFT_WEIGHT;
        if (r < worst) worst = r;
    }
    return worst;
}

/* `c` taken `step` quarters of the way towards `to`, channel by channel. */
inline uint16_t mix(uint16_t c, uint16_t to, int step) {
    auto ch = [&](int shift, int mask) {
        const int a = (c >> shift) & mask, b = (to >> shift) & mask;
        return static_cast<uint16_t>((a + (b - a) * step / 4) & mask) << shift;
    };
    return static_cast<uint16_t>(ch(11, 0x1F) | ch(5, 0x3F) | ch(0, 0x1F));
}

/* The best-scoring of `n` colours, and its score. */
inline float best(const uint16_t* cands, int n, const uint16_t* must, int nMust,
                  const uint16_t* soft, int nSoft, uint16_t& out) {
    float bestScore = -1.0f;
    for (int i = 0; i < n; ++i) {
        const float s = score(cands[i], must, nMust, soft, nSoft);
        if (s > bestScore) {
            out = cands[i];
            bestScore = s;
        }
    }
    return bestScore;
}

/* The ring's colour, by the steps at the head of this file. */
inline uint16_t pick(const Theme& t, const uint16_t* must, int nMust, const uint16_t* soft = nullptr,
                     int nSoft = 0) {
    const uint16_t hues[] = {t.accent, t.warning, t.success, t.error};
    for (const uint16_t c : hues) {
        if (score(c, must, nMust, soft, nSoft) >= PREFER) return c;
    }
    uint16_t ring = t.accent;
    const uint16_t theme[] = {t.accent, t.warning, t.success, t.error, t.text, t.barText, t.bg};
    if (best(theme, 7, must, nMust, soft, nSoft, ring) >= FLOOR) return ring;
    /* The theme's hues a quarter, a half and three quarters of the way to
     * white and to black: the same hue at the lightness this ground needs.
     * A mid-tone bar under white glyphs (Sunset, Candy, Rose, Mint, Sand) or
     * Silver's silver header under black ones wants a lightness none of the
     * palette's own colours has. */
    uint16_t steps[4 * 6];
    int n = 0;
    for (const uint16_t c : hues) {
        for (int k = 1; k <= 3; ++k) {
            steps[n++] = mix(c, 0xFFFF, k);
            steps[n++] = mix(c, 0x0000, k);
        }
    }
    if (best(steps, n, must, nMust, soft, nSoft, ring) >= FLOOR) return ring;
    const uint16_t plain[] = {0xFFFF, 0x0000};
    uint16_t bw = 0xFFFF;
    const float bwScore = best(plain, 2, must, nMust, soft, nSoft, bw);
    uint16_t all = ring;
    const float allScore = best(theme, 7, must, nMust, soft, nSoft, all);
    const float stepScore = score(ring, must, nMust, soft, nSoft);
    if (bwScore >= allScore && bwScore >= stepScore) return bw;
    return allScore >= stepScore ? all : ring;
}

/* The line just inside the ring, on a control: the theme's bg or text, or
 * failing both black or white. It must clear FLOOR against the ring; and
 * where the ring itself could not clear FLOOR against the control's fill
 * (`ringOnFill` false), it must clear it against the fill too, because then
 * it is the keyline that parts the ring from the control. */
inline uint16_t keyline(const Theme& t, uint16_t ring, uint16_t fill, bool ringOnFill) {
    auto keyScore = [&](uint16_t k) {
        const float toRing = contrast(k, ring);
        if (ringOnFill) return toRing;
        const float toFill = contrast(k, fill);
        return toRing < toFill ? toRing : toFill;
    };
    const uint16_t theme[] = {t.bg, t.text};
    uint16_t best = theme[0];
    float bestScore = -1.0f;
    for (const uint16_t k : theme) {
        const float s = keyScore(k);
        if (s > bestScore) {
            best = k;
            bestScore = s;
        }
    }
    if (bestScore >= FLOOR) return best;
    const uint16_t plain[] = {0x0000, 0xFFFF};
    for (const uint16_t k : plain) {
        const float s = keyScore(k);
        if (s > bestScore) {
            best = k;
            bestScore = s;
        }
    }
    return best;
}

/* The two tones on a ring. */
struct Tones {
    uint16_t ring;
    uint16_t keyline;
};

/* A control drawn as a fill and an outline, on one of two grounds (bg, or a
 * card's surface: which one is not recorded). The ring, two pixels, replaces
 * the outline and the row inside it; the keyline is the row inside that.
 *
 * The ring is asked first to clear FLOOR against the fill AND both grounds.
 * Where no colour can -- a bright primary button on a dark ground, where a
 * colour bright enough for the ground is too near the fill -- it is asked
 * only to clear the grounds, and the keyline takes over parting it from the
 * fill. Either way the band reads: ground | ring | keyline | fill, with every
 * neighbour at least FLOOR apart except, at most, the keyline and a fill the
 * ring already clears. */
inline Tones forControl(const Theme& t, uint16_t fill, uint16_t outline, uint16_t groundA,
                        uint16_t groundB) {
    const uint16_t soft[] = {outline};
    const uint16_t all[] = {fill, groundA, groundB};
    uint16_t ring = pick(t, all, 3, soft, 1);
    if (score(ring, all, 3, nullptr, 0) < FLOOR) {
        const uint16_t grounds[] = {groundA, groundB};
        ring = pick(t, grounds, 2, soft, 1);
    }
    const bool ringOnFill = contrast(ring, fill) >= FLOOR;
    return Tones{ring, keyline(t, ring, fill, ringOnFill)};
}

/* A glyph in a header, or the bar under a tab's label: the ring is on a
 * ground, beside ink. It must clear FLOOR on the ground, which is what makes
 * it seen, and be told apart from the ink (SOFT_FLOOR) -- holding it to
 * FLOOR against both a near-white glyph and the dark bar under it asks for a
 * colour no theme has, and a ring a different shade from the padlock it
 * frames is already not part of the padlock. */
inline Tones forGlyph(const Theme& t, uint16_t ground, uint16_t ink) {
    const uint16_t must[] = {ground};
    const uint16_t soft[] = {ink};
    const uint16_t ring = pick(t, must, 1, soft, 1);
    return Tones{ring, keyline(t, ring, ground, true)};
}

}   // namespace RingColour
