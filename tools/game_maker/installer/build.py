#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
#
# Part of Braino! -- https://github.com/iamankushpandit/Gume
# Free software under GPL-3.0-or-later. Reusing any part of this file, in
# any work, must keep this notice, credit iamankushpandit as the
# author, and stay under the same licence with corresponding source
# offered. See LICENSE and NOTICE.md.

"""Build the game maker's Windows installer, from this commit.

    python tools/game_maker/installer/build.py --out dist-maker
    python tools/game_maker/installer/build.py --out dist-maker --cache DIR
    python tools/game_maker/installer/build.py --out dist-maker --stage-only

It writes braino-<version>-game-maker-windows-x64.exe and its .sha256 into
--out. GitHub Actions runs it (game-maker-installer.yml); nothing it makes
is kept in the repository. What goes in:

  - The repository's files at HEAD (`git archive`, so only what is
    committed), without site/, docs/ and cases/ -- the website, its pictures
    and the printable cases, 47 MB of the 52, none of which the maker reads
    -- and without .claude/ and .vscode/, an agent's and an editor's settings.
  - A Python to run it on: python-build-standalone's CPython, the build and
    checksum tools/game_maker/setup.ps1 pins, so a checkout and an install run
    on the same Python. Its debug files, its tests and Tk are left out.
  - game-maker-installed.json, which tells the game maker it is an installed
    copy (tools/game_maker/local.py), and THIRD-PARTY-LICENSES.txt.

What does not go in is what the owner decided is fetched on the first start,
at the person's request: the coding model, the compiler and the rest
(tools/game_maker/setup.py). The installer stays small and the first start
says how big that download is before it starts.

The installer is made by Inno Setup's ISCC from braino-game-maker.iss beside
this file. --stage-only stops before ISCC: the folder in --out/stage is then
exactly what the installer would put on a computer.
"""

import argparse
import hashlib
import json
import os
import re
import shutil
import subprocess
import sys
import tarfile
import urllib.request
from pathlib import Path

HERE = Path(__file__).resolve().parent
ROOT = HERE.parent.parent.parent
sys.path.insert(0, str(ROOT / "tools"))
import third_party  # noqa: E402  (path set immediately above)
sys.path.insert(0, str(HERE))
import made  # noqa: E402
ISS = HERE / "braino-game-maker.iss"

# Left out of the copy: nothing the game maker reads, and most of the bytes.
LEFT_OUT = ("site", "docs", "cases", ".claude", ".vscode")

# Left out of the Python: debug symbols, the test suite, and Tk, which
# nothing in the game maker uses (its page is in the browser).
PY_LEFT_OUT_DIRS = ("Lib/test", "Lib/idlelib", "Lib/tkinter", "Lib/turtledemo", "tcl")
PY_LEFT_OUT_FILES = re.compile(
    r"(\.pdb$|^DLLs/_tkinter\.pyd$|^DLLs/t(cl|k)86t\.dll$|^DLLs/_test\w*\.pyd$|"
    r"^DLLs/_ctypes_test\.pyd$|^DLLs/xxlimited\w*\.pyd$|^Lib/turtle\.py$)")

def say(text=""):
    print(text, flush=True)


def die(text):
    sys.stderr.write("build.py: %s\n" % text)
    sys.exit(1)


def version():
    text = (ROOT / "include" / "AppVersion.h").read_text(encoding="utf-8")
    m = re.search(r'#define\s+BRAINO_VERSION\s+"([^"]+)"', text)
    if not m:
        die("no BRAINO_VERSION in include/AppVersion.h")
    return m.group(1)


def git(*args):
    return subprocess.run(["git", *args], cwd=ROOT, capture_output=True, text=True,
                          check=True).stdout.strip()


def python_pin():
    """(release, version, archive name, url, sha256) for Windows x64, read from
    setup.ps1, so the pin is stated once."""
    text = (ROOT / "tools" / "game_maker" / "setup.ps1").read_text(encoding="utf-8")
    release = re.search(r'^\$Release = "(\d+)"', text, re.M).group(1)
    ver = re.search(r'^\$Version = "([\d.]+)"', text, re.M).group(1)
    m = re.search(r'"AMD64" = @\("([\w-]+)", "([0-9a-f]{64})"', text)
    triple, sha = m.group(1), m.group(2)
    name = "cpython-%s+%s-%s-install_only.tar.gz" % (ver, release, triple)
    url = ("https://github.com/astral-sh/python-build-standalone/releases/download/%s/%s"
           % (release, name.replace("+", "%2B")))
    return release, ver, name, url, sha


def sha256(path):
    h = hashlib.sha256()
    with open(path, "rb") as f:
        for block in iter(lambda: f.read(1 << 20), b""):
            h.update(block)
    return h.hexdigest()


def stage_tree(stage):
    """The repository at HEAD, as git has it, without LEFT_OUT."""
    say("The repository at %s, without %s" % (git("rev-parse", "--short", "HEAD"),
                                             ", ".join(LEFT_OUT)))
    archive = stage.parent / "tree.tar"
    spec = ["."] + [":(exclude)%s" % d for d in LEFT_OUT]
    with open(archive, "wb") as out:
        subprocess.run(["git", "archive", "--format=tar", "HEAD", "--", *spec], cwd=ROOT,
                       stdout=out, check=True)
    with tarfile.open(archive) as t:
        t.extractall(stage, filter="data")
    archive.unlink()


def stage_python(stage, cache):
    release, ver, name, url, sha = python_pin()
    cache.mkdir(parents=True, exist_ok=True)
    archive = cache / name
    if not archive.exists():
        say("Downloading %s" % url)
        part = archive.with_name(archive.name + ".part")
        with urllib.request.urlopen(url, timeout=120) as r, open(part, "wb") as out:
            shutil.copyfileobj(r, out)
        part.replace(archive)
    got = sha256(archive)
    if got != sha:
        archive.unlink()
        die("%s is not the file setup.ps1 pins (sha256 %s, not %s); it was deleted"
            % (archive, got, sha))
    say("Python %s (%s): sha256 %s" % (ver, release, sha))
    runtime = stage / ".game-maker" / "runtime"
    runtime.mkdir(parents=True, exist_ok=True)
    with tarfile.open(archive) as t:
        t.extractall(runtime, filter="data")
    py = runtime / "python"
    for d in PY_LEFT_OUT_DIRS:
        shutil.rmtree(py / d, ignore_errors=True)
    for path in sorted(py.rglob("*")):
        rel = path.relative_to(py).as_posix()
        if path.is_file() and PY_LEFT_OUT_FILES.search(rel):
            path.unlink()
    return ver, release


def same_text(a, b):
    return third_party.read_text(a) == third_party.read_text(b)


def kept(name):
    """The kept texts of the entry the installer carries as `name`."""
    for lib in third_party.LIBRARIES:
        if lib.installer == name:
            return lib
    die("tools/third_party.py has no entry the installer carries as %s" % name)


def notices(stage, py_version, py_release, inno_licence):
    """THIRD-PARTY-LICENSES.txt: what the installer carries that is not
    Braino's, written by tools/third_party.py from the licence texts kept in
    tools/third_party/licences/. Before it is written, what is being bundled
    is held to what those texts are for: the Python's own LICENSE.txt, the
    version each part the bundled Python can report says, and the
    license.txt of the Inno Setup making the installer."""
    py = stage / ".game-maker" / "runtime" / "python"
    cpython = kept("cpython")
    if (py_version, py_release) != (cpython.version, third_party.python_release()):
        die("bundling CPython %s (%s); tools/third_party.py keeps the texts for %s (%s)"
            % (py_version, py_release, cpython.version, third_party.python_release()))
    for rel, _ in cpython.texts:
        if not same_text(py / rel, Path(third_party.text_dir(cpython)) / rel):
            die("the bundled Python's %s is not the one kept in tools/third_party/licences/"
                % rel)
    reported = [p for p in third_party.PY_PARTS if p.reports]
    script = "import ssl, sqlite3, zlib, pyexpat, _decimal\n" + "".join(
        "print(%s)\n" % p.reports for p in reported)
    got = subprocess.run([str(py / "python.exe"), "-I", "-c", script], capture_output=True,
                         text=True, check=True).stdout.split()
    for part, version in zip(reported, got):
        if version != part.version:
            die("the bundled Python carries %s %s; tools/third_party.py keeps the texts for %s"
                % (part.name, version, part.version))
        say("%s %s, as the bundled Python reports it" % (part.name, version))
    if inno_licence:
        inno = kept("inno-setup")
        for rel, _ in inno.texts:
            if not same_text(inno_licence, Path(third_party.text_dir(inno)) / rel):
                die("%s is not the Inno Setup licence kept in tools/third_party/licences/"
                    % inno_licence)
    (stage / "THIRD-PARTY-LICENSES.txt").write_text(third_party.installer_notices() + "\n",
                                                    encoding="utf-8", newline="\r\n")


def first_download():
    """How much the first start downloads at most: setup.py's own sizes for
    Windows x64 with the default model, never a number typed in here."""
    sys.path.insert(0, str(ROOT / "tools" / "game_maker"))
    import model
    import setup
    n = setup.PIP_MB * 1e6 + setup.EMSDK_MB * 1e6 + setup.FREETYPE[1]
    n += sum(size for _url, size, _sha in setup.LIBRARIES.values())
    n += model.LLAMA_BUILDS[("Windows", "AMD64")][1] + model.MODELS["default"]["size"]
    return "%.1f GB" % (n / 1e9)


def find_iscc(given):
    candidates = [given, os.environ.get("ISCC"), shutil.which("iscc"), shutil.which("ISCC")]
    for base in (os.environ.get("ProgramFiles(x86)"), os.environ.get("ProgramFiles"),
                 os.path.join(os.environ.get("LOCALAPPDATA", ""), "Programs")):
        if base:
            candidates.append(os.path.join(base, "Inno Setup 6", "ISCC.exe"))
    for c in candidates:
        if c and os.path.isfile(c):
            return c
    return None


def numeric(ver):
    """Windows wants four numbers for a file's version: the release's three and a 0."""
    parts = re.findall(r"\d+", ver.split("-")[0])[:3]
    return ".".join(parts + ["0"] * (4 - len(parts)))


def main():
    ap = argparse.ArgumentParser(description=__doc__.split("\n\n")[0])
    ap.add_argument("--out", required=True, help="where the installer and its .sha256 go")
    ap.add_argument("--cache", help="where the pinned Python archive is kept between builds "
                                    "(default: --out/cache); it is checked every time")
    ap.add_argument("--iscc", help="Inno Setup's ISCC.exe")
    ap.add_argument("--made", help="the folder made.py filled: the engine and the console for the page. "
                                   "Without it the installer has neither, and makes no game")
    ap.add_argument("--stage-only", action="store_true", help="stop before making the installer")
    opts = ap.parse_args()

    ver = version()
    out = Path(opts.out).resolve()
    stage = out / "stage"
    shutil.rmtree(stage, ignore_errors=True)
    stage.mkdir(parents=True)
    iscc = None if opts.stage_only else find_iscc(opts.iscc)
    if not opts.stage_only and not iscc:
        die("no Inno Setup 6 (ISCC.exe) found; install it, or pass --iscc")
    if not opts.stage_only and not opts.made:
        die("no --made: an installer without the engine makes no game (made.py builds it)")

    stage_tree(stage)
    py_ver, py_release = stage_python(stage, Path(opts.cache) if opts.cache else out / "cache")
    inno_licence = Path(iscc).with_name("license.txt") if iscc else None
    notices(stage, py_ver, py_release,
            inno_licence if inno_licence and inno_licence.exists() else None)
    for at, path in made.files(opts.made) if opts.made else ():
        (stage / at).parent.mkdir(parents=True, exist_ok=True)
        shutil.copyfile(path, stage / at)
    commit = git("rev-parse", "--short", "HEAD")
    (stage / "game-maker-installed.json").write_text(json.dumps(
        {"version": ver, "commit": commit, "python": "%s+%s" % (py_ver, py_release)},
        indent=1) + "\n", encoding="utf-8")
    files = [p for p in stage.rglob("*") if p.is_file()]
    say("Staged %d files, %.0f MB, in %s" % (len(files), sum(p.stat().st_size for p in files) / 1e6,
                                          stage))
    if opts.stage_only:
        return 0

    base = "braino-%s-game-maker-windows-x64" % ver
    say("Making %s.exe with %s" % (base, iscc))
    subprocess.run([iscc, "/Qp", "/DAppVersion=%s" % ver, "/DNumericVersion=%s" % numeric(ver),
                    "/DCommit=%s" % commit, "/DStageDir=%s" % stage, "/DOutputDir=%s" % out,
                    "/DOutputBase=%s" % base, "/DDownloadSize=%s" % first_download(), str(ISS)],
                   check=True)
    print(flush=True)  # /Qp's progress line ends without a newline
    exe = out / (base + ".exe")
    digest = sha256(exe)
    (out / (base + ".exe.sha256")).write_text("%s  %s\n" % (digest, exe.name), encoding="utf-8",
                                               newline="\n")
    say("%s: %.1f MB, sha256 %s" % (exe.name, exe.stat().st_size / 1e6, digest))
    return 0


if __name__ == "__main__":
    sys.exit(main())
