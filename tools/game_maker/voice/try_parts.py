# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
#
# Part of Braino! -- https://github.com/iamankushpandit/Gume
# Free software under GPL-3.0-or-later. Reusing any part of this file, in
# any work, must keep this notice, credit iamankushpandit as the
# author, and stay under the same licence with corresponding source
# offered. See LICENSE and NOTICE.md.

"""The real programs, tried on a computer like a player's. GitHub runs this
(game-maker-parts.yml); it downloads about 260 MB.

    try_parts.py fetch      what versions.lock.json pins, and llama.cpp
    try_parts.py start      every program starts and says its version
    try_parts.py talk       the voice speaks, the ear hears it, nothing is left
    try_parts.py watch      the same talk, with every file opened and every
                            address spoken to read from strace (Linux)

watch is what "no sound and no word leaves this computer or is kept" rests
on. test_voice.py sees only what Python itself opens; strace sees what
whisper.cpp, Piper and ONNX Runtime do.
"""

import re
import subprocess
import sys
import tempfile
from pathlib import Path

MAKER = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(MAKER))

import local  # noqa: E402
import model  # noqa: E402
from voice import parts  # noqa: E402

CALLS = ("?open,openat,?openat2,?creat,?mkdir,mkdirat,?rename,?renameat,renameat2,"
         "?link,linkat,?symlink,symlinkat,connect,bind,sendto,sendmsg,?sendmmsg")
# Written to and never a file with something in it.
NOWHERE = ("/dev/null", "/dev/tty")


def faults(lines):
    """What a strace log shows that must not be: a file opened to be written,
    or an address that is not this computer."""
    out = []
    for line in lines:
        call = re.search(r"\b([a-z_0-9]+)\((.*)", line)
        if not call:
            continue
        name, rest = call.groups()
        # A refused connection is a fault too: it was tried. A file that could
        # not be opened holds nothing.
        failed = re.search(r"= -1 [A-Z]", rest)
        path = re.search(r'"([^"]*)"', rest)
        if name in ("open", "openat", "openat2", "creat"):
            if (name == "creat" or re.search(r"O_WRONLY|O_RDWR|O_CREAT|O_TMPFILE", rest)) \
                    and not failed and path and path.group(1) not in NOWHERE:
                out.append("writes " + path.group(1))
        elif name in ("mkdir", "mkdirat", "rename", "renameat", "renameat2", "link", "linkat",
                      "symlink", "symlinkat"):
            if not failed:
                out.append("makes " + (path.group(1) if path else line.strip()))
        elif "AF_INET" in rest:
            at = re.search(r'inet_addr\("([^"]+)"\)|inet_pton\(AF_INET6, "([^"]+)"', rest)
            to = (at.group(1) or at.group(2)) if at else "?"
            if not (to.startswith("127.") or to in ("::1", "::ffff:127.0.0.1")):
                out.append("%s %s" % (name, to))
    return out


def fetch():
    import setup
    for group in ("voice", "try"):
        for m in parts.missing(group):
            print("%-60s %7.1f MB  %s" % (m["what"], m["bytes"] / 1e6, m["from"]), flush=True)
        if not parts.gather(group, setup.fetch):
            sys.exit("%s: nothing is published for %s" % (group, parts.this_computer()))
        assert not parts.missing(group)
    setup.llama()
    parts.give_runtime(model.server_exe().parent)
    print("Microsoft's runtime files: %s" % (
        "fetched, because Windows here lacks them" if parts.place("runtime-files") else "not needed here"))


def start():
    ear = parts.hearing()
    # whisper-server has no --version; --help loads the same libraries.
    ok = True
    for name, argv in (("Node", [parts.node(), "--version"]),
                       ("llama.cpp", [model.server_exe(), "--version"]),
                       ("whisper.cpp", ear.command + ["--help"])):
        done = subprocess.run([str(a) for a in argv], stdin=subprocess.DEVNULL, text=True,
                              stdout=subprocess.PIPE, stderr=subprocess.STDOUT, timeout=120)
        said = (done.stdout.strip().splitlines() or ["(nothing)"])[0]
        ok = ok and done.returncode == 0
        print("%s: %s, ended with %s" % (name, said, done.returncode), flush=True)
    return ok


def talk():
    import test_voice
    right, asked = test_voice.try_kind("installed")
    assert right >= asked * 0.8, "too few words were heard right"


def watch():
    with tempfile.TemporaryDirectory() as folder:
        log = Path(folder) / "strace.txt"
        done = subprocess.run(["strace", "-f", "-qq", "-s", "300", "-e", "trace=" + CALLS,
                               "-o", str(log), sys.executable, "-B", __file__, "talk"],
                              stdin=subprocess.DEVNULL)
        assert done.returncode == 0, "the talk itself failed"
        lines = log.read_text(encoding="utf-8", errors="replace").splitlines()
    # An empty log would pass anything: it must show what is known to happen.
    whole = "\n".join(lines)
    for known in (parts.hearing().model.name, ".onnx", 'inet_addr("127.0.0.1")', "bind("):
        assert known in whole, "strace did not see %s" % known
    found = sorted(set(faults(lines)))
    print("strace: %d calls read, %d faults" % (len(lines), len(found)))
    for f in found:
        print("  " + f)
    return not found


if __name__ == "__main__":
    what = {"fetch": fetch, "start": start, "talk": talk, "watch": watch}
    sys.exit(1 if what[sys.argv[1]]() is False else 0)
