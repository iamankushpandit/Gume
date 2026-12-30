// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#pragma once

/* What Space, Botany, Animals, Spanish and Human Body say of an answer, in a language
 * whose letters stand taller than their line (issue 436).
 *
 * They are laid out alike: the question's box, a strip, four answers. The
 * strip is two lines of Caption high lying down, three held upright, at ten
 * rows a line. Hindi's lines are seventeen rows apart and reach over and under
 * their cells, so it ran over the box above it and the answers below. In such
 * a language the answers stand lower and closer together, and as tall as they
 * were lying down: a Hindi answer in two lines needs all 38 rows. Every other
 * language keeps the layout it had, so no board's screen changes in English.
 *
 * Constants alone, so that each game static_asserts its own layout with them. */

#include "ui/Type.h"

namespace TallNote {

/* The rows `lines` lines of Caption take, their marks counted. */
constexpr int16_t rows(uint8_t lines) {
    return static_cast<int16_t>(lines * (Ui::Type::CAPTION_OVER + Ui::Type::height(Ui::Type::Caption) +
                                         Ui::Type::CAPTION_UNDER));
}

/* Space, Botany, Animals and Spanish, lying down. */
constexpr int16_t LAND_PANEL_H = 56, LAND_TOP = 158, LAND_STEP = 41;
/* And upright, where the answers are four rows of their own. */
constexpr int16_t PORT_TOP = 184, PORT_H = 30, PORT_STEP = 34;
/* Human Body, whose question's box stands two rows higher. */
constexpr int16_t BODY_TOP = 156, BODY_STEP = 42;

}   // namespace TallNote
