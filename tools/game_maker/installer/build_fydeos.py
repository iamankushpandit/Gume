#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
#
# Part of Braino! -- https://github.com/iamankushpandit/Gume
# Free software under GPL-3.0-or-later. Reusing any part of this file, in
# any work, must keep this notice, credit iamankushpandit as the
# author, and stay under the same licence with corresponding source
# offered. See LICENSE and NOTICE.md.

"""Build the game maker's installer for FydeOS and ChromeOS, from this commit.

    python tools/game_maker/installer/build_fydeos.py --out dist-maker

It writes braino-<version>-game-maker-fydeos.sh and its .sha256 into --out.
GitHub Actions runs it (game-maker-installer.yml), and installs, starts and
uninstalls what it makes in a Debian container before anything keeps it;
nothing it makes is kept in the repository.

The installer is one shell script: fydeos/install.sh beside this file, with
four values filled in, then the game maker as a .tar.gz. A script rather
than a .deb, because:

  - the game maker writes where it is installed (the games made in wasm/,
    everything it downloads in .game-maker/), so it is installed for one
    person in their own folder, ~/.local/share/braino-game-maker, as the
    Windows installer does; a .deb would put it where only root may write;
  - the launcher's own Uninstall, for a .deb, removes it without a word,
    where this one's uninstaller asks before it deletes the coding model and
    the games made;
  - one file works on x86_64 and ARM64: it fetches the Python setup.sh pins
    for the machine it is on, rather than carrying one per architecture.

What goes in the .tar.gz: the repository's files at HEAD (`git archive`, so
only what is committed, with their modes), without site/, docs/ and cases/,
which the game maker does not read, and game-maker-installed.json, which
tells it it is an installed copy (tools/game_maker/local.py). Nobody else's
software is in it: its Python is downloaded at install, from
python-build-standalone, checked against setup.sh's checksum, and carries
its own licence (.game-maker/runtime/python/). The coding model and the
compiler are the first start's, and only when its button is pressed
(tools/game_maker/setup.py).
"""

import argparse
import gzip
import hashlib
import io
import json
import re
import subprocess
import sys
import tarfile
from pathlib import Path

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))

import build  # noqa: E402  (the Windows build: the version, git, what is left out)

ROOT = build.ROOT
HEAD = HERE / "fydeos" / "install.sh"


def say(text=""):
    print(text, flush=True)


def python_pin():
    """(release, version) as tools/game_maker/setup.sh pins them."""
    text = (ROOT / "tools" / "game_maker" / "setup.sh").read_text(encoding="utf-8")
    release = re.search(r"^RELEASE=(\d+)$", text, re.M).group(1)
    ver = re.search(r"^VERSION=([\d.]+)$", text, re.M).group(1)
    return release, ver


def payload(ref, version, commit, when, platform="fydeos", extra=()):
    """The repository at ref, without build.LEFT_OUT, plus the marker and what
    made.files() names, as one .tar.gz. Read from git's own tar, so every file keeps the mode git has for
    it whatever this computer's file system can hold."""
    spec = ["."] + [":(exclude)%s" % d for d in build.LEFT_OUT]
    tree = subprocess.run(["git", "archive", "--format=tar", ref, "--", *spec], cwd=ROOT,
                          capture_output=True, check=True).stdout
    release, py_ver = python_pin()
    marker = json.dumps({"version": version, "commit": commit, "platform": platform,
                         "python": "%s+%s" % (py_ver, release)}, indent=1).encode() + b"\n"
    out = io.BytesIO()
    count = 0
    with gzip.GzipFile(fileobj=out, mode="wb", mtime=when, compresslevel=9) as gz:
        with tarfile.open(fileobj=gz, mode="w", format=tarfile.PAX_FORMAT) as dest, \
                tarfile.open(fileobj=io.BytesIO(tree)) as src:
            for member in src:
                member.uid = member.gid = 0
                member.uname = member.gname = ""
                member.pax_headers = {}
                dest.addfile(member, src.extractfile(member) if member.isreg() else None)
                count += member.isreg()
            for name, data in [("game-maker-installed.json", marker)] + [(at, p.read_bytes()) for at, p in extra]:
                info = tarfile.TarInfo(name)
                info.size, info.mode, info.mtime = len(data), 0o644, when
                dest.addfile(info, io.BytesIO(data))
                count += 1
    return out.getvalue(), count


def head(version, commit, digest):
    """install.sh with its four values; PAYLOAD_LINE is the line after it."""
    text = HEAD.read_text(encoding="utf-8").replace("\r\n", "\n")
    if not text.endswith("exit 0\n"):
        sys.exit("build_fydeos.py: %s must end with `exit 0`, or sh would run "
                 "into the payload" % HEAD.relative_to(ROOT))
    for key, value in (("VERSION", version), ("COMMIT", commit), ("PAYLOAD_SHA256", digest)):
        text = text.replace("@%s@" % key, value)
    lines = text.count("\n") + 1
    return text.replace("@PAYLOAD_LINE@", str(lines)).encode("utf-8")


def first_download():
    """How much the first start downloads at most on Linux x86_64 with the
    usual model: setup.py's own sizes, never a number typed in here."""
    sys.path.insert(0, str(ROOT / "tools" / "game_maker"))
    import model
    import setup
    n = setup.PIP_MB * 1e6 + setup.EMSDK_MB * 1e6 + setup.FREETYPE[1]
    n += sum(size for _url, size, _sha in setup.LIBRARIES.values())
    n += model.LLAMA_BUILDS[("Linux", "x86_64")][1] + model.MODELS["default"]["size"]
    return "%.1f GB" % (n / 1e9)


def main():
    ap = argparse.ArgumentParser(description=__doc__.split("\n\n")[0])
    ap.add_argument("--out", required=True, help="where the installer and its .sha256 go")
    ap.add_argument("--ref", default="HEAD",
                    help="the commit to pack (default HEAD); `git stash create` names one "
                         "with uncommitted changes in it, to try them")
    ap.add_argument("--made", help="the folder made.py filled: the engine and the console for the page; "
                                   "without it the game maker makes no game")
    opts = ap.parse_args()

    version = build.version()
    commit = build.git("rev-parse", "--short", opts.ref)
    when = int(build.git("log", "-1", "--format=%ct", opts.ref))
    out = Path(opts.out).resolve()
    out.mkdir(parents=True, exist_ok=True)

    say("The repository at %s, without %s" % (commit, ", ".join(build.LEFT_OUT)))
    data, count = payload(opts.ref, version, commit, when, extra=build.made.files(opts.made) if opts.made else ())
    digest = hashlib.sha256(data).hexdigest()
    say("The game maker: %d files, %.1f MB packed, sha256 %s" % (count, len(data) / 1e6, digest))

    name = "braino-%s-game-maker-fydeos.sh" % version
    script = out / name
    script.write_bytes(head(version, commit, digest) + data)
    script.chmod(0o755)
    whole = build.sha256(script)
    (out / (name + ".sha256")).write_text("%s  %s\n" % (whole, name), encoding="utf-8",
                                          newline="\n")
    say("%s: %.1f MB, sha256 %s" % (name, script.stat().st_size / 1e6, whole))
    say("Its first start downloads at most %s on x86_64 with the usual model." % first_download())
    return 0


if __name__ == "__main__":
    sys.exit(main())
