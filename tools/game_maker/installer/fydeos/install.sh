#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
#
# Part of Braino! -- https://github.com/iamankushpandit/Gume
# Free software under GPL-3.0-or-later. Reusing any part of this file, in
# any work, must keep this notice, credit iamankushpandit as the
# author, and stay under the same licence with corresponding source
# offered. See LICENSE and NOTICE.md.

# The Braino! game maker for FydeOS and ChromeOS, installed in their Linux
# environment (the Debian container they call Linux, or Crostini).
#
#   sh braino-<version>-game-maker-fydeos.sh              install it, then open it
#   sh braino-<version>-game-maker-fydeos.sh --no-start   install it only
#   sh braino-<version>-game-maker-fydeos.sh --dir DIR    install it somewhere else
#
# This file is the head of the installer. tools/game_maker/installer/
# build_fydeos.py puts the game maker after it, as a .tar.gz, and fills in
# the four values below; nothing it makes is kept in the repository.
#
# It installs for you alone, with no sudo, into ~/.local/share/braino-game-maker:
# the repository's files at this release (without the website and the
# printable cases), and a Python to run them on, which it downloads from
# python-build-standalone with the checksum tools/game_maker/setup.sh pins
# (about 57 MB, or 45 MB on ARM). It adds Braino! Game Maker and Stop Braino!
# Game Maker to the launcher. The coding model and the compiler are not in
# it: the maker's page lists them, with their sizes, the first time it opens,
# and downloads them only when its button is pressed.
#
# To remove it: sh ~/.local/share/braino-game-maker/tools/game_maker/installer/fydeos/uninstall.sh
set -eu

VERSION="@VERSION@"
COMMIT="@COMMIT@"
PAYLOAD_SHA256="@PAYLOAD_SHA256@"
PAYLOAD_LINE="@PAYLOAD_LINE@"

say() { printf '%s\n' "$*"; }
die() { printf 'The game maker is not installed: %s\n' "$*" >&2; exit 1; }

case "$PAYLOAD_LINE" in
  ''|*[!0-9]*) die "this is the installer's head, not an installer. Build one with python tools/game_maker/installer/build_fydeos.py --out DIR." ;;
esac

DATA="${XDG_DATA_HOME:-$HOME/.local/share}"
DIR="$DATA/braino-game-maker"
START=1
while [ $# -gt 0 ]; do
  case "$1" in
    --dir) [ $# -ge 2 ] || die "--dir needs a folder."; DIR=$2; shift 2 ;;
    --dir=*) DIR=${1#--dir=}; shift ;;
    --no-start) START=0; shift ;;
    -h|--help)
      say "sh $(basename "$0")              install the game maker, then open it"
      say "sh $(basename "$0") --no-start   install it only"
      say "sh $(basename "$0") --dir DIR    install it in DIR, not $DIR"
      exit 0 ;;
    *) die "$1 is not one of its options (--dir DIR, --no-start, --help)." ;;
  esac
done

# Where it can run.
[ "$(uname -s)" = Linux ] || die "this is for the Linux environment of FydeOS or ChromeOS, or another Debian or Ubuntu."
case "$(uname -m)" in
  x86_64|aarch64) ;;
  *) die "this computer is $(uname -m); the game maker runs on x86_64 or ARM64." ;;
esac
[ "$(id -u)" != 0 ] || die "run it as yourself, without sudo: it installs for you alone, in your own folder."
[ -f "$0" ] || die "save the installer as a file and run it with sh; it cannot be piped."
for tool in tar gzip sha256sum tail; do
  command -v "$tool" >/dev/null 2>&1 || die "this computer has no $tool. Install it with: sudo apt install $tool"
done
command -v curl >/dev/null 2>&1 || command -v wget >/dev/null 2>&1 \
  || die "this computer has neither curl nor wget to download its Python with. Install one with: sudo apt install curl"

case "$DIR" in /*) ;; *) DIR="$(pwd)/$DIR" ;; esac
case "$DIR" in
  *'"'*|*'\'*|*'$'*|*'`'*|*'%'*) die "the folder's name has a character a launcher entry cannot hold (\" \\ \$ \` %). Choose another with --dir." ;;
esac

MARKER="$DIR/game-maker-installed.json"
FILES="$DIR/game-maker-files.txt"
LAUNCHER="$DIR/game-maker-launcher.txt"

# The payload is the file it says it is, or nothing is touched.
GOT=$(tail -n +"$PAYLOAD_LINE" "$0" | sha256sum | cut -d' ' -f1)
[ "$GOT" = "$PAYLOAD_SHA256" ] || die "this file is damaged (its contents' checksum is $GOT, not $PAYLOAD_SHA256). Download it again."

say "Braino! game maker $VERSION ($COMMIT), for FydeOS and ChromeOS"
say "Installing into $DIR"

if [ -e "$DIR" ]; then
  if [ -f "$MARKER" ] && [ ! -e "$DIR/.git" ]; then
    # Another release of the game maker: its files go, what its first start
    # downloaded and the games made with it stay.
    say "The game maker is already there: its files are replaced, and what it downloaded and the games made with it are kept."
    sh "$DIR/tools/game_maker/installer/fydeos/stop.sh" 2>/dev/null || true
    if [ -f "$FILES" ]; then
      while IFS= read -r f; do
        case "$f" in ''|*/|/*|*..*) ;; *) rm -f "$DIR/$f" ;; esac
      done < "$FILES"
    fi
  elif [ -n "$(ls -A "$DIR" 2>/dev/null | grep -v -x -e .game-maker -e wasm)" ]; then
    die "$DIR is there and is not the game maker. Move it, or choose another folder with --dir."
  elif [ -n "$(ls -A "$DIR" 2>/dev/null)" ]; then
    # What an uninstall kept when asked to: the model, the games made.
    say "What an earlier uninstall kept is there, and is kept: $(ls -A "$DIR" | tr '\n' ' ')"
  fi
fi

mkdir -p "$DIR"
tail -n +"$PAYLOAD_LINE" "$0" | tar -xzf - -C "$DIR" --no-same-owner
tail -n +"$PAYLOAD_LINE" "$0" | tar -tzf - > "$FILES"
say "The game maker's files: $(grep -vc '/$' "$FILES") of them."

# A Python to run it on, the one setup.sh pins, and what the first start
# will ask to download (setup.py --status downloads nothing).
say ""
if ! sh "$DIR/tools/game_maker/setup.sh" --status; then
  die "its Python did not download. Run the installer again to carry on."
fi

# The launcher: two entries, which FydeOS and ChromeOS show beside their own
# apps, and the icon they use.
APPS="$DATA/applications"
ICON="$DATA/icons/hicolor/scalable/apps/braino-game-maker.svg"
OPEN_ENTRY="$APPS/braino-game-maker.desktop"
STOP_ENTRY="$APPS/braino-game-maker-stop.desktop"
HERE_FYDEOS="$DIR/tools/game_maker/installer/fydeos"
mkdir -p "$APPS" "$(dirname "$ICON")"
cp "$DIR/tools/braino-badge.svg" "$ICON"
cat > "$OPEN_ENTRY" <<EOF
[Desktop Entry]
Type=Application
Version=1.0
Name=Braino! Game Maker
Comment=Make a Braino! game from a card with a free coding model on this computer
Exec="$HERE_FYDEOS/open.sh"
Icon=braino-game-maker
Terminal=false
Categories=Development;Education;
StartupNotify=false
EOF
cat > "$STOP_ENTRY" <<EOF
[Desktop Entry]
Type=Application
Version=1.0
Name=Stop Braino! Game Maker
Comment=Stop the game maker and the coding model it started
Exec="$HERE_FYDEOS/stop.sh"
Icon=braino-game-maker
Terminal=false
Categories=Development;Education;
StartupNotify=false
EOF
# Where they went, for the uninstaller: the folder they are under first.
printf '%s\n' "$DATA" "$OPEN_ENTRY" "$STOP_ENTRY" "$ICON" > "$LAUNCHER"
command -v update-desktop-database >/dev/null 2>&1 && update-desktop-database "$APPS" 2>/dev/null || true

say ""
say "Installed. Braino! Game Maker is in the launcher; it opens the maker's page in the browser."
say "Stop Braino! Game Maker, also in the launcher, stops it."
say "To remove it, run this in the Terminal:"
say "  sh $HERE_FYDEOS/uninstall.sh"
if [ "$START" = 1 ]; then
  say ""
  say "Opening it now."
  sh "$HERE_FYDEOS/open.sh"
fi
exit 0
