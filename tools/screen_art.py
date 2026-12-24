# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
#
# Part of Braino! -- https://github.com/iamankushpandit/Gume
# Free software under GPL-3.0-or-later. Reusing any part of this file, in
# any work, must keep this notice, credit iamankushpandit as the
# author, and stay under the same licence with corresponding source
# offered. See LICENSE and NOTICE.md.

"""What the mock-ups are drawn with, and how a picture is written.

tools/gen_screens.py cannot be imported without Windows' fonts and map-n-flag,
so nothing in it can be tried in CI. These are the parts of it that keep a run
on an unchanged tree from changing a picture (issue 60): the artwork at the
commit platformio.ini pins or none, the fonts by name or none, and a file
rewritten only when its picture changed. Importing this loads no font and no
artwork, and tools/check_screen_art.py tries each part on every pull request.
"""

from __future__ import annotations

import json
import re
import subprocess
import sys
from pathlib import Path

from PIL import Image, ImageFont

ROOT = Path(__file__).resolve().parent.parent

# Where WSL finds Windows' fonts. On Windows itself PIL looks in the Fonts
# folder by name.
WINDOWS_FONTS = Path("/mnt/c/Windows/Fonts")


def _linked_library(libdeps: Path, name: str) -> Path:
    """Where a `symlink://` lib_deps entry points. PlatformIO copies nothing
    for one, and leaves a <name>.pio-link file naming the folder instead."""
    try:
        uri = json.loads((libdeps / (name + ".pio-link")).read_text())["spec"]["uri"]
    except (OSError, ValueError, KeyError):
        return libdeps / name
    return Path(uri.removeprefix("symlink://")) if uri.startswith("symlink://") else libdeps / name


def _pin(root: Path) -> str | None:
    """The map-n-flag commit platformio.ini pins, or None for a lib_deps
    entry that names no commit (a symlink:// to a local checkout)."""
    pins = set(re.findall(r"map-n-flag\.git#([0-9a-f]{40})",
                          (root / "platformio.ini").read_text(encoding="utf-8")))
    if len(pins) > 1:
        raise SystemExit("platformio.ini pins map-n-flag at %d different commits" % len(pins))
    return pins.pop() if pins else None


def _git(*args: str) -> str | None:
    try:
        return subprocess.run(["git", *args], capture_output=True, text=True,
                              check=True).stdout.strip()
    except (OSError, subprocess.CalledProcessError):
        return None


def _at_pin(lib: Path, pin: str) -> bool:
    """Whether a PlatformIO copy of map-n-flag is exactly the pinned commit,
    with nothing in its sources changed. PlatformIO installs a git lib_deps
    entry as a clone, so the clone can say which commit it is. The clone a
    Windows PlatformIO made has CRLF endings, so the line-ending and mode
    settings are stated rather than left to whichever git reads it: WSL's
    called every file in it modified."""
    same = ("-c", "core.autocrlf=true", "-c", "core.filemode=false", "-C", str(lib))
    return (lib / "tools" / "verify.py").exists() \
        and _git(*same, "rev-parse", "HEAD") == pin \
        and _git(*same, "status", "--porcelain", "--untracked-files=no",
                 "--", "src", "tools") == ""


def host_path(text: str, platform: str = sys.platform) -> Path:
    """A path git wrote down on Windows, as this system spells it: in WSL,
    C:/x is /mnt/c/x."""
    m = re.match(r"([A-Za-z]):[\\/](.*)", text.strip())
    if m and platform != "win32":
        return Path("/mnt") / m.group(1).lower() / m.group(2).replace("\\", "/")
    return Path(text.strip())


def _worktree_copies(root: Path):
    """map-n-flag as installed in every worktree of this repository: a fresh
    worktree has no .pio of its own, and a sibling's is the same bytes when
    it is at the same commit. Read from git's own files rather than `git
    worktree list`, which in WSL cannot follow a worktree made on Windows."""
    dot_git = root / ".git"
    if dot_git.is_file():
        m = re.match(r"gitdir:\s*(.+)", dot_git.read_text(encoding="utf-8"))
        if not m:
            return
        here = host_path(m.group(1))
        common = here / (here / "commondir").read_text(encoding="utf-8").strip() \
            if (here / "commondir").exists() else here
    else:
        common = dot_git
    common = common.resolve()
    trees = [common.parent]
    for gitdir in sorted((common / "worktrees").glob("*/gitdir")):
        trees.append(host_path(gitdir.read_text(encoding="utf-8")).parent)
    for tree in trees:
        yield tree / ".pio" / "libdeps" / "app" / "map-n-flag"


def find_map_n_flag(root: Path = ROOT) -> Path:
    """The tools folder of the map-n-flag the firmware links, at the pinned
    commit. Any other copy draws other artwork -- a stale checkout drew the
    Sign ABC hands blank -- so there is no fallback: no copy, no pictures."""
    libdeps = root / ".pio" / "libdeps" / "app"
    linked = _linked_library(libdeps, "map-n-flag")
    pin = _pin(root)
    if pin is None:
        if (linked / "tools" / "verify.py").exists():
            return linked / "tools"
        raise SystemExit("platformio.ini names no map-n-flag commit and no linked "
                         "copy was found in %s" % libdeps)
    for lib in (libdeps / "map-n-flag", *_worktree_copies(root)):
        if _at_pin(lib, pin):
            return lib / "tools"
    raise SystemExit(
        "map-n-flag at %s (the commit platformio.ini pins) is not installed in this\n"
        "tree or any other worktree of it. Without it the artwork comes out blank\n"
        "or out of date. Install it with:  pio pkg install -e app" % pin[:7])


def system_font(names, size):
    """The first of `names` found, laid out by PIL's basic engine. No
    fallback: a different font is a different picture, and every mock-up
    would change in the diff."""
    for name in names:
        for where in (name, WINDOWS_FONTS / name):
            try:
                return ImageFont.truetype(str(where), size,
                                          layout_engine=ImageFont.Layout.BASIC)
            except OSError:
                continue
    raise SystemExit("none of %s found -- the mock-ups are drawn in Windows' own fonts; "
                     "run this on Windows or in WSL" % ", ".join(names))


def save_png(img, path):
    """Write `img` to `path` unless the file there already holds exactly
    these pixels. Pillow brings its own zlib -- zlib-ng in the Windows
    wheels, plain zlib in the Linux ones -- so the same picture compresses
    to different bytes on the two, and rewriting an unchanged picture made a
    whole folder change in git for nothing. A file's bytes now change only
    when its picture does."""
    try:
        with Image.open(path) as old:
            if old.mode == img.mode and old.size == img.size \
                    and old.tobytes() == img.tobytes():
                return
    except (OSError, ValueError):
        pass
    img.save(path)
