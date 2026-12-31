# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
#
# Part of Braino! -- https://github.com/iamankushpandit/Gume
# Free software under GPL-3.0-or-later. Reusing any part of this file, in
# any work, must keep this notice, credit iamankushpandit as the
# author, and stay under the same licence with corresponding source
# offered. See LICENSE and NOTICE.md.

"""What an installer of the game maker carries that is built and is in no
repository: the engine's images, which a described game is put into, and
Braino itself for a browser, which plays the whole game in the page.

    python tools/game_maker/setup.py --compiler
    python tools/game_maker/installer/made.py --out dist-made     # builds both

GitHub runs it (game-maker-installer.yml) and hands the folder to build.py,
build_fydeos.py and npm/build.py as --made. It is laid out as it is installed,
under .game-maker/:

    engine/bge-<parts>.wasm and .sha256     every set of one to three parts
    console/braino-web.js and .wasm
    console/THIRD-PARTY-LICENSES.txt        of what is compiled into those two
"""

import argparse
import hashlib
import subprocess
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
ROOT = HERE.parent.parent.parent
CONSOLE = ("braino-web.js", "braino-web.wasm", "THIRD-PARTY-LICENSES.txt")


def images():
    """Every engine image there is to be, from the engine's own list."""
    names = "import sys; sys.path.insert(0, sys.argv[1]); import build; print(*map(build.name, build.sets()), sep='\\n')"
    return subprocess.run([sys.executable, "-B", "-c", names, str(HERE.parent / "engine")], capture_output=True,
                          text=True, check=True).stdout.split()


def files(folder):
    """[(its place in the game maker's folder, the file)], or SystemExit when
    one is missing or is not what its .sha256 says: an installer without them
    would install, open, and make no game."""
    folder, out, bad = Path(folder), [], []
    for name in images():
        wasm, says = folder / "engine" / (name + ".wasm"), folder / "engine" / (name + ".wasm.sha256")
        if not (wasm.is_file() and says.is_file()):
            bad.append("no %s with its .sha256" % wasm)
        elif says.read_text(encoding="ascii").split()[0] != hashlib.sha256(wasm.read_bytes()).hexdigest():
            bad.append("%s is not what its .sha256 says" % wasm)
        out += [wasm, says]
    for name in CONSOLE:
        if not (folder / "console" / name).is_file() or not (folder / "console" / name).stat().st_size:
            bad.append("no %s" % (folder / "console" / name))
        out.append(folder / "console" / name)
    if bad:
        raise SystemExit("made.py: " + "; ".join(bad[:4]))
    return [(".game-maker/" + p.relative_to(folder).as_posix(), p) for p in out]


def make(out):
    sys.path[:0] = [str(HERE.parent), str(ROOT / "tools")]
    import card
    import local
    import third_party
    clang = card.find_clang()
    if not clang or not local.which("emcmake"):
        raise SystemExit("made.py: no Emscripten here; run setup.py --compiler first")
    env = dict(local.tool_env(), CLANG=str(clang))

    def run(*argv):
        print("+ " + " ".join(str(a) for a in argv), flush=True)
        subprocess.run([str(a) for a in argv], cwd=ROOT, env=env, check=True, stdin=subprocess.DEVNULL)
    run(sys.executable, "-B", HERE.parent / "engine" / "build.py", "--out", out / "engine", "--archive")
    built = local.WORK / "build" / "console-for-the-page"
    # Never a test build: that one can be told what to press by a variable.
    run(local.which("emcmake"), "cmake", "-S", ROOT / "host" / "web", "-B", built, "-G", "Ninja",
        "-DCMAKE_BUILD_TYPE=Release", "-DBRAINO_CARD_GAMES=ON", "-DBRAINO_TEST_HOOKS=OFF")
    run(local.which("cmake"), "--build", built, "--target", "braino-web")
    console = out / "console"
    console.mkdir(parents=True, exist_ok=True)
    for name in CONSOLE[:2]:
        (console / name).write_bytes((built / name).read_bytes())
    (console / CONSOLE[2]).write_text(third_party.console_notices() + "\n", encoding="utf-8", newline="\n")


def main():
    ap = argparse.ArgumentParser(description=__doc__.split("\n\n")[0])
    ap.add_argument("--out", required=True, help="the folder to make them in")
    out = Path(ap.parse_args().out).resolve()
    make(out)
    found = files(out)
    print("%d files, %.1f MB" % (len(found), sum(p.stat().st_size for _at, p in found) / 1e6))


if __name__ == "__main__":
    main()
