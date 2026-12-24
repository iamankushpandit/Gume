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
 * Text as Lang::tr() hands it back -- UTF-8, the current language's one-byte
 * page and Hindi's pre-shaped private codes (ui/LangText.h) -- laid out in
 * FreeSans for the pictures the host paints itself rather than through the
 * firmware's panel: the group games' stage (HostStage) and the phones' join
 * card (HostPhonesCard). The panel's own text goes through HostTftText.cpp,
 * which does the same in the bitmap fonts' cells.
 *
 * Latin, Cyrillic and the rest are FreeSans's glyphs at the capital height
 * asked for. Hindi is the shapes HostLangGlyphs.h names, at the size the
 * firmware's fonts set it beside their capitals -- an em of 15 beside font
 * 2's, 24 beside font 4's, so about one and a half capitals -- on the same
 * baseline. Measuring and drawing walk the same advances, so a width
 * measured is the width drawn.
 */

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>

#include "HostLangGlyphs.h"
#include "HostText.h"
#include "ui/LangText.h"

namespace HostTextRun {

inline int hindiEm(int capPx) { return std::max(4, static_cast<int>(std::lround(capPx * 1.45f))); }

inline const HostLangGlyph* hindiShape(uint16_t code) {
    constexpr size_t COUNT = sizeof(HOST_LANG_GLYPHS) / sizeof(HOST_LANG_GLYPHS[0]);
    const size_t i = static_cast<size_t>(code) - LangText::PRIVATE;
    return code >= LangText::PRIVATE && i < COUNT ? &HOST_LANG_GLYPHS[i] : nullptr;
}

inline int fromUnits(int units, int emPx) {
    return static_cast<int>(std::lround(static_cast<double>(units) * emPx / HostText::emUnits()));
}

/* Calls each(glyph, x, y) for every glyph of `s`, x from a pen at 0 and y
 * from the baseline, real pixels; returns the advance. */
template <typename Each>
int walk(const char* s, int capPx, Each each) {
    const int em = hindiEm(capPx);
    int pen = 0;
    while (*s != '\0') {
        const uint16_t code = LangText::next(s);
        if (code == 0) continue;
        if (const HostLangGlyph* shape = hindiShape(code)) {
            if (const HostText::Glyph* g = HostText::shape(em, shape->glyph)) {
                each(*g, pen + fromUnits(shape->dx, em), -fromUnits(shape->dy, em));
            }
            pen += fromUnits(shape->advance, em);
            continue;
        }
        if (const HostText::Glyph* g = HostText::glyph(capPx, 1000, code)) {
            each(*g, pen, 0);
            pen += g->advance;
        }
    }
    return pen;
}

inline int width(const char* s, int capPx) {
    return walk(s, capPx, [](const HostText::Glyph&, int, int) {});
}

}   // namespace HostTextRun
