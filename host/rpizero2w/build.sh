#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
#
# Part of Braino! -- https://github.com/iamankushpandit/Gume
# Free software under GPL-3.0-or-later. Reusing any part of this file, in
# any work, must keep this notice, credit iamankushpandit as the
# author, and stay under the same licence with corresponding source

# Builds the Raspberry Pi Zero 2 W card image with Buildroot, in Linux or WSL:
#
#   host/rpizero2w/build.sh               # everything, ending in the .img
#   host/rpizero2w/build.sh linux-rebuild # any Buildroot target
#
# BR is an unpacked Buildroot 2026.08.1 (the release the RG40XX V builds
# with), OUT the build directory and BR2_DL_DIR the download cache; they
# default to ~/braino-rpizero2w, sharing the RG40XX V's download cache when
# there is one. Keep OUT on a Linux filesystem: building under /mnt/c is many
# times slower.
set -eu
export PATH=/usr/local/sbin:/usr/local/bin:/usr/sbin:/usr/bin:/sbin:/bin
HERE=$(cd "$(dirname "$0")" && pwd)
BR=${BR:-$HOME/braino-rg40xxv/buildroot-2026.08.1}
OUT=${OUT:-$HOME/braino-rpizero2w/out}
if [ -z "${BR2_DL_DIR:-}" ] && [ -d "$HOME/braino-rg40xxv/dl" ]; then
    BR2_DL_DIR=$HOME/braino-rg40xxv/dl
fi
export BR2_DL_DIR="${BR2_DL_DIR:-$HOME/braino-rpizero2w/dl}"

# Which commit this is, for Braino's build stamp (as host/rg40xxv/build.sh).
REPO=$(cd "$HERE/../.." && pwd)
GITDIR=
if [ -f "$REPO/.git" ]; then
    GITDIR=$(sed -n 's/^gitdir: //p' "$REPO/.git" | tr -d '\r')
    case "$GITDIR" in
        [A-Za-z]:*)
            DRIVE=$(printf '%s' "$GITDIR" | cut -c1 | tr 'A-Z' 'a-z')
            GITDIR="/mnt/$DRIVE/$(printf '%s' "$GITDIR" | cut -c4-)"
            ;;
    esac
fi
git_() { if [ -n "$GITDIR" ]; then git --git-dir="$GITDIR" --work-tree="$REPO" "$@"; else git -C "$REPO" "$@"; fi; }
BRAINO_GIT_COMMIT=$(git_ rev-parse --short=7 HEAD 2>/dev/null || true)
BRAINO_GIT_BRANCH=${GITHUB_HEAD_REF:-${GITHUB_REF_NAME:-$(git_ rev-parse --abbrev-ref HEAD 2>/dev/null || true)}}
export BRAINO_GIT_COMMIT BRAINO_GIT_BRANCH

# Two external trees: Braino itself, shared with every Linux image, and this
# board's own. The defconfig is the whole configuration, read every time.
make -C "$BR" O="$OUT" BR2_EXTERNAL="$HERE/../buildroot:$HERE" braino_rpizero2w_defconfig >/dev/null
# A compiler cache, for CI (pi-image.yml keeps it between runs): BRAINO_CCACHE
# names its folder. Not on a desk, where it would be gigabytes nobody asked
# for; nothing it does changes what is on the card.
if [ -n "${BRAINO_CCACHE:-}" ]; then
    "$BR/utils/config" --file "$OUT/.config" --enable BR2_CCACHE \
        --set-str BR2_CCACHE_DIR "$BRAINO_CCACHE" \
        --set-str BR2_CCACHE_INITIAL_SETUP "--max-size=1G"
    make -C "$OUT" olddefconfig >/dev/null
fi
make -C "$OUT" "$@"
