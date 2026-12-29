# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
#
# Part of Braino! -- https://github.com/iamankushpandit/Gume
# Free software under GPL-3.0-or-later. Reusing any part of this file, in
# any work, must keep this notice, credit iamankushpandit as the
# author, and stay under the same licence with corresponding source
# offered. See LICENSE and NOTICE.md.

"""Make every source file depend on what the board's header says (issue 410).

A board's header reaches the firmware through a macro: BoardConfig.h says
`#include GUME_BOARD_HEADER`, and platformio.ini says which file that is. SCons
looks for includes by reading the text, so it does not see that one, and a
changed header rebuilt nothing: the objects of before were taken again, from
.pio/build or from the store CI keeps, with the board's old pins and settings.

So this pre-build step puts a hash of that header, and of every header of ours
it includes, on the command line of the files under src/. The command line is
part of what SCons compares, so a changed header builds them again. It is a
flag of the sources alone (SRC_BUILD_FLAGS): no library reads a board header.

It is not the stamp of tools/build_stamp.py, which may never be a flag: this
value moves when a board header does, and never because of a commit. Line ends
do not count, so Windows and Linux agree.

`python tools/board_signature.py` prints it for every header there is;
tools/check_boards.py tries it on changed copies.
"""

import hashlib
import os
import re
import sys

MACRO = "GUME_BOARD_SIGNATURE"
NAMED = re.compile(r'GUME_BOARD_HEADER=\\*"([^"\\]+)\\*"')
INCLUDE = re.compile(r'^\s*#\s*include\s*"([^"]+)"', re.M)


def files_of(header, include_dir):
    """`header` and every header of ours it includes, in the order met."""
    found, waiting = [], [os.path.join(include_dir, *header.split("/"))]
    while waiting:
        path = os.path.normpath(waiting.pop(0))
        if path in found:
            continue
        found.append(path)
        with open(path, "rb") as f:
            text = f.read().decode("utf-8")
        for name in INCLUDE.findall(text):
            # As the compiler looks: beside the file, then in include/. What is
            # in neither is a library's.
            for base in (os.path.dirname(path), include_dir):
                there = os.path.join(base, *name.split("/"))
                if os.path.isfile(there):
                    waiting.append(there)
                    break
    return found


def signature(header, include_dir):
    whole = hashlib.sha256()
    for path in files_of(header, include_dir):
        with open(path, "rb") as f:
            whole.update(f.read().replace(b"\r\n", b"\n") + b"\0")
    return whole.hexdigest()[:16]


def named_in(*flags):
    """The header the sources are built with: the last list that names one."""
    header = None
    for some in flags:
        if isinstance(some, (list, tuple)):
            some = "\n".join(str(one) for one in some)
        for name in NAMED.findall(some or ""):
            header = name
    return header


def _platformio():
    Import("env")  # noqa: F821  (PlatformIO injects it)
    header = named_in(env.GetProjectOption("build_flags", ""),       # noqa: F821
                      env.GetProjectOption("build_src_flags", ""))   # noqa: F821
    if not header:
        return   # a probe that reads no board profile
    value = signature(header, os.path.join(env["PROJECT_DIR"], "include"))  # noqa: F821
    env.Append(SRC_BUILD_FLAGS=["-D %s=0x%sULL" % (MACRO, value)])  # noqa: F821
    print("Board header: %s, %s" % (header, value))


if __name__ == "__main__":
    here = os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))), "include")
    for folder in ("boards", "emulator"):
        for name in sorted(os.listdir(os.path.join(here, folder))):
            if name.endswith(".h"):
                print("%s  %s/%s" % (signature("%s/%s" % (folder, name), here), folder, name))
    sys.exit(0)
elif "Import" in globals():   # run by PlatformIO: SCons gives a script Import()
    _platformio()
