// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#include "FlagQuiz.h"

#include <Arduino.h>

#include "map_n_flag.h"
#include "ui/Ui.h"

const char* FlagQuiz::countryName(const char* iso2) { return mnf_name(iso2); }

void FlagQuiz::draw(Ui::Renderer& tft, const Quiz::Question& q, const Rect& box) {
    /* Several are white at the edge, so a line goes round it. */
    const Rect flag{static_cast<int16_t>(box.x + (box.w - 80) / 2), static_cast<int16_t>(box.y + (box.h - 60) / 2), 80, 60};
    tft.drawRect(flag.x - 1, flag.y - 1, flag.w + 2, flag.h + 2, Ui::outline());
    Ui::drawCountryImageScaled(tft, mnf_flag(q.code), flag, Ui::panel(), 1);
}
