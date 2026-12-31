# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
#
# Part of Braino! -- https://github.com/iamankushpandit/Gume
# Free software under GPL-3.0-or-later. Reusing any part of this file, in
# any work, must keep this notice, credit iamankushpandit as the
# author, and stay under the same licence with corresponding source
# offered. See LICENSE and NOTICE.md.

"""What versions.lock.json pins: fetching it, unpacking it, finding it.

A group is fetched whole: "voice" (hearing and speaking) first, so that the
talk can begin, then "try" (Node, which opens a finished game to test it).
Each folder is named after the checksums of what is in it and is renamed into
place when it is complete, so a folder that is there is whole, and a raised
version gets a new one.

    missing("voice")            what is still to fetch: name, bytes, from, licence
    gather("voice", fetch)      fetch is setup.fetch(url, dest, size, sha256)
    hearing(log), speaking(log) the wrappers over what is there, or None
    node()                      Node's program, or None
    give_runtime(folder)        Microsoft's runtime files beside a program
"""

import hashlib
import json
import os
import platform
import shutil
import subprocess
import tarfile
import zipfile
from pathlib import Path
from urllib.parse import unquote, urlsplit

import local

LOCK = Path(__file__).resolve().parent.parent / "versions.lock.json"
# In the packages and never used here. The first has paths so long that
# Windows could refuse them under a long user name.
NOT_NEEDED = ("onnxruntime/transformers/", "/tests/")


def home():
    return local.WORK / "voice"


def this_computer():
    machine = platform.machine()
    return "%s-%s" % (platform.system(), machine.upper() if os.name == "nt" else machine)


def lock():
    return json.loads(LOCK.read_text(encoding="utf-8"))["parts"]


def computers():
    """Every system the maker is for, named as this_computer() names it."""
    return list(json.loads(LOCK.read_text(encoding="utf-8"))["computers"])


def _runtime_wanted(names):
    system = Path(os.environ.get("SystemRoot", r"C:\Windows")) / "System32"
    return any(not (system / n).exists() for n in names)


def folders(group=None, computer=None):
    """{into: [(part, file), ...]} for this computer. {} when a program of
    the group is not made for it: half a voice is of no use to anybody."""
    computer = computer or this_computer()
    out = {}
    for part in lock():
        if group and part["group"] != group:
            continue
        if "unless" in part:                # Windows' own files, where it lacks them
            if computer in part["files"] and _runtime_wanted(part["unless"]):
                out.setdefault(part["into"], []).append((part, part["files"][computer]))
            continue
        file = part["files"].get(computer) or part["files"].get("any")
        if not file:
            return {}
        out.setdefault(part["into"], []).append((part, file))
    return out


def _place(into, files):
    sums = "".join(sorted(f["sha256"] for _p, f in files))
    return home() / ("%s-%s" % (into, hashlib.sha256(sums.encode("ascii")).hexdigest()[:10]))


def place(into):
    """The folder, if it is there."""
    files = folders().get(into) or _all_of(into)
    folder = _place(into, files) if files else None
    return folder if folder and folder.is_dir() else None


def _all_of(into):
    """One folder's files, whichever group it is of and whatever else lacks."""
    for group in {p["group"] for p in lock()}:
        found = folders(group).get(into)
        if found:
            return found
    return None


def missing(group):
    return [{"what": "%s %s" % (p["name"], p["version"]), "bytes": f["size"],
             "from": urlsplit(f["url"]).hostname, "licence": p["licence"]}
            for into, files in folders(group).items() if not _place(into, files).is_dir()
            for p, f in files]


def _unpack(archive, into):
    if archive.suffix in (".zip", ".whl"):
        with zipfile.ZipFile(archive) as z:
            z.extractall(into, [n for n in z.namelist() if not any(s in n for s in NOT_NEEDED)])
    elif ".tar" in archive.name:
        with tarfile.open(archive) as t:
            t.extractall(into, filter="data")
    else:
        shutil.move(str(archive), str(into / archive.name))


def gather(group, fetch):
    """Fetch what is missing of a group. True when all of it is there; False
    when it is not made for this computer. A failed download raises whatever
    fetch raises, and the next call carries on from it."""
    wanted = folders(group)
    if not wanted:
        return False
    downloads = local.WORK / "downloads"
    # Microsoft's files first: the others are given copies as they arrive.
    for into in sorted(wanted, key=lambda i: i != "runtime-files"):
        files = wanted[into]
        folder = _place(into, files)
        if folder.is_dir():
            continue
        archives = [Path(fetch(f["url"], downloads / unquote(urlsplit(f["url"]).path.split("/")[-1]),
                               f["size"], f["sha256"])) for _p, f in files]
        new = folder.with_name(folder.name + ".new")
        shutil.rmtree(new, ignore_errors=True)
        new.mkdir(parents=True)
        for a in archives:
            _unpack(a, new)
        if into == "runtime-files":
            _signed_by_microsoft(new)
        else:
            for beside in {p.parent for name in ("whisper-server.exe", "onnxruntime.dll")
                           for p in new.rglob(name)}:
                give_runtime(beside)
        new.replace(folder)
        for a in archives:
            a.unlink(missing_ok=True)
        for old in home().glob(into + "-*"):        # an earlier version
            if old != folder:
                shutil.rmtree(old, ignore_errors=True)
    return True


def _runtime_files(folder):
    return [p for p in folder.rglob("*.dll")
            if p.name.lower().startswith(("msvcp140", "vcruntime140", "vcomp140", "concrt140"))]


def _signed_by_microsoft(folder):
    """The package is somebody else's; the files in it must be Microsoft's."""
    files = _runtime_files(folder)
    if not files:
        raise OSError("Microsoft's runtime files are not in the package")
    # The names go in the environment: a quote in a path is then only a letter.
    script = ("$env:BRAINO_FILES -split '\\|' | ForEach-Object { $s = Get-AuthenticodeSignature "
              "-LiteralPath $_; if ($s.Status -ne 'Valid' -or $s.SignerCertificate.Subject "
              "-notmatch 'O=Microsoft Corporation') { exit 1 } }; exit 0")
    done = subprocess.run(["powershell", "-NoProfile", "-Command", script],
                          env=dict(os.environ, BRAINO_FILES="|".join(map(str, files))),
                          stdin=subprocess.DEVNULL, stdout=subprocess.DEVNULL,
                          stderr=subprocess.DEVNULL, **local.no_window())
    if done.returncode:
        raise OSError("a runtime file is not signed by Microsoft")


def give_runtime(folder):
    """Microsoft's runtime files beside a program, where Windows lacks them."""
    there = place("runtime-files") if os.name == "nt" else None
    for file in _runtime_files(there) if there else []:
        if not (Path(folder) / file.name).exists():
            shutil.copyfile(file, Path(folder) / file.name)


def _in(into, name):
    folder = place(into)
    return next(iter(sorted(folder.rglob(name))), None) if folder else None


EXE = ".exe" if os.name == "nt" else ""


def hearing(log=lambda line: None):
    from . import hear
    server, model = _in("whisper", "whisper-server" + EXE), _in("hearing-model", "*.bin")
    return hear.Whisper([server], model, log) if server and model else None


def speaking(log=lambda line: None):
    from . import speak
    packages, voice = place("piper"), _in("speaking-model", "*.onnx")
    return speak.piper(packages, voice, log) if packages and voice else None


def node():
    folder = place("node")
    found = folder and next((p for p in (*folder.glob("*/node.exe"), *folder.glob("*/bin/node"))
                             if p.is_file()), None)
    return found or None
