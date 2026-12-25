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
 * Where Name one's answers go on the television once a round is over.
 *
 * Eight players may each give three answers and all of them may differ, so
 * up to 24 have to be on the screen: every player looks for their own. The
 * rows used to be one height, four to a column in three columns, and the
 * answers after the twelfth were not drawn. Now up to eight stand in two
 * wide columns and up to twelve in three, at the full height; more than that
 * makes the rows lower until all of them fit.
 *
 * Pure; tested by test/host/party_stage_test.cpp.
 */

#include <algorithm>

namespace AnswerGrid {

struct Grid {
    int cols, rows;   // filled down a column, then the next
    float rowH;       // from one row to the next
};

/* `n` answers in `height`, a row no taller than `full`. */
inline Grid layout(int n, float height, float full) {
    const int atFull = std::max(1, static_cast<int>(height / full + 0.01f));
    const int cols = n <= atFull * 2 ? 2 : 3;
    const int rows = std::max(atFull, (n + cols - 1) / cols);
    return Grid{cols, rows, std::min(full, height / rows)};
}

}   // namespace AnswerGrid
