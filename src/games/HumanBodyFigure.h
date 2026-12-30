// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#pragma once

#include "HumanBodyArt.h"
#include "ui/Renderer.h"

/* The body HumanBodyArt holds, drawn: its silhouette, an organ or a muscle, a
 * bone, the skeleton. Human Body and Body Systems both draw it, each with its
 * own origin (ox, oy) for the figure's top left corner. */
namespace HumanBodyFigure {

/* The silhouette in `c`, grown by `grow` (0 to 2) each way. */
void drawBody(Ui::Renderer& tft, int16_t ox, int16_t oy, int16_t grow, uint16_t c);
void drawOrgan(Ui::Renderer& tft, int16_t ox, int16_t oy, HumanBodyArt::Organ organ, uint16_t c);
void drawBoneArt(Ui::Renderer& tft, int16_t ox, int16_t oy, uint8_t bone, uint16_t c);
void drawSkeleton(Ui::Renderer& tft, int16_t ox, int16_t oy, uint16_t c);

}  // namespace HumanBodyFigure
