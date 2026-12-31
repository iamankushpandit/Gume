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

On a Windows without Microsoft's runtime the wrappers are None too, because
their programs would not start: runtime.py says what is missing.
"""

import hashlib
import io
import json
import os
import platform
import shutil
import tarfile
import zipfile
from pathlib import Path
from urllib.parse import unquote, urlsplit

import local

from . import runtime

LOCK = Path(__file__).resolve().parent.parent / "versions.lock.json"
# In the packages and never used here. The first has paths so long that
# Windows could refuse them under a long user name.
NOT_NEEDED = ("onnxruntime/transformers/", "/tests/")


EXE = ".exe" if os.name == "nt" else ""


def home():
    return local.WORK / "voice"


def this_computer():
    machine = platform.machine()
    return "%s-%s" % (platform.system(), machine.upper() if os.name == "nt" else machine)


def whole_lock():
    return json.loads(LOCK.read_text(encoding="utf-8"))


def lock():
    whole = whole_lock()
    out = whole["parts"]
    ear, mouth = (os.environ.get("BRAINO_%s_MODEL" % w) for w in ("HEARING", "SPEAKING"))
    if ear:
        out = [p for p in out if p["into"] != "hearing-model"] \
            + [next(m for m in whole["other_hearing_models"] if m["name"] == ear)]
    if mouth:
        out = [p for p in out if p["into"] != "speaking-model"] + whole["other_speaking_models"][mouth]
    return out


def computers():
    """Every system the maker is for, named as this_computer() names it."""
    return list(json.loads(LOCK.read_text(encoding="utf-8"))["computers"])


def folders(group=None, computer=None):
    """{into: [(part, file), ...]} for this computer. {} when a program of
    the group is not made for it: half a voice is of no use to anybody."""
    computer = computer or this_computer()
    out = {}
    for part in lock():
        if group and part["group"] != group:
            continue
        if not computer.startswith(part.get("only", "")):
            continue
        file = part["files"].get(computer) or part["files"].get("any")
        if not file:
            return {}
        out.setdefault(part["into"], []).append((part, file))
    return out


def _place(into, files):
    sums = "".join(sorted(f.get("sha256") or f["git"] for _p, f in files))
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


# What the adult is told. The page may lay it out; the words are here.
WHY = ("The maker can hear and speak, with programs that run on this computer. They are not here "
       "yet. Your yes fetches them from their makers' pages (GitHub, Hugging Face, the Python "
       "Package Index and, on Linux, Debian) and checks each file. Without them you can make games by tapping and typing.")


def offer():
    left = missing("voice")
    return {"why": WHY, "what": "hearing and a voice", "bytes": sum(m["bytes"] for m in left)} if left else None


def _inside_deb(archive):
    """A Debian package is an `ar` archive: 60 bytes about each member, then
    the member, and the files are in the one called data.tar.something."""
    data = archive.read_bytes()
    at = 8
    while at + 60 <= len(data):
        size = int(data[at + 48:at + 58])
        if data[at:at + 9] == b"data.tar.":
            return io.BytesIO(data[at + 60:at + 60 + size])
        at += 60 + size + size % 2
    raise OSError("%s holds no files" % archive.name)


def _fetch(fetch, f, dest):
    """What fetch() brings, checked by it, or by the name git gives the file
    where its publisher states only that."""
    file = Path(fetch(f["url"], dest, f["size"], f.get("sha256")))
    if "git" in f:
        data = file.read_bytes()
        if hashlib.sha1(b"blob %d\0" % len(data) + data).hexdigest() != f["git"]:
            file.unlink()
            raise OSError("%s is not the file that was published" % file.name)
    return file


def lend(folder):
    """libgomp beside a Linux program, which looks there first. Nothing to do
    elsewhere."""
    lib = place("libgomp")
    if lib and folder:
        found = next(p for p in lib.rglob("libgomp.so.1.*") if not p.is_symlink())
        shutil.copyfile(found, Path(folder) / "libgomp.so.1")


def _unpack(archive, into):
    if archive.suffix in (".zip", ".whl"):
        with zipfile.ZipFile(archive) as z:
            z.extractall(into, [n for n in z.namelist() if not any(s in n for s in NOT_NEEDED)])
    elif archive.suffix == ".deb":
        with tarfile.open(fileobj=_inside_deb(archive)) as t:
            t.extractall(into, filter="data")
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
    for into, files in wanted.items():
        folder = _place(into, files)
        if folder.is_dir():
            continue
        archives = [_fetch(fetch, f, downloads / unquote(urlsplit(f["url"]).path.split("/")[-1]))
                    for _p, f in files]
        new = folder.with_name(folder.name + ".new")
        shutil.rmtree(new, ignore_errors=True)
        new.mkdir(parents=True)
        for a in archives:
            _unpack(a, new)
        new.replace(folder)
        for a in archives:
            a.unlink(missing_ok=True)
        for old in home().glob(into + "-*"):        # an earlier version
            if old != folder:
                shutil.rmtree(old, ignore_errors=True)
    server = _in("whisper", "whisper-server" + EXE)
    lend(server and server.parent)
    return True


def own_llama():
    """The entry of the llama.cpp made for this computer when the publisher's
    is too new for its C library; None anywhere else."""
    own = json.loads(LOCK.read_text(encoding="utf-8"))["llama_debian12"]
    name, version = platform.libc_ver()
    if this_computer() != own["computer"] or name != "glibc":
        return None
    here, needs = ([int(n) for n in v.split(".")[:2]] for v in (version, own["older_than_glibc"]))
    return own if here < needs else None


def own_llama_archive():
    """That build's file, if it came with the maker or can be fetched: a path,
    an address, or None. setup checks it either way."""
    own = own_llama()
    if not own or not own["sha256"]:
        return None
    for place_ in (os.environ.get("BRAINO_LLAMA_ARCHIVE"), local.WORK / "downloads" / own["file"]):
        if place_ and Path(place_).is_file():
            return Path(place_)
    return own["url"] or None


def no_writing_model():
    """Why the writing model cannot start on this computer, in words for the
    page; None when it can."""
    import model
    if own_llama() and not model.server_exe() and not own_llama_archive():
        return ("The writing model cannot start on this computer: its Linux is older than the "
                "program that runs the model needs. Hearing and the voice work.")
    return None


def _in(into, name):
    folder = place(into)
    return next(iter(sorted(folder.rglob(name))), None) if folder else None


def hearing(log=lambda line: None):
    from . import hear
    if runtime.lacking():
        return None
    server, model = _in("whisper", "whisper-server" + EXE), _in("hearing-model", "*.bin")
    return hear.Whisper([server], model, log) if server and model else None


def speaking(log=lambda line: None):
    from . import speak
    if runtime.lacking():
        return None
    packages, voice = place("piper"), _in("speaking-model", "*.onnx")
    return speak.piper(packages, voice, log) if packages and voice else None


def node():
    folder = place("node")
    found = folder and next((p for p in (*folder.glob("*/node.exe"), *folder.glob("*/bin/node"))
                             if p.is_file()), None)
    return found or None
