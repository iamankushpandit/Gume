#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
#
# Part of Braino! -- https://github.com/iamankushpandit/Gume
# Free software under GPL-3.0-or-later. Reusing any part of this file, in
# any work, must keep this notice, credit iamankushpandit as the
# author, and stay under the same licence with corresponding source
# offered. See LICENSE and NOTICE.md.

# The "OS base" of a Raspberry Pi image, the Zero 2 W's or the Zero W's: a
# finished Buildroot output directory, cut down to what a build that changes
# only Braino still reads, so CI can keep it between runs and rebuild only
# Braino on top of it. host/rg40xxv/os-base.sh is the RG40XX V's, and says
# why it works.
#
#   host/rpizero2w/os-base.sh key <board>      # what the base depends on, as
#                                              # one hash
#   host/rpizero2w/os-base.sh settle <board>   # date the OS inputs before an
#                                              # unpacked base
#   host/rpizero2w/os-base.sh sources <board> <legal-info>
#                                              # put this commit's Braino into
#                                              # the base's source bundle
#   host/rpizero2w/os-base.sh trim <board>     # cut $OUT down to the base
set -eu
HERE=$(cd "$(dirname "$0")" && pwd)
BOARD=${2:-}
case "$BOARD" in
rpizero2w|rpizerow) ;;
*)
    echo "usage: $0 key|settle|sources|trim rpizero2w|rpizerow" >&2
    exit 2
    ;;
esac
OUT=${OUT:-$HOME/braino-$BOARD/out}

# Which files are OS inputs is tools/card_inputs.py's to say, and nobody
# else's.
CARD_INPUTS="$HERE/../../tools/card_inputs.py"

case "$1" in
key)
    # Bump BASE_EPOCH in tools/card_inputs.py to force a full build.
    python3 "$CARD_INPUTS" --board "$BOARD" key
    ;;
settle)
    # A checkout dates every file now, after every stamp in the base, and
    # make reads that as a change and reconfigures a package whose source the
    # trim removed. The key has already said these are the files the base was
    # built from.
    cd "$HERE/../$BOARD"
    python3 "$CARD_INPUTS" --board "$BOARD" list os | xargs touch -d '2000-01-01 00:00:00 UTC'
    ;;
sources)
    # A build on a base cannot run legal-info, because the base has dropped
    # the package trees it reads licence files from, and need not: only
    # Braino changed.
    cd "$HERE/../.."
    new=$(git rev-parse --short=7 HEAD)
    old=$(sed -n 's/^"braino","\([^"]*\)".*/\1/p' "$3/manifest.csv")
    [ -n "$old" ] || { echo "os-base: $3/manifest.csv has no row for braino" >&2; exit 1; }
    rm -rf "$3/sources/braino-$old" "$3/licenses/braino-$old"
    mkdir -p "$3/sources/braino-$new" "$3/licenses/braino-$new"
    git archive --format=tar.gz --prefix="braino-$new/" \
        -o "$3/sources/braino-$new/braino-$new.tar.gz" HEAD
    # Every licence of what is compiled into Braino, by the package's own list.
    sed -n 's/^BRAINO_LICENSE_FILES = //p' host/buildroot/package/braino/braino.mk | tr ' ' '\n' \
        | while read -r file; do install -D -m 644 "$file" "$3/licenses/braino-$new/$file"; done
    sed -i "/^\"braino\",/s/$old/$new/g" "$3/manifest.csv"
    cd "$3"
    find . -type f ! -name legal-info.sha256 | sed 's|^\./||' | LC_ALL=C sort \
        | xargs sha256sum >legal-info.sha256
    ;;
trim)
    # What stays whole:
    #   host/ (staging is inside it), target/
    #                             the toolchain, the libraries and the root
    #                             filesystem every later step builds on
    #   images/                   the kernel, the device trees and the GPU
    #                             firmware; not the card or the filesystem,
    #                             which every build makes again
    #   build/braino-<library>-*  what Braino's CMake compiles from source
    #   build/linux-custom        without what was compiled: post-build.sh
    #                             reads its .config, a device tree and the
    #                             timer, and Buildroot asks it its release.
    #                             Unlike the RG40XX V's, the kernel does not
    #                             hold the root filesystem, so it is never
    #                             linked again.
    # Every other package keeps only its hidden files, the .stamp_* that tell
    # Buildroot it is done and its file lists.
    cd "$OUT/images"
    rm -f braino-* rootfs.*
    cd "$OUT/build"
    for dir in */; do
        dir=${dir%/}
        case "$dir" in
        braino-tft-espi-*|braino-arduinojson-*|braino-map-n-flag-*|braino-wasm3-*) ;;
        braino-*) rm -rf "$dir" ;;
        linux-custom)
            find "$dir" -type f \( -name '*.o' -o -name '*.ko' -o -name '*.a' -o -name 'vmlinux*' \) \
                -delete
            ;;
        *) find "$dir" -mindepth 1 -maxdepth 1 \( ! -name '.*' -o -type d \) -exec rm -rf {} + ;;
        esac
    done
    rm -rf "$OUT/legal-info"
    du -sh "$OUT"
    ;;
*)
    echo "usage: $0 key|settle|sources|trim rpizero2w|rpizerow" >&2
    exit 2
    ;;
esac
