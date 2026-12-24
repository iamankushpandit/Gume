# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
#
# Part of Braino! -- https://github.com/iamankushpandit/Gume
# Free software under GPL-3.0-or-later. Reusing any part of this file, in
# any work, must keep this notice, credit iamankushpandit as the
# author, and stay under the same licence with corresponding source
# offered. See LICENSE and NOTICE.md.

"""The files a repository check reads: git's list of them, or, in the game
maker's installed copy, the folder's.

Every checker that reads "every file" asks git (`git ls-files`), so that what
it judges is exactly what is committed. The Windows installer of the game
maker (tools/game_maker/installer/) puts the repository's files on a
computer with no git and no .git, and the game maker runs two of these
checks there on the game somebody has just made. In that copy, and only
there, the list is the folder walked: the files the release shipped plus the
game's own. It is never the answer in a checkout, so a check in CI or on a
contributor's machine cannot quietly start reading untracked files.
"""

import os
import subprocess

INSTALLED_FILE = "game-maker-installed.json"

# What an installed copy holds that is not the release's files and not a
# game: what the game maker downloaded and made, Python's caches, and the
# installer's own files.
NOT_FILES = {".game-maker", "__pycache__"}
NOT_TOP = {INSTALLED_FILE, "THIRD-PARTY-LICENSES.txt"}


def installed(root):
    return (os.path.exists(os.path.join(root, INSTALLED_FILE))
            and not os.path.exists(os.path.join(root, ".git")))


def _walked(root):
    out = []
    for here, dirs, files in os.walk(root):
        dirs[:] = sorted(d for d in dirs if d not in NOT_FILES)
        rel = os.path.relpath(here, root).replace(os.sep, "/")
        for name in sorted(files):
            if rel == "." and (name in NOT_TOP or name.startswith("unins")):
                continue
            if name.endswith((".pyc", ".wasm")):
                continue
            out.append(name if rel == "." else rel + "/" + name)
    return out


def tracked(root):
    """Every file of the repository, as paths relative to root with '/'."""
    if installed(root):
        return _walked(root)
    out = subprocess.run(["git", "ls-files", "-z"], cwd=root, capture_output=True, check=True)
    return [p for p in out.stdout.decode("utf-8", "replace").split("\0") if p]
