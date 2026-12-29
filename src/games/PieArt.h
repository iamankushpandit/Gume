// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#pragma once

#include "ui/Ui.h"

/* The pies of Fractions and the circle of Percent, drawn on their own
 * screens and by their providers (FractionsQuiz.h, PercentQuiz.h). `rim` is
 * the ring round the outside, three pixels wide. */
namespace PieArt {

constexpr int16_t RIM = 3;

void slice(Ui::Renderer& tft, int16_t cx, int16_t cy, int16_t radius, float startAngle, float endAngle,
           uint16_t color);
/** A pie cut in `d`, `n` of them filled. */
void pie(Ui::Renderer& tft, int16_t cx, int16_t cy, int16_t radius, uint8_t n, uint8_t d, uint16_t rim);
/** A circle cut in ten, `percent` of it filled. */
void percent(Ui::Renderer& tft, int16_t cx, int16_t cy, int16_t radius, uint8_t percent, uint16_t rim);

}   // namespace PieArt
