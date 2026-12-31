# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
#
# Part of Braino! -- https://github.com/iamankushpandit/Gume
# Free software under GPL-3.0-or-later. Reusing any part of this file, in
# any work, must keep this notice, credit iamankushpandit as the
# author, and stay under the same licence with corresponding source
# offered. See LICENSE and NOTICE.md.

"""Microsoft's Visual C++ runtime: is it on this Windows, and getting it.

whisper.cpp, llama.cpp and ONNX Runtime are built with Microsoft's compiler
and do not start without these files. Most computers have them because some
other program brought them; a new one may not.

They are Microsoft's, so they come from Microsoft and by its own installer:
nothing is fetched until the adult has said yes to what offer() says, the
file's signature is checked before it is started, it is started with no
switch, so its own window shows Microsoft's terms, and Windows itself asks
for permission. Whoever says no, or has no administrator's rights, makes
games by tapping and typing with the ready parts.

    offer()             None when nothing is needed, else what to tell the adult
    install(fetch)      True when the files are there afterwards

A later way, once something of the maker is published: builds of our own of
whisper.cpp and llama.cpp that carry the runtime inside.
"""

import json
import os
import subprocess
from pathlib import Path

import local

LOCK = Path(__file__).resolve().parent.parent / "versions.lock.json"
# What the adult is told. The page may lay it out; the words are here.
WHY = ("This Windows lacks a part made by Microsoft, the Visual C++ runtime. Hearing, the "
       "voice and the writing model do not start without it. Your yes fetches it from "
       "Microsoft and opens Microsoft's own installer: it shows its terms, and Windows asks "
       "for permission. Without it you can make games by tapping and typing.")


def _pinned():
    return json.loads(LOCK.read_text(encoding="utf-8"))["windows_runtime"]


def _version(path):
    """(14, 44) of a Windows file, or None."""
    if os.name != "nt":
        return None
    import ctypes
    from ctypes import wintypes
    api = ctypes.WinDLL("version", use_last_error=True)
    size = api.GetFileVersionInfoSizeW(str(path), None)
    if not size:
        return None
    data = ctypes.create_string_buffer(size)
    at, length = ctypes.c_void_p(), wintypes.UINT()
    if not api.GetFileVersionInfoW(str(path), 0, size, data) \
            or not api.VerQueryValueW(data, "\\", ctypes.byref(at), ctypes.byref(length)):
        return None
    fixed = ctypes.cast(at, ctypes.POINTER(ctypes.c_uint32 * 13)).contents
    return fixed[2] >> 16, fixed[2] & 0xFFFF


def lacking(folder=None):
    """The files that are missing or too old, by name. Empty elsewhere than
    on Windows."""
    if folder is None and os.name != "nt":
        return []
    folder = Path(folder or Path(os.environ.get("SystemRoot", r"C:\Windows")) / "System32")
    need = _pinned()
    least = tuple(int(n) for n in need["at_least"].split("."))
    out = []
    for name in need["files"]:
        path = folder / name
        if not path.exists() or (_version(path) or (0, 0)) < least:
            out.append(name)
    return out


def offer():
    names = lacking()
    if not names:
        return None
    need = _pinned()
    return {"missing": names, "why": WHY, "what": need["name"], "version": need["version"],
            "bytes": need["size"], "from": "download.visualstudio.microsoft.com (Microsoft)"}


def signed(path):
    """Is this file signed by Microsoft, and unchanged since?"""
    # The name goes in the environment: a quote in a path is then only a letter.
    script = ("$s = Get-AuthenticodeSignature -LiteralPath $env:BRAINO_FILE; "
              "if ($s.Status -eq 'Valid' -and $s.SignerCertificate.Subject -match "
              "'(^|, )O=Microsoft Corporation(,|$)') { exit 0 }; exit 1")
    return subprocess.run(["powershell", "-NoProfile", "-Command", script],
                          env=dict(os.environ, BRAINO_FILE=str(path)), stdin=subprocess.DEVNULL,
                          stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL,
                          **local.no_window()).returncode == 0


def download(fetch):
    """The installer, checked twice: against its checksum, and its signature."""
    need = _pinned()
    file = Path(fetch(need["url"], local.WORK / "downloads" / "VC_redist.x64.exe",
                      need["size"], need["sha256"]))
    if not signed(file):
        file.unlink(missing_ok=True)
        raise OSError("the file is not signed by Microsoft, so it was not started")
    return file


def _open(file):
    """Microsoft's window, with no switch. Its exit code, or None when
    Windows, or whoever looks after it, did not allow it."""
    try:
        return subprocess.run([str(file)], stdin=subprocess.DEVNULL).returncode
    except OSError:
        return None


def install(fetch, log=lambda line: None):
    """Only after the adult's yes. Waits until Microsoft's window is closed."""
    if not lacking():
        return True
    file = download(fetch)
    log("Microsoft's installer is open; it asks what it needs to itself.")
    code = _open(file)
    file.unlink(missing_ok=True)
    left = lacking()
    log("Microsoft's runtime is there." if not left else
        "Microsoft's runtime was not installed (%s). Tapping and typing work without it."
        % ("it was not allowed" if code is None else "its installer ended with %s" % code))
    return not left
