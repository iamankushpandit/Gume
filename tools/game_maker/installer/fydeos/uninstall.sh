#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
#
# Part of Braino! -- https://github.com/iamankushpandit/Gume
# Free software under GPL-3.0-or-later. Reusing any part of this file, in
# any work, must keep this notice, credit iamankushpandit as the
# author, and stay under the same licence with corresponding source
# offered. See LICENSE and NOTICE.md.

# Remove the Braino! game maker that the FydeOS installer put in this folder.
#
#   sh ~/.local/share/braino-game-maker/tools/game_maker/installer/fydeos/uninstall.sh
#
# It removes every file the installer put there, the Python and everything
# the first start downloaded or built, and the two launcher entries. It asks
# twice, and the answer it takes when nothing is typed is No:
#
#   - whether to delete the coding model too (several gigabytes; keep it if
#     you may install again, so it is not downloaded again);
#   - whether to delete the games you made with it (their source in wasm/,
#     their cards in .game-maker/card).
#
# --delete-model / --keep-model and --delete-games / --keep-games answer
# without asking. What is kept is listed at the end, with the folder to
# delete once you no longer want it. Nothing outside the install folder is
# touched but the launcher entries and the icon the installer wrote.
set -eu

HERE=$(cd "$(dirname "$0")" && pwd)
DIR=$(cd "$HERE/../../../.." && pwd)
WORK="$DIR/.game-maker"
FILES="$DIR/game-maker-files.txt"
LAUNCHER="$DIR/game-maker-launcher.txt"

say() { printf '%s\n' "$*"; }
die() { printf 'Nothing was removed: %s\n' "$*" >&2; exit 1; }

MODEL=ask
GAMES=ask
while [ $# -gt 0 ]; do
  case "$1" in
    --delete-model) MODEL=yes ;;
    --keep-model) MODEL=no ;;
    --delete-games) GAMES=yes ;;
    --keep-games) GAMES=no ;;
    *) die "$1 is not one of its options (--delete-model, --keep-model, --delete-games, --keep-games)." ;;
  esac
  shift
done

# Only ever a folder the FydeOS installer made: never a checkout.
[ -f "$DIR/game-maker-installed.json" ] && [ -f "$FILES" ] \
  || die "$DIR is not a game maker the FydeOS installer put there."
[ ! -e "$DIR/.git" ] || die "$DIR is a git checkout, not an installed game maker."

# yes or no for one question; the answer when nothing is typed is no.
answer() {   # answer <yes|no|ask> <question>
  case "$1" in
    yes) return 0 ;;
    no) return 1 ;;
  esac
  printf '%s [y/N] ' "$2"
  reply=
  read -r reply || reply=
  case "$reply" in
    y|Y|yes|Yes|YES) return 0 ;;
    *) return 1 ;;
  esac
}

say "Removing the Braino! game maker from $DIR"
sh "$HERE/stop.sh"

KEPT=
if [ -d "$WORK/models" ] && [ -n "$(ls -A "$WORK/models")" ]; then
  size=$(du -sh "$WORK/models" | cut -f1)
  if answer "$MODEL" "Delete the coding model it downloaded, too? It is $size, in $WORK/models. Keep it (N) if you may install again, so it is not downloaded again."; then
    rm -rf "$WORK/models"
  else
    KEPT="$KEPT
  the coding model, in $WORK/models"
  fi
fi

DELETE_GAMES=0
if [ -d "$WORK/games" ] || [ -d "$WORK/made" ]; then
  if answer "$GAMES" "Delete the games you made with it, too? They are in $WORK/made and $DIR/wasm, and their cards in $WORK/card."; then
    DELETE_GAMES=1
  else
    DELETE_GAMES=0
    KEPT="$KEPT
  the games you made, in $WORK/made, $DIR/wasm, $WORK/games and $WORK/card"
  fi
fi

# What the installer put there. A game made with the maker is in wasm/ too,
# and is not in this list, so it is still there afterwards unless deleted.
while IFS= read -r f; do
  case "$f" in ''|*/|/*|*..*) ;; *) rm -f "$DIR/$f" ;; esac
done < "$FILES"

# What the first start downloaded, and what the maker made while it ran.
for d in runtime toolchain downloads build pip-cache preview runs voice; do
  rm -rf "$WORK/$d"
done
rm -f "$WORK"/*.json "$WORK/maker.log" "$WORK/maker.pid"
if [ "$DELETE_GAMES" = 1 ]; then
  rm -rf "$WORK/games" "$WORK/made" "$WORK/card" "$DIR/wasm"
elif [ ! -d "$WORK/games" ] && [ ! -d "$WORK/made" ]; then
  rm -rf "$WORK/card"          # no game was made: a card of the sample, if any
fi
find "$DIR" -path "$WORK" -prune -o -type d -name __pycache__ -prune -exec rm -rf {} +

# The launcher entries and the icon.
# The first line is the folder they are under; a folder the installer made
# for them goes too, once it is empty, up to that one.
if [ -f "$LAUNCHER" ]; then
  data=$(head -n 1 "$LAUNCHER")
  tail -n +2 "$LAUNCHER" | while IFS= read -r f; do
    case "$f" in
      "$data"/*/braino-game-maker*.desktop|"$data"/*/braino-game-maker.svg) ;;
      *) continue ;;
    esac
    rm -f "$f"
    d=$(dirname "$f")
    case "$f" in *.desktop)
      command -v update-desktop-database >/dev/null 2>&1 \
        && update-desktop-database "$d" 2>/dev/null || true ;;
    esac
    while [ "$d" != "$data" ] && [ "${d#"$data"/}" != "$d" ] && rmdir "$d" 2>/dev/null; do
      d=$(dirname "$d")
    done
  done
fi

rm -f "$FILES" "$LAUNCHER"
find "$DIR" -depth -type d -empty -delete 2>/dev/null || true

if [ -e "$DIR" ]; then
  if [ -n "$KEPT" ]; then
    say "The game maker is removed. Kept, as you asked:$KEPT"
  else
    say "The game maker is removed. These were not made by it and are still there:"
    find "$DIR" -mindepth 1 | head -20
  fi
  say "Delete the folder $DIR when you no longer want them."
else
  say "The game maker is removed, and nothing of it is left in $DIR."
fi
