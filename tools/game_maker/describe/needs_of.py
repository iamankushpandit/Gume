# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
#
# Part of Braino! -- https://github.com/iamankushpandit/Gume
# Free software under GPL-3.0-or-later. Reusing any part of this file, in
# any work, must keep this notice, credit iamankushpandit as the
# author, and stay under the same licence with corresponding source
# offered. See LICENSE and NOTICE.md.

"""What a game needs of a console, worked out from its description, in the
words of a listing (needs.py reads which consoles have them)."""

import sys
from pathlib import Path

from . import parts

sys.path.insert(0, str(Path(__file__).resolve().parent.parent))
import needs  # noqa: E402


def needs_of(game):
    """The words, in the listing's own order."""
    chosen, out = parts.of(game), set()
    if "trace" in chosen:
        out.add("drawing")
    if "move" in chosen and game["move"]["steer"] == "follow finger":
        out.add("dragging")
    if "beat" in chosen or "move" in chosen and game["numbers"]["speed"] >= 4:
        out |= {"quick-taps", "fast-screen"}
    return [w for w, _bit in needs.words() if w in out]


def who_plays(game):
    return needs.who_plays(needs_of(game))
