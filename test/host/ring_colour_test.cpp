// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

// Host-side test of the d-pad selector's ring colour (src/ui/RingColour.h), in
// every theme: the ring has to be seen on every control it can land on.
//
// The palettes are read out of src/ui/Ui.cpp itself, the way
// tools/check_contrast.py reads them, so a theme added there is measured here
// from the commit that adds it -- there is no list of themes to forget. For
// each theme it asks for the ring as engine/AppRuntimeSelector.cpp does, on:
//
//   - each of the three launcher tile fills (outline TFT_DARKGREY, on bg)
//   - a plain button (panel, outline) and a primary one (accent, outline)
//   - a card-like control on the surface (surface fill)
//   - the launcher's and the player picker's header (text on surface) and
//     the top bar (barText on bar), round a glyph
//   - the button with the player's name in the launcher's header, round its
//     outline (muted on surface: LauncherLayout::nameOutline())
//   - a tab's foot (the bar under its label)
//
// and holds the answer to these floors (RingColour::FLOOR 3.0:1, the WCAG
// floor for a graphic; SOFT_FLOOR 1.5:1):
//
//   on a control  ring >= 3.0 against the ground outside (bg and surface)
//                 ring >= 1.5 against the outline it replaces
//                 keyline >= 3.0 against the ring
//                 the ring or the keyline >= 3.0 against the fill inside
//   on a glyph    ring >= 3.0 against the ground, >= 1.5 against the glyph
//
// Run by CI (tools/run_host_tests.py), not by pio test. From the repository root:
//   g++ -std=c++17 -O2 -Wall -Wextra -Isrc test/host/ring_colour_test.cpp -o /tmp/ring_colour_test && /tmp/ring_colour_test

#include <cstdio>
#include <string>
#include <vector>

#include "ui/RingColour.h"

#include "Palettes.h"

namespace {

constexpr uint16_t TFT_DARKGREY = 0x7BEF;   // the tiles' outline, as TFT_eSPI defines it

int failures = 0;

RingColour::Theme themeOf(const Palette& p) {
    return RingColour::Theme{p.accent, p.warning, p.success, p.error, p.text, p.barText, p.bg};
}

/* As AppRuntimeSelector.cpp's ringTones() for a control with a fill: the
 * band ground | ring | keyline | fill must read at every step. */
void checkInside(const Palette& p, const char* what, uint16_t fill, uint16_t outline) {
    const RingColour::Tones t = RingColour::forControl(themeOf(p), fill, outline, p.bg, p.surface);
    using RingColour::contrast;
    const float toBg = contrast(t.ring, p.bg);
    const float toSurface = contrast(t.ring, p.surface);
    const float toGround = toBg < toSurface ? toBg : toSurface;
    const float toOutline = contrast(t.ring, outline);
    const float toKey = contrast(t.ring, t.keyline);
    const float ringFill = contrast(t.ring, fill);
    const float keyFill = contrast(t.keyline, fill);
    const float parted = ringFill > keyFill ? ringFill : keyFill;
    const bool ok = toGround >= RingColour::FLOOR && toOutline >= RingColour::SOFT_FLOOR &&
                    toKey >= RingColour::FLOOR && parted >= RingColour::FLOOR;
    std::printf("  %-12s ring %04X key %04X  ground %5.2f  outline %5.2f  keyline %5.2f  "
                "fill %5.2f/%5.2f%s\n",
                what, t.ring, t.keyline, toGround, toOutline, toKey, ringFill, keyFill,
                ok ? "" : "  <-- FAIL");
    if (!ok) ++failures;
}

/* As ringTones() for a header glyph or a tab's foot. */
void checkGlyph(const Palette& p, const char* what, uint16_t ground, uint16_t ink) {
    const RingColour::Tones t = RingColour::forGlyph(themeOf(p), ground, ink);
    const float toGround = RingColour::contrast(t.ring, ground);
    const float toInk = RingColour::contrast(t.ring, ink);
    const bool ok = toGround >= RingColour::FLOOR && toInk >= RingColour::SOFT_FLOOR;
    std::printf("  %-12s ring %04X            ground %5.2f  glyph   %5.2f%s\n", what, t.ring,
                toGround, toInk, ok ? "" : "  <-- FAIL");
    if (!ok) ++failures;
}

}   // namespace

int main() {
    /* The arithmetic first, against values check_contrast.py agrees with. */
    if (!(RingColour::contrast(0xFFFF, 0x0000) > 20.9f && RingColour::contrast(0xFFFF, 0x0000) < 21.1f)) {
        std::printf("FAILED: white on black is not 21:1\n");
        return 1;
    }
    if (RingColour::contrast(0x1234, 0x1234) != 1.0f) {
        std::printf("FAILED: a colour on itself is not 1:1\n");
        return 1;
    }

    const std::vector<Palette> palettes = readPalettes();
    if (palettes.size() < 9) {
        std::printf("FAILED: read only %zu palettes out of Ui.cpp\n", palettes.size());
        return 1;
    }
    for (const Palette& p : palettes) {
        std::printf("%s\n", p.name.c_str());
        const char* tiles[] = {"tile 0", "tile 1", "tile 2"};
        for (int i = 0; i < 3; ++i) checkInside(p, tiles[i], p.tile[i], TFT_DARKGREY);
        checkInside(p, "button", p.panel, p.outline);
        checkInside(p, "primary", p.accent, p.outline);
        checkInside(p, "card", p.surface, p.outline);
        checkInside(p, "bare sign", p.bg, p.bg);   // the pencil beside a player
        checkGlyph(p, "launcher hdr", p.surface, p.text);
        checkGlyph(p, "name button", p.surface, p.muted);
        checkGlyph(p, "top bar", p.bar, p.barText);
        checkGlyph(p, "tab foot", p.surface, p.text);
        checkGlyph(p, "tab foot bg", p.bg, p.text);
    }
    std::printf("\n%zu themes, %d failure(s)\n", palettes.size(), failures);
    return failures == 0 ? 0 : 1;
}
