#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
#
# Part of Braino! -- https://github.com/iamankushpandit/Gume
# Free software under GPL-3.0-or-later. Reusing any part of this file, in
# any work, must keep this notice, credit iamankushpandit as the
# author, and stay under the same licence with corresponding source
# offered. See LICENSE and NOTICE.md.

# The game maker's starter for macOS and Linux. It does one thing: fetch a
# Python into .game-maker/runtime (no package manager, no sudo, nothing
# outside this repository), then hand over to setup.py, which does
# everything else the same way on every computer. Safe to run again; a
# download that was cut off carries on where it stopped.
#
#   sh tools/game_maker/setup.sh
set -eu

# python-build-standalone: CPython built to run from any folder.
# Pinned, with the checksums its release publishes.
RELEASE=20261215
VERSION=3.12.16

case "$(uname -s)-$(uname -m)" in
  Darwin-arm64)   TRIPLE=aarch64-apple-darwin;      SHA=8f49cf65aeaf5f9e412ba809c8fd298bdd062e51995dcbe68fc566d70495ead4; MB=21 ;;
  Darwin-x86_64)  TRIPLE=x86_64-apple-darwin;       SHA=b97d29d167d50b9e266b853edfcf8a2ff7923fb063cdf72c7e8f62e4ea9fc2f6; MB=21 ;;
  Linux-x86_64)   TRIPLE=x86_64-unknown-linux-gnu;  SHA=bcf13b51a5db1de95ae4e72498c0d46f14dd79a7fee55b58cb7f4166687b9093; MB=57 ;;
  Linux-aarch64)  TRIPLE=aarch64-unknown-linux-gnu; SHA=71bdb4f0109369e12e46517eaf12b0b665164afa7742845e7bca9344ae66e7ae; MB=45 ;;
  *) echo "This computer is $(uname -s) $(uname -m); the game maker runs on macOS and Linux on x86_64 or ARM64, and on Windows."; exit 1 ;;
esac

HERE=$(cd "$(dirname "$0")" && pwd)
WORK="$HERE/../../.game-maker"
PY="$WORK/runtime/python/bin/python3"

if [ ! -x "$PY" ]; then
  NAME="cpython-$VERSION+$RELEASE-$TRIPLE-install_only.tar.gz"
  URL="https://github.com/astral-sh/python-build-standalone/releases/download/$RELEASE/cpython-$VERSION%2B$RELEASE-$TRIPLE-install_only.tar.gz"
  mkdir -p "$WORK/downloads" "$WORK/runtime"
  FILE="$WORK/downloads/$NAME"
  # BRAINO_PYTHON_ARCHIVE names this same archive already on disk (a CI
  # cache, a second install); it is checked below like a download.
  if [ -n "${BRAINO_PYTHON_ARCHIVE:-}" ] && [ -f "$BRAINO_PYTHON_ARCHIVE" ]; then
    echo "Python $VERSION for $TRIPLE from $BRAINO_PYTHON_ARCHIVE"
    cp "$BRAINO_PYTHON_ARCHIVE" "$FILE"
  else
    echo "Downloading Python $VERSION for $TRIPLE (about $MB MB), from"
    echo "  $URL"
    # macOS always has curl; a minimal Ubuntu may have only wget. Both resume.
    if command -v curl >/dev/null 2>&1; then
      curl -L --fail -C - --progress-bar -o "$FILE" "$URL" || { echo "The download stopped. Run setup again to carry on."; exit 1; }
    elif command -v wget >/dev/null 2>&1; then
      wget -c --show-progress -O "$FILE" "$URL" || { echo "The download stopped. Run setup again to carry on."; exit 1; }
    else
      echo "This computer has neither curl nor wget to download with. Install one (sudo apt install curl) and run setup again."
      exit 1
    fi
  fi
  if command -v sha256sum >/dev/null 2>&1; then GOT=$(sha256sum "$FILE" | cut -d' ' -f1)
  else GOT=$(shasum -a 256 "$FILE" | cut -d' ' -f1); fi
  if [ "$GOT" != "$SHA" ]; then
    rm -f "$FILE"
    echo "The download is not the file that was published (checksum $GOT). Run setup again."
    exit 1
  fi
  echo "Checked: sha256 $SHA"
  tar -xzf "$FILE" -C "$WORK/runtime"
fi

exec "$PY" "$HERE/setup.py" "$@"
