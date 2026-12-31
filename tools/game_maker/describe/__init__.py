# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
#
# Part of Braino! -- https://github.com/iamankushpandit/Gume
# Free software under GPL-3.0-or-later. Reusing any part of this file, in
# any work, must keep this notice, credit iamankushpandit as the
# author, and stay under the same licence with corresponding source
# offered. See LICENSE and NOTICE.md.

"""A game as a description: one JSON file that is the whole of it.

    schema.json   what a description may hold
    check.py      what else must be true for it to be a game
    edit.py       the four ways to change one, each change a new version
    start.py      a whole playable game from a part and a few words
    ready/        letters, words, sums and pictures the project has checked
    pack.py       a description as the bytes wasm/engine plays

Python's own library only.
"""

from pathlib import Path

ROOT = Path(__file__).resolve().parents[3]
