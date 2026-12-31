# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
#
# Part of Braino! -- https://github.com/iamankushpandit/Gume
# Free software under GPL-3.0-or-later. Reusing any part of this file, in
# any work, must keep this notice, credit iamankushpandit as the
# author, and stay under the same licence with corresponding source
# offered. See LICENSE and NOTICE.md.

"""What each Linux card image is built from, and which part of it is the OS.

A card image (host/rg40xxv/, host/rpizero2w/, host/rpizerow/) is two layers
with very different costs:

- the OS -- a cross toolchain, glibc, the kernel, U-Boot, busybox and every
  library -- which takes about an hour to build from source, and
- Braino and the few files every build applies afresh, which take minutes.

CI keeps the first layer between runs as an "OS base" (host/rg40xxv/os-base.sh,
and host/rpizero2w/os-base.sh for both Raspberry Pi boards) and builds only the second on top of it. That is only correct while the base
was built from the same OS inputs as the commit being built, so the base is
named after a hash of exactly those inputs: the key this module prints. A
change to any OS input changes the key, finds no base, and builds everything;
a change to anything else finds the base and takes minutes.

This file is the ONE place that says which is which. os-base.sh asks it for
the key and for the files to date before an unpacked base; card-image.yml and
pi-image.yml ask os-base.sh; tools/check_card_inputs.py holds the workflows'
trigger paths and their Buildroot version to what is written here. Nothing
else may keep a list.

Each board has its own key, in BOARDS: its own tree, and the files it takes
from beside it. The Zero W's image has the Zero 2 W's overlay and BusyBox
options, so a change to those moves both keys. Every file is one of four
kinds, by the first of its board's rules that matches it:

  os           Its contents go into the key. The default, so a file nobody
               has classified forces a full build rather than being missed.
  overlay      The root filesystem overlay. Buildroot copies it into the
               target on every build, so a change to what a file SAYS is
               picked up on a base -- but a file REMOVED from the overlay
               would survive in the base's target/, and a file added may need
               an OS change beside it. So the overlay's NAMES go into the key
               and its contents do not: editing an init script takes minutes,
               adding or removing one is a full build.
  every-build  Read afresh by every build and writing only into images/,
               which post-image regenerates: Braino's own package (its
               version is the commit, so every commit is a new build
               directory), post-image.sh, the boot menu and the card layout.
  not-built    Not part of the image at all.

Braino's own Config.in is `os` although the rest of its package is not: it
says which libraries Braino needs, and a base has only the ones it was built
with.

post-build.sh is deliberately `os`: it DELETES from the target (firmware
blobs, init scripts), and a base's target/ has already lost whatever it
deleted, so a post-build.sh that stopped deleting something would build a
different image on a base than from source.

Outside those trees an image also reads the whole of Braino's source tree
(package/braino copies the repository) and host/consoles/ (post-build.sh
installs them, clearing the directory first). None of that is OS: it is what
TRIGGER_PATHS is for -- the paths whose change makes the card worth
rebuilding at all.

PI_TRIGGER_PATHS is the same for the Raspberry Pi images (pi-image.yml).
ESP32_ONLY is what both leave out, and tools/envs.py with them.

Those two are for a push to dev or main. A pull request builds an image only
when it changes the platform (PULL_REQUEST_PATHS, PI_PULL_REQUEST_PATHS): a
game, a screen or a translation is the same program on every console, the PC
build walks it on every pull request, and the push that merges it builds and
starts the images the same evening. One that fails there is told in an issue
(tools/image_news.py).

Every command is about the RG40XX V unless `--board` names another.

    python3 tools/card_inputs.py key            # the OS base's name
    python3 tools/card_inputs.py --board rpizerow key
    python3 tools/card_inputs.py list [KIND]    # files of one kind (default os)
    python3 tools/card_inputs.py explain        # every file and its kind
    python3 tools/card_inputs.py needs PATH...  # "full" or "base" for a change
"""

import argparse
import fnmatch
import hashlib
import os
import posixpath
import re
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
CARD = os.path.join(ROOT, "host", "rg40xxv")

OS = "os"
OVERLAY = "overlay"
EVERY_BUILD = "every-build"
NOT_BUILT = "not-built"
KINDS = (OS, OVERLAY, EVERY_BUILD, NOT_BUILT)

# Bump to force every run to build in full once, for a reason the key cannot
# see -- a Buildroot download that changed under the same name, say.
BASE_EPOCH = 2

# First match wins; patterns are fnmatch, relative to the board's own tree, and
# `*` crosses directories. Anything no rule names is OS.
RULES = (
    ("README.md", NOT_BUILT),
    ("write-card.ps1", NOT_BUILT),
    ("../buildroot/package/braino/Config.in", OS),
    ("../buildroot/package/braino/*", EVERY_BUILD),
    ("board/overlay/*", OVERLAY),
    ("board/post-image.sh", EVERY_BUILD),
    ("board/extlinux.conf", EVERY_BUILD),
    ("board/genimage.cfg", EVERY_BUILD),
    ("*", OS),
)

# The Raspberry Pi's. post-image.sh copies the firmware's two text files into
# images/ on every build.
PI_RULES = (
    ("README.md", NOT_BUILT),
    ("../buildroot/package/braino/Config.in", OS),
    ("../buildroot/package/braino/*", EVERY_BUILD),
    ("board/overlay/*", OVERLAY),
    ("board/post-image.sh", EVERY_BUILD),
    ("board/config.txt", EVERY_BUILD),
    ("board/cmdline.txt", EVERY_BUILD),
    ("board/genimage.cfg", EVERY_BUILD),
    ("*", OS),
)
# The Zero W's tree has no overlay: it uses the Zero 2 W's.
PI_W_RULES = tuple(("../rpizero2w/" + pattern if kind == OVERLAY else pattern, kind)
                   for pattern, kind in PI_RULES)

# {board: (its rules, what it is built from beside its own tree)}, the paths
# relative to host/<board>/ like everything here. Braino's own Buildroot
# packages (host/buildroot/) are every image's, and so is
# tools/wasm3_patch.py: it changes braino-wasm3 where it lies in the base,
# once, and a base an older patch was made to neither takes a changed edit nor
# loses one that was taken out.
BOARDS = {
    "rg40xxv": (RULES, ("../buildroot", "../../tools/wasm3_patch.py")),
    "rpizero2w": (PI_RULES, ("../buildroot", "../../tools/wasm3_patch.py")),
    "rpizerow": (PI_W_RULES, ("../buildroot", "../../tools/wasm3_patch.py",
                              "../rpizero2w/board/overlay",
                              "../rpizero2w/board/busybox.fragment",
                              "../rpizero2w/os-base.sh")),
}

# What only an ESP32 image compiles, as GitHub's `paths:` leaves it out, in
# this order: every ESP32 implementation of a platform interface, the Attaky
# Core's modules, the
# standalone bench probes, the boards' own translations, and the board
# headers -- but not the E32R28T-1's, which the PC build's braino-sounds-dac
# is compiled for (host/CMakeLists.txt). No Linux image, no Android build and
# no walk has any of it. The other end of the same fact is what
# host/cmake/BrainoSources.cmake leaves out, and tools/check_card_inputs.py
# fails when the two differ in a single file.
ESP32_ONLY = (
    "!src/**/*Esp32.cpp",
    "!src/hal/BoardAudioBackend.cpp",
    "!src/hal/Watchdog.cpp",
    "!src/hal/modules/*.cpp",
    "!src/ui/LangGlyphs.cpp",
    "!src/ui/LangStrings.cpp",
    "!src/audiodiag.cpp",
    "!src/battery_diag.cpp",
    "!src/diag4.cpp",
    "!src/s3_diag.cpp",
    "!src/wifi_diag.cpp",
    "!include/emulator/**",
    "!include/boards/**",
    "include/boards/e32r28t1.h",
)

# What card-image.yml's `paths:` filter must say for a push to dev or main, in
# this order. Everything the image is built from, and nothing else:
# a change to the README or to an ESP32 board does not start an image build.
#   host/**                  the card's own tree, and Braino's PC sources
#   src/**, include/**       Braino
#   tools/braino-badge.svg   the product mark host/CMakeLists.txt embeds
#   tools/wasm3_patch.py     the change that build makes to wasm3
#   wasm/braino.h            the calls a card game may make, which src/wasm/
#                            includes
#   tools/card_inputs.py     this file: which runs are full is decided here
#   LICENSE, NOTICE.md       packed into the image's legal-info
#   tools/find_os_base.py    which stored base a run may build on
#   tools/source_bundle.py   what the source bundle says of Braino
#   tools/image_news.py      what is said of an image that cannot be built
# and not the Markdown under host/ or src/, nor the muOS packer, which the image
# never reads, nor what only an ESP32 compiles.
TRIGGER_PATHS = (
    "host/**",
    "src/**",
    "include/**",
    "tools/braino-badge.svg",
    "tools/wasm3_patch.py",
    "wasm/braino.h",
    "tools/card_inputs.py",
    "tools/find_os_base.py",
    "tools/source_bundle.py",
    "tools/image_news.py",
    "LICENSE",
    "NOTICE.md",
    ".github/workflows/card-image.yml",
    "!host/**/*.md",
    "!src/**/*.md",
    "!host/muos/**",
) + ESP32_ONLY

# What pi-image.yml's `paths:` filter must say for a push to dev or main, in
# this order: everything the two Raspberry Pi images are built
# from. The same reasoning as TRIGGER_PATHS, with the Pi's own exceptions:
#   host/**                   both Pi trees, host/buildroot/, host/consoles/
#                             and Braino's PC sources
#   src/**, include/**        Braino
#   tools/braino-badge.svg    the product mark host/CMakeLists.txt embeds
#   tools/wasm3_patch.py      the change that build makes to wasm3
#   wasm/braino.h             the calls a card game may make, which src/wasm/
#                             includes
#   tools/pi_qemu_smoke.sh    the boot check every image must pass
#   tools/driver_pi.py        and how the shared tests type at the console
#                             then. Not tools/walk_test.py itself, which most
#                             changes touch: the PC's walk tries its console
#                             tests on every pull request
#   LICENSE, NOTICE.md        packed into the image's legal-info
# and not the Markdown under host/ or src/, nor the trees no Pi reads: the RG40XX V's,
# muOS's packer, Android's and the web build's. A push that reaches any of it
# builds both images and boots both in QEMU, as a release does.
#   tools/card_inputs.py, tools/find_os_base.py, tools/source_bundle.py,
#   tools/image_news.py
#                             as for the RG40XX V
PI_TRIGGER_PATHS = (
    "host/**",
    "src/**",
    "include/**",
    "tools/braino-badge.svg",
    "tools/wasm3_patch.py",
    "wasm/braino.h",
    "tools/pi_qemu_smoke.sh",
    "tools/driver_pi.py",
    "tools/pack_pi_update.py",
    "tools/card_inputs.py",
    "tools/find_os_base.py",
    "tools/source_bundle.py",
    "tools/image_news.py",
    "LICENSE",
    "NOTICE.md",
    ".github/workflows/pi-image.yml",
    "!host/**/*.md",
    "!src/**/*.md",
    "!host/muos/**",
    "!host/rg40xxv/**",
    "!host/android/**",
    "!host/web/**",
) + ESP32_ONLY


# What is the same on every console though it lies under host/: pictures,
# translations, sounds and the group games. Drawn, said and played by the PC
# build, so a pull request with nothing else builds no card image.
CONTENT = (
    "!host/art/**",
    "!host/sound/**",
    "!host/src/soundsets/**",
    "!host/src/HostSoundSet*",
    "!host/src/HostLang*",
    "!host/src/HostParty*",
    "!host/src/Party*",
    "!host/src/Host*Art.*",
)

# What makes a pull request build the images: the platform, and nothing else.
#   host/**           the images' own trees and Braino's code for Linux, but
#                     what is only the other images', Android's, the browser's
#                     or CONTENT
#   src/hal/**, include/**   the interfaces each platform answers
#   src/vm/**, src/wasm/**, wasm/braino.h   what plays a game from a card: one
#                     of the images is 32-bit, which no other build here is
#   the wasm3 patch, and the scripts and the workflow that build an image
# Every file here is in the longer list above; tools/check_card_inputs.py
# holds that, and that whatever is only in the longer one is built or read by
# a check on every pull request that touches it.
PULL_REQUEST_PATHS = (
    "host/**",
    "src/hal/**",
    "src/vm/**",
    "src/wasm/**",
    "src/engine/AppRuntimeWasm*",
    "include/**",
    "wasm/braino.h",
    "tools/wasm3_patch.py",
    "tools/card_inputs.py",
    "tools/find_os_base.py",
    "tools/source_bundle.py",
    "tools/image_news.py",
    ".github/workflows/card-image.yml",
    "!host/**/*.md",
    "!src/**/*.md",
    "!host/muos/**",
    "!host/rpizero2w/**",
    "!host/rpizerow/**",
    "!host/android/**",
    "!host/web/**",
) + CONTENT + ESP32_ONLY
PI_PULL_REQUEST_PATHS = (
    "host/**",
    "src/hal/**",
    "src/vm/**",
    "src/wasm/**",
    "src/engine/AppRuntimeWasm*",
    "include/**",
    "wasm/braino.h",
    "tools/wasm3_patch.py",
    "tools/pi_qemu_smoke.sh",
    "tools/driver_pi.py",
    "tools/pack_pi_update.py",
    "tools/card_inputs.py",
    "tools/find_os_base.py",
    "tools/source_bundle.py",
    "tools/image_news.py",
    ".github/workflows/pi-image.yml",
    "!host/**/*.md",
    "!src/**/*.md",
    "!host/muos/**",
    "!host/rg40xxv/**",
    "!host/android/**",
    "!host/web/**",
) + CONTENT + ESP32_ONLY


def matches(patterns, path):
    """GitHub's `paths:`: the last pattern that matches decides, `!` is no."""
    verdict = False
    for pattern in patterns:
        wanted = not pattern.startswith("!")
        parts = re.split(r"(\*\*/|\*\*|\*)", pattern.lstrip("!"))
        glob_re = "".join({"**/": "(?:.*/)?", "**": ".*", "*": "[^/]*"}.get(p, re.escape(p))
                          for p in parts)
        if re.fullmatch(glob_re, path):
            verdict = wanted
    return verdict


def esp32_only(path):
    """Whether only an ESP32 image compiles this file (ESP32_ONLY)."""
    return not matches(("**",) + ESP32_ONLY, path)


def tree(board):
    return os.path.join(ROOT, "host", board)


def kind_of(rel, board="rg40xxv"):
    """The kind of one path relative to host/<board>/."""
    rel = rel.replace("\\", "/")
    for pattern, kind in BOARDS[board][0]:
        if fnmatch.fnmatchcase(rel, pattern):
            return kind
    return OS


def files(board="rg40xxv"):
    """Every file a board's image is built from but Braino's own source: its
    tree and what BOARDS adds, relative to its tree and sorted byte-wise.

    The filesystem rather than git: build.sh runs in WSL against a Windows
    worktree whose .git git cannot follow. CI's checkout is clean, so the two
    agree unless a desk has stray files in the card tree -- which then, as
    they would in a build, count.
    """
    own, found = tree(board), []
    for place in (own,) + tuple(os.path.normpath(os.path.join(own, extra))
                                for extra in BOARDS[board][1]):
        paths = [place] if os.path.isfile(place) else []
        for top, dirs, names in os.walk(place):
            dirs[:] = [d for d in dirs if d != "__pycache__"]
            paths += [os.path.join(top, name) for name in names]
        if not paths:
            sys.exit("card_inputs: %s has no files, and %s is built from it" % (place, board))
        found += [os.path.relpath(path, own).replace(os.sep, "/") for path in paths]
    return sorted(found, key=lambda rel: rel.encode("utf-8"))


def buildroot_version(board="rg40xxv"):
    """The Buildroot release build.sh builds with, from build.sh itself."""
    with open(os.path.join(tree(board), "build.sh"), encoding="utf-8") as handle:
        match = re.search(r"/(buildroot-[0-9.]+)\}", handle.read())
    if not match:
        sys.exit("card_inputs: build.sh names no buildroot-<version> directory")
    return match.group(1)


def key(board="rg40xxv"):
    """The OS base's name: 16 hex digits of a hash of every OS input.

    build.sh is an OS input, so the Buildroot release it names is in here too.
    The rules are hashed as well, so moving a file between kinds is a full
    build rather than a base that was cut on different terms.
    """
    digest = hashlib.sha256()
    digest.update(("epoch %d\nrules %r\n" % (BASE_EPOCH, BOARDS[board][0])).encode())
    for rel in files(board):
        kind = kind_of(rel, board)
        if kind == OS:
            with open(os.path.join(tree(board), rel), "rb") as handle:
                content = hashlib.sha256(handle.read()).hexdigest()
            digest.update(("os %s %s\n" % (content, rel)).encode())
        elif kind == OVERLAY:
            digest.update(("overlay %s\n" % rel).encode())
    return digest.hexdigest()[:16]


def needs(paths, board="rg40xxv"):
    """'full' if any of these repository paths is an OS input of this board,
    else 'base'.

    Adding or removing an overlay file is an OS change; editing one is not.
    Which overlay files a change adds or removes cannot be told from a list of
    paths alone, so a path under the overlay that does not exist on disk any
    more counts as removed, and one that does is assumed edited.
    """
    own = "host/" + board
    places = [own] + [posixpath.normpath(posixpath.join(own, extra)) for extra in BOARDS[board][1]]
    for path in paths:
        path = path.replace("\\", "/")
        if not any(path == place or path.startswith(place + "/") for place in places):
            continue
        rel = posixpath.relpath(path, own)
        kind = kind_of(rel, board)
        if kind == OS:
            return "full"
        if kind == OVERLAY and not os.path.exists(os.path.join(tree(board), rel)):
            return "full"
    return "base"


def main():
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("--board", default="rg40xxv", choices=sorted(BOARDS))
    sub = parser.add_subparsers(dest="command", required=True)
    sub.add_parser("key", help="print the OS base's name")
    listing = sub.add_parser("list", help="print the files of one kind")
    listing.add_argument("kind", nargs="?", default=OS, choices=KINDS)
    sub.add_parser("explain", help="print every file with its kind")
    need = sub.add_parser("needs", help="would a change to these paths need "
                                        "a full build? reads stdin if none")
    need.add_argument("paths", nargs="*")
    args = parser.parse_args()

    if args.command == "key":
        print(key(args.board))
    elif args.command == "list":
        for rel in files(args.board):
            if kind_of(rel, args.board) == args.kind:
                print(rel)
    elif args.command == "explain":
        for rel in files(args.board):
            print("%-12s %s" % (kind_of(rel, args.board), rel))
    elif args.command == "needs":
        paths = args.paths or [line.strip() for line in sys.stdin if line.strip()]
        print(needs(paths, args.board))


if __name__ == "__main__":
    main()
