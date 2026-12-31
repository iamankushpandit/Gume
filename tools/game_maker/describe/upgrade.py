# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
#
# Part of Braino! -- https://github.com/iamankushpandit/Gume
# Free software under GPL-3.0-or-later. Reusing any part of this file, in
# any work, must keep this notice, credit iamankushpandit as the
# author, and stay under the same licence with corresponding source
# offered. See LICENSE and NOTICE.md.

"""An older description, brought to today's version one step at a time.

A change that adds a field that may be left out keeps the number; any other
raises VERSION and adds a step here: STEPS[1] makes a 1 into a 2.
"""

import copy

VERSION = 1
STEPS = {}


class TooNew(Exception):
    pass


def upgrade(game):
    n = game.get("braino_game") if isinstance(game, dict) else None
    if not isinstance(n, int) or isinstance(n, bool) or n < 1:
        raise ValueError("This is not a game of the Braino Game Maker.")
    if n > VERSION:
        raise TooNew("This game was made with a newer Braino Game Maker. Update this one to open it.")
    game = copy.deepcopy(game)
    while game["braino_game"] < VERSION:
        n = game["braino_game"]
        game = STEPS[n](game)
        game["braino_game"] = n + 1
    return game
