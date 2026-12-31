#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
#
# Part of Braino! -- https://github.com/iamankushpandit/Gume
# Free software under GPL-3.0-or-later. Reusing any part of this file, in
# any work, must keep this notice, credit iamankushpandit as the
# author, and stay under the same licence with corresponding source
# offered. See LICENSE and NOTICE.md.

"""A game that runs out of memory while it loads is ended, never the console:
wasm3 as a PC build with card games has it (patched by tools/wasm3_patch.py) is
built with the address and undefined-behaviour sanitizers and loads games with
every allocation failing in turn and with every amount of memory.

    python3 wasm/stuck/no_memory.py <build>/braino [work folder] [game.wasm ...]

It fails on a crash, on memory left behind, and on a load that failed for
memory and said something else. Without the mends for it in
tools/wasm3_patch.py it crashes on the first list there is no room for.
"""

import glob
import os
import subprocess
import sys
import tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import make   # noqa: E402  (path set just above)

FLAGS = ["-O1", "-g", "-w", "-fsanitize=address,undefined", "-fno-sanitize=alignment",
         "-Dd_m3CodePageAlignSize=1024"]


def main():
    if len(sys.argv) < 2:
        sys.exit(__doc__)
    source = os.path.join(os.path.dirname(os.path.abspath(sys.argv[1])), "_deps", "wasm3-src", "source")
    if not os.path.isfile(os.path.join(source, "wasm3.h")):
        sys.exit("no wasm3 at %s: build with -DBRAINO_CARD_GAMES=ON first" % source)
    work = sys.argv[2] if len(sys.argv) > 2 else tempfile.mkdtemp(prefix="no-memory-")
    os.makedirs(work, exist_ok=True)
    games = sys.argv[3:] or [os.path.join(HERE, "..", "keeper", "keeper.wasm")]
    table = os.path.join(work, "table.wasm")
    with open(table, "wb") as f:
        f.write(make.with_table(40))
    trial = os.path.join(work, "no_memory")
    subprocess.run(["gcc"] + FLAGS + ["-I" + source, os.path.join(HERE, "no_memory.c")]
                   + sorted(glob.glob(os.path.join(source, "*.c")))
                   + ["-Wl,--wrap=calloc,--wrap=realloc,--wrap=free", "-lm", "-o", trial], check=True)
    return subprocess.run([trial, table] + games).returncode


if __name__ == "__main__":
    sys.exit(main())
