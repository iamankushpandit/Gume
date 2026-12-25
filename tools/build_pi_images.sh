#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
#
# Part of Braino! -- https://github.com/iamankushpandit/Gume
# Free software under GPL-3.0-or-later. Reusing any part of this file, in
# any work, must keep this notice, credit iamankushpandit as the
# author, and stay under the same licence with corresponding source
# offered. See LICENSE and NOTICE.md.

# Builds both Raspberry Pi card images, the 32-bit (Zero W and WH) and the
# 64-bit (Zero 2 W), from one commit, starts each in QEMU and reads the
# commit back out of each finished image. In Linux or WSL:
#
#   tools/build_pi_images.sh          # rebuild Braino in both
#   tools/build_pi_images.sh --all    # everything that is out of date
#
# It refuses uncommitted changes, because the two would both claim a commit
# neither was built from, and it fails if the commit moves between the two
# builds or an image does not hold it. Nothing is ready until it ends in
# "both images are". Each board's update that keeps the players
# (braino-<board>-update.zip) is packed beside its image.
set -u
HERE=$(cd "$(dirname "$0")/.." && pwd)
BOARDS="rpizerow rpizero2w"
TARGETS="braino-dirclean braino-rebuild all"
[ "${1:-}" = --all ] && TARGETS=

# A worktree made by Windows' git names its gitdir with a drive letter.
GITDIR=
if [ -f "$HERE/.git" ]; then
    GITDIR=$(sed -n 's/^gitdir: //p' "$HERE/.git" | tr -d '\r')
    case "$GITDIR" in
        [A-Za-z]:*) GITDIR="/mnt/$(printf '%s' "${GITDIR%%:*}" | tr 'A-Z' 'a-z')/${GITDIR#*:/}" ;;
    esac
fi
git_() { git --git-dir="${GITDIR:-$HERE/.git}" --work-tree="$HERE" -c core.autocrlf=true -c core.filemode=false "$@"; }
die() { echo "build_pi_images: $*" >&2; exit 1; }

COMMIT=$(git_ rev-parse --short=7 HEAD) || die "no commit to build"
CHANGED=$(git_ status --porcelain -- src include host tools/braino-badge.svg) || die "git status failed"
[ -z "$CHANGED" ] || die "commit these first:
$CHANGED"

work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
for b in $BOARDS; do
    out=$HOME/braino-$b/out
    echo "=== $b: building $COMMIT"
    # shellcheck disable=SC2086  # the targets are separate words
    "$HERE/host/$b/build.sh" $TARGETS 2>&1 | tee "$HOME/braino-$b/build.log" |
        grep -a --line-buffered -E '>>> |error:|\*\*\*|\[ *[0-9]+%\]'
    [ "${PIPESTATUS[0]}" = 0 ] || die "$b did not build; see ~/braino-$b/build.log"
    [ "$(git_ rev-parse --short=7 HEAD)" = "$COMMIT" ] || die "the commit moved while building"
    (cd "$out/images" && sha256sum -c "braino-$b.sha256") || die "$b: the hashes do not match"
    # What is in the image, not what was meant to be.
    debugfs -R "dump /usr/bin/braino $work/$b" "$out/images/rootfs.ext2" 2>/dev/null
    grep -aq "$COMMIT" "$work/$b" || die "$b: the image does not hold $COMMIT"
    BRAINO_EXPECT_COMMIT=$COMMIT "$HERE/tools/pi_qemu_smoke.sh" "$out/images" >"$work/smoke" 2>&1 ||
        { tail -n 40 "$work/smoke"; die "$b did not start and answer in QEMU"; }
    echo "=== $b: holds $COMMIT, and it answers in QEMU"
    # The update that keeps the players, from the image that just answered,
    # as pi-image.yml packs it.
    python3 "$HERE/tools/pack_pi_update.py" "$out/images" "$b" || die "$b: the update did not pack"
done
echo
for b in $BOARDS; do
    ls -l "$HOME/braino-$b/out/images/braino-$b.img" "$HOME/braino-$b/out/images/braino-$b-update.zip"
done
echo "both images are $COMMIT"
