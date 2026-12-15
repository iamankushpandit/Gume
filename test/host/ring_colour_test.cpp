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

#include <cctype>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <map>
#include <regex>
#include <sstream>
#include <string>
#include <vector>

#include "ui/RingColour.h"

namespace {

constexpr uint16_t TFT_DARKGREY = 0x7BEF;   // the tiles' outline, as TFT_eSPI defines it

struct Palette {
    std::string name;
    uint16_t bg, bar, barText, surface, panel, text, muted, outline;
    uint16_t success, error, warning, accent;
    uint16_t tile[3];
};

std::string readFile(const char* path) {
    std::ifstream in(path, std::ios::binary);
    if (!in) {
        std::printf("cannot open %s (run from the repository root)\n", path);
        std::exit(1);
    }
    std::stringstream ss;
    ss << in.rdbuf();
    return ss.str();
}

std::string stripComments(const std::string& s) {
    std::string out;
    for (size_t i = 0; i < s.size(); ++i) {
        if (s.compare(i, 2, "/*") == 0) {
            const size_t e = s.find("*/", i + 2);
            i = e == std::string::npos ? s.size() : e + 1;
        } else if (s.compare(i, 2, "//") == 0) {
            const size_t e = s.find('\n', i);
            i = e == std::string::npos ? s.size() : e - 1;
        } else {
            out += s[i];
        }
    }
    return out;
}

/* PALETTES in Ui.cpp: one brace row per theme, its name in the comment that
 * opens the row (as check_contrast.py reads it). */
std::vector<Palette> readPalettes() {
    const std::string src = readFile("src/ui/Ui.cpp");
    std::map<std::string, uint16_t> consts;
    const std::regex constRe(R"(constexpr uint16_t (\w+)\s*=\s*(0x[0-9A-Fa-f]+))");
    for (std::sregex_iterator it(src.begin(), src.end(), constRe), end; it != end; ++it) {
        consts[(*it)[1]] = static_cast<uint16_t>(std::stoul((*it)[2], nullptr, 16));
    }
    std::smatch m;
    const std::regex tilesRe(R"(#define TILES_RGB \{([^}]*)\})");
    if (!std::regex_search(src, m, tilesRe)) {
        std::printf("no TILES_RGB in Ui.cpp\n");
        std::exit(1);
    }
    const std::string sharedTiles = m[1];

    const size_t open = src.find("constexpr Palette PALETTES[");
    const size_t start = src.find("= {", open);
    const size_t stop = src.find("\n};", start);
    if (open == std::string::npos || start == std::string::npos || stop == std::string::npos) {
        std::printf("no PALETTES table in Ui.cpp\n");
        std::exit(1);
    }
    const std::string raw = src.substr(start + 3, stop - start - 3);

    std::vector<std::string> names;
    const std::regex nameRe(R"((?://\s*|/\*\s*)([A-Z][A-Za-z ]*?)\s*--)");
    for (std::sregex_iterator it(raw.begin(), raw.end(), nameRe), end; it != end; ++it) {
        names.push_back((*it)[1]);
    }

    const std::string body = stripComments(raw);
    std::vector<std::string> rows;
    int depth = 0;
    std::string cur;
    for (char ch : body) {
        if (ch == '{') {
            if (++depth == 1) {
                cur.clear();
                continue;
            }
        }
        if (ch == '}') {
            if (--depth == 0) {
                rows.push_back(cur);
                continue;
            }
        }
        if (depth >= 1) cur += ch;
    }

    auto value = [&](std::string tok) -> uint16_t {
        tok.erase(0, tok.find_first_not_of(" \t\r\n"));
        tok.erase(tok.find_last_not_of(" \t\r\n") + 1);
        if (tok.rfind("0x", 0) == 0) return static_cast<uint16_t>(std::stoul(tok, nullptr, 16));
        const auto c = consts.find(tok);
        if (c != consts.end()) return c->second;
        std::printf("cannot read palette entry '%s'\n", tok.c_str());
        std::exit(1);
    };

    std::vector<Palette> out;
    for (size_t i = 0; i < rows.size(); ++i) {
        std::string row = rows[i];
        /* The tiles: a brace list, or TILES_RGB. */
        std::string tiles;
        const size_t b0 = row.find('{');
        if (b0 != std::string::npos) {
            const size_t b1 = row.find('}', b0);
            tiles = row.substr(b0 + 1, b1 - b0 - 1);
            row = row.substr(0, b0) + "TILES" + row.substr(b1 + 1);
        } else {
            const size_t t = row.find("TILES_RGB");
            tiles = sharedTiles;
            row = row.substr(0, t) + "TILES" + row.substr(t + 9);
        }
        std::vector<std::string> tok;
        std::stringstream ss(row);
        std::string part;
        while (std::getline(ss, part, ',')) tok.push_back(part);
        if (tok.size() < 13) {
            std::printf("theme %zu: %zu fields, expected 14\n", i, tok.size());
            std::exit(1);
        }
        Palette p;
        p.name = i < names.size() ? names[i] : "theme " + std::to_string(i);
        uint16_t* roles[] = {&p.bg,      &p.bar,    &p.barText, &p.surface, &p.panel,   &p.text,
                             &p.muted,   &p.outline, &p.success, &p.error,  &p.warning, &p.accent};
        for (int r = 0; r < 12; ++r) *roles[r] = value(tok[r]);
        std::stringstream ts(tiles);
        for (int k = 0; k < 3; ++k) {
            std::getline(ts, part, ',');
            p.tile[k] = value(part);
        }
        out.push_back(p);
    }
    return out;
}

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
        checkGlyph(p, "launcher hdr", p.surface, p.text);
        checkGlyph(p, "top bar", p.bar, p.barText);
        checkGlyph(p, "tab foot", p.surface, p.text);
        checkGlyph(p, "tab foot bg", p.bg, p.text);
    }
    std::printf("\n%zu themes, %d failure(s)\n", palettes.size(), failures);
    return failures == 0 ? 0 : 1;
}
