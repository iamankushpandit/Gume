# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
#
# Part of Braino! -- https://github.com/iamankushpandit/Gume
# Free software under GPL-3.0-or-later. Reusing any part of this file, in
# any work, must keep this notice, credit iamankushpandit as the
# author, and stay under the same licence with corresponding source
# offered. See LICENSE and NOTICE.md.

"""A run of the mock-up generator on an unchanged tree changes no picture.

tools/gen_screens.py used to rewrite pictures over nothing: another system's
Pillow compressed the same pixels to other bytes, a font it did not find gave
way to PIL's own, and an old copy of map-n-flag drew the Sign ABC hands blank
(issue 60). It draws in Windows' fonts, so CI cannot run it, and nothing
would have failed if one of those had come back.

So the parts that hold it still are in tools/screen_art.py, which loads
nothing when it is imported, and this tries each of them:

  - a picture whose pixels are the same is not written again, whatever bytes
    it is stored as; a changed, missing or damaged one is
  - map-n-flag is taken at exactly the commit platformio.ini pins, from this
    tree or another worktree of it, and any other copy is refused
  - a font that is not there is refused

and reads gen_screens.py for a way round them: a picture saved, a font or
artwork found, by anything else. What it cannot tell is a picture that is out
of date because the generator changed and was not run; that takes somebody
running it, and looking.

    python tools/check_screen_art.py
"""

import ast
import os
import subprocess
import sys
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent

problems = []


def expect(what, right):
    if not right:
        problems.append(what)


def refuses(call, *args):
    try:
        call(*args)
    except SystemExit:
        return True
    return False


def pictures(art, Image, folder):
    picture = Image.new("RGB", (40, 30), (18, 20, 26))
    picture.putpixel((3, 4), (52, 254, 128))
    path = folder / "still.png"

    # The other system's file: the same pixels, stored without compression.
    picture.save(path, compress_level=0)
    stored = path.read_bytes()
    art.save_png(picture.copy(), path)
    expect("save_png() rewrites a picture whose pixels are the same", path.read_bytes() == stored)

    changed = picture.copy()
    changed.putpixel((5, 6), (247, 61, 82))
    art.save_png(changed, path)
    with Image.open(path) as now:
        expect("save_png() keeps the old picture when one pixel changed",
               now.tobytes() == changed.tobytes())

    for name, start in (("missing.png", None), ("damaged.png", b"not a picture")):
        there = folder / name
        if start is not None:
            there.write_bytes(start)
        art.save_png(picture, there)
        with Image.open(there) as now:
            expect("save_png() does not write over a %s file" % name[:-4],
                   now.tobytes() == picture.tobytes())


def own_git_settings():
    """Leaves the machine's git settings out of what is tried. Git for Windows
    turns line endings by itself, which would hide a lookup that forgot to
    say how they are to be read."""
    for name in [n for n in os.environ if n.startswith("GIT_")]:
        del os.environ[name]
    os.environ.update(GIT_CONFIG_GLOBAL=os.devnull, GIT_CONFIG_NOSYSTEM="1")


def git(folder, *args):
    out = subprocess.run(["git", "-c", "user.name=check", "-c", "user.email=check@example.invalid",
                          "-C", str(folder), *args], capture_output=True, text=True, check=True)
    return out.stdout.strip()


def library(tree):
    return tree / ".pio" / "libdeps" / "app" / "map-n-flag"


def install(tree, art_source):
    """A copy of map-n-flag in one tree, as PlatformIO leaves it: a clone.
    Returns its commit."""
    lib = library(tree)
    for name, text in (("tools/verify.py", "pass\n"), ("src/hands.h", art_source)):
        (lib / name).parent.mkdir(parents=True, exist_ok=True)
        (lib / name).write_bytes(text.encode("ascii"))
    git(lib, "init", "-q")
    git(lib, "add", "tools", "src")
    git(lib, "commit", "-q", "-m", art_source.strip())
    return git(lib, "rev-parse", "HEAD")


def pin(tree, *commits):
    tree.mkdir(parents=True, exist_ok=True)
    (tree / "platformio.ini").write_text(
        "".join("  https://example.invalid/map-n-flag.git#%s\n" % c for c in commits),
        encoding="utf-8")


def artwork(art, folder):
    main, side = folder / "main", folder / "side"
    old = install(main, "// the hands as they were\n")
    new = install(side, "// the hands\n")

    # A checkout and a worktree of it, as git writes them down.
    entry = main / ".git" / "worktrees" / "side"
    entry.mkdir(parents=True)
    (entry / "gitdir").write_text("%s\n" % (side / ".git").as_posix(), encoding="utf-8")
    (entry / "commondir").write_text("../..\n", encoding="utf-8")
    (side / ".git").write_text("gitdir: %s\n" % entry.as_posix(), encoding="utf-8")

    def found(tree, where):
        try:
            return art.find_map_n_flag(tree).resolve() == (library(where) / "tools").resolve()
        except SystemExit:
            return False

    pin(main, new)
    pin(side, new)
    expect("find_map_n_flag() does not take this tree's copy at the pinned commit", found(side, side))
    expect("find_map_n_flag() does not take a worktree's copy when its own is at another commit",
           found(main, side))
    pin(side, old)
    expect("find_map_n_flag() does not take the main checkout's copy from a worktree",
           found(side, main))

    pin(main, "0" * 40)
    expect("find_map_n_flag() takes a copy at another commit", refuses(art.find_map_n_flag, main))
    pin(main, old, new)
    expect("find_map_n_flag() picks one of two pinned commits", refuses(art.find_map_n_flag, main))

    # A clone made on Windows, read by WSL's git: its lines end in CRLF, and as
    # every file's time looks changed there, git reads what is in it.
    pin(side, new)
    hands = library(side) / "src" / "hands.h"
    hands.unlink()
    git(library(side), "-c", "core.autocrlf=true", "checkout", "--", "src")
    os.utime(hands, (1, 1))
    expect("the trial's own clone has no Windows line endings", hands.read_bytes() == b"// the hands\r\n")
    expect("find_map_n_flag() refuses a clone whose lines end as Windows ends them", found(side, side))
    hands.write_bytes(b"// two hands\r\n")
    expect("find_map_n_flag() takes a copy whose artwork was changed", refuses(art.find_map_n_flag, side))

    bare = folder / "bare"
    pin(bare, new)
    (library(bare) / "tools").mkdir(parents=True)
    (library(bare) / "tools" / "verify.py").write_text("pass\n", encoding="utf-8")
    expect("find_map_n_flag() takes a copy that cannot say which commit it is",
           refuses(art.find_map_n_flag, bare))

    for text, platform, want in (("C:/GUme/.git", "linux", "/mnt/c/GUme/.git"),
                                 ("D:\\a\\b\n", "linux", "/mnt/d/a/b"),
                                 ("C:/GUme/.git", "win32", "C:/GUme/.git"),
                                 ("/srv/GUme/.git", "linux", "/srv/GUme/.git")):
        expect("host_path() reads %r on %s as %s" % (text, platform, art.host_path(text, platform)),
               art.host_path(text, platform) == Path(want))


def ways_round():
    """gen_screens.py may find artwork and fonts, and write pictures, only
    through screen_art.py."""
    with open(ROOT / "tools" / "gen_screens.py", encoding="utf-8") as handle:
        tree = ast.parse(handle.read())
    for node in ast.walk(tree):
        if isinstance(node, ast.Call) and getattr(node.func, "attr", "") in (
                "save", "truetype", "load_default", "load_path"):
            problems.append("gen_screens.py:%d calls %s() itself; use save_png() or system_font() "
                            "from screen_art.py" % (node.lineno, node.func.attr))
        if isinstance(node, ast.Assign) and getattr(node.targets[0], "id", "") == "MNF_TOOLS":
            expect("gen_screens.py:%d finds map-n-flag by itself, not with find_map_n_flag()"
                   % node.lineno, ast.unparse(node.value) == "find_map_n_flag()")


def main():
    try:
        from PIL import Image
    except ImportError:
        print("check_screen_art: needs Pillow (python -m pip install pillow)")
        return 1
    import screen_art as art

    own_git_settings()
    with tempfile.TemporaryDirectory(prefix="braino-screen-art-") as folder:
        pictures(art, Image, Path(folder))
        artwork(art, Path(folder))
    expect("system_font() gives another font for one that is not there",
           refuses(art.system_font, ("no-such-font.ttf",), 13))
    ways_round()

    if problems:
        print("check_screen_art: %d problem(s)" % len(problems))
        for problem in problems:
            print("  - " + problem)
        return 1
    print("check_screen_art: an unchanged picture is left alone, and artwork and fonts are the "
          "right ones or none.")
    return 0


if __name__ == "__main__":
    sys.exit(main())
