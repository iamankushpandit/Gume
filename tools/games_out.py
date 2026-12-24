# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
#
# Part of Braino! -- https://github.com/iamankushpandit/Gume
# Free software under GPL-3.0-or-later. Reusing any part of this file, in
# any work, must keep this notice, credit iamankushpandit as the
# author, and stay under the same licence with corresponding source
# offered. See LICENSE and NOTICE.md.

"""PlatformIO pre-build step: leave the named games' code out of an image.

An environment says which games it does without, once:

    custom_games_out = flags, chess

and this step turns that into the two things the build needs: the .cpp files
of those games dropped from the source filter (tools/game_libs.py is the one
definition of which files a game is), and GUME_GAMES_OUT, the string the
registry reads so the game stays listed and says why it cannot be opened
(include/GameBuild.h). With no such option it changes nothing, which is
every environment today. For one build by hand, without editing anything:

    BRAINO_GAMES_OUT=flags pio run -e app
"""

import os
import sys

Import("env")  # noqa: F821  (PlatformIO injects it)

sys.path.insert(0, os.path.join(env["PROJECT_DIR"], "tools"))  # noqa: F821
import game_libs  # noqa: E402

# BRAINO_GAMES_OUT in the environment does the same for one build by hand,
# and is added to what the environment names.
ids = game_libs.parse_ids(env.GetProjectOption("custom_games_out", "")  # noqa: F821
                          + "," + os.environ.get("BRAINO_GAMES_OUT", ""))
ids = sorted(set(ids), key=ids.index)
if ids:
    files = game_libs.left_out(ids)
    filt = list(env.get("SRC_FILTER") or ["+<*>"])  # noqa: F821
    for path in files:
        filt.append("-<%s>" % path[len("src/"):])
    env.Replace(SRC_FILTER=filt)  # noqa: F821
    env.Append(CPPDEFINES=[("GUME_GAMES_OUT", env.StringifyMacro(",".join(ids)))])  # noqa: F821
    print("games_out: without %s -- %d source files left out" % (", ".join(ids), len(files)))
