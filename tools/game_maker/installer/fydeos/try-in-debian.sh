#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
#
# Part of Braino! -- https://github.com/iamankushpandit/Gume
# Free software under GPL-3.0-or-later. Reusing any part of this file, in
# any work, must keep this notice, credit iamankushpandit as the
# author, and stay under the same licence with corresponding source
# offered. See LICENSE and NOTICE.md.

# Try the FydeOS installer as a person would, in a fresh Debian container,
# the nearest thing to FydeOS's and ChromeOS's own Linux environment that a
# GitHub runner (or WSL) has:
#
#   docker run --rm -v "$PWD:/src:ro" debian:12 \
#     sh /src/tools/game_maker/installer/fydeos/try-in-debian.sh /src/dist-maker/braino-<version>-game-maker-fydeos.sh
#
# As root it installs curl (the container has no downloader; FydeOS's has),
# makes an ordinary user and runs itself again as that user, who:
#
#   1. installs it, and finds its files, its Python and two launcher entries;
#   2. runs the installed copy's own tests and file checks;
#   3. starts it the way the launcher does (the Exec line of its entry),
#      asks its page what the first start would download, which downloads
#      nothing, and opens it a second time, which must not start a second;
#   4. stops it the way the launcher's Stop entry does;
#   5. uninstalls it answering No twice, with a model and a game in place,
#      and finds exactly those kept and everything else gone;
#   6. installs it again over them, and uninstalls it answering Yes twice;
#   7. finds the home folder as it was before step 1.
#
# Every step fails loudly; nothing is allowed to pass quietly. Downloads:
# the Python setup.sh pins (about 57 MB), unless BRAINO_PYTHON_ARCHIVE names
# that archive already on disk.
set -eu
LC_ALL=C
export LC_ALL

INSTALLER=${1:?usage: try-in-debian.sh <braino-...-game-maker-fydeos.sh>}
fail() { printf '::error::%s\n' "$*" >&2; exit 1; }
step() { printf '\n=== %s\n' "$*"; }

if [ "$(id -u)" = 0 ] && [ "${2:-}" != --as-user ]; then
  if ! command -v curl >/dev/null 2>&1; then
    step "curl, which the container lacks"
    apt-get update -qq
    DEBIAN_FRONTEND=noninteractive apt-get install -y -qq --no-install-recommends ca-certificates curl
  fi
  id maker >/dev/null 2>&1 || useradd -m -s /bin/sh maker
  cp "$INSTALLER" /home/maker/
  cp "$0" /home/maker/try-in-debian.sh
  if [ -n "${BRAINO_PYTHON_ARCHIVE:-}" ]; then cp "$BRAINO_PYTHON_ARCHIVE" /home/maker/; fi
  chown -R maker:maker /home/maker
  archive=
  [ -n "${BRAINO_PYTHON_ARCHIVE:-}" ] && archive="/home/maker/$(basename "$BRAINO_PYTHON_ARCHIVE")"
  exec su maker -c "cd && BRAINO_PYTHON_ARCHIVE='$archive' sh ./try-in-debian.sh './$(basename "$INSTALLER")' --as-user"
fi

cd "$HOME"
DATA="${XDG_DATA_HOME:-$HOME/.local/share}"
DIR="$DATA/braino-game-maker"
WORK="$DIR/.game-maker"
PY="$WORK/runtime/python/bin/python3"
OPEN_ENTRY="$DATA/applications/braino-game-maker.desktop"
STOP_ENTRY="$DATA/applications/braino-game-maker-stop.desktop"
URL="http://127.0.0.1:${BRAINO_MAKER_PORT:-8765}/"
# The browser the launcher hands the page to: none here, so `true`.
BROWSER=true
export BROWSER

# Everything in the home folder, but this script, the installer and the
# archive it was given, which are the test's own.
snapshot() {
  find "$HOME" -mindepth 1 \( -name try-in-debian.sh -o -name 'braino-*-game-maker-fydeos.sh' \
    -o -name 'cpython-*.tar.gz' \) -prune -o -print | sort
}
exec_line() { sed -n 's/^Exec="\(.*\)"$/\1/p' "$1"; }
running() {
  for p in /proc/[0-9]*; do
    tr '\0' ' ' 2>/dev/null < "$p/cmdline" | grep -q "$DIR/tools/game_maker/maker.py" && return 0
  done
  return 1
}
remains() { find "$DIR" -type f | sed "s|^$DIR/||" | sort | tr '\n' ' '; }

# FydeOS's and ChromeOS's container has ~/.local/share from the start; a
# fresh Debian user does not, and the folders the installer adds under it
# are what the snapshot is for.
mkdir -p "$DATA"
snapshot > /tmp/before.txt

step "1. Install"
sh "$INSTALLER" --no-start
[ -f "$DIR/game-maker-installed.json" ] || fail "no game-maker-installed.json in $DIR"
[ -s "$DIR/game-maker-files.txt" ] || fail "no list of installed files"
[ -x "$PY" ] || fail "no Python at $PY"
"$PY" --version
for e in "$OPEN_ENTRY" "$STOP_ENTRY"; do
  [ -f "$e" ] || fail "no launcher entry $e"
  x=$(exec_line "$e")
  [ -x "$x" ] || fail "$e runs $x, which is not an executable file"
done
[ -f "$DATA/icons/hicolor/scalable/apps/braino-game-maker.svg" ] || fail "no launcher icon"
for f in tools/game_maker/maker.py tools/game_maker/setup.sh wasm/braino.h; do
  [ -f "$DIR/$f" ] || fail "no $f in the installed copy"
done
[ -x "$DIR/tools/game_maker/setup.sh" ] || fail "setup.sh lost its executable mode"
[ ! -e "$DIR/site" ] && [ ! -e "$DIR/docs" ] || fail "the installed copy carries site/ or docs/"
# The Python it downloaded, for step 6, so it is not downloaded twice.
if [ -z "${BRAINO_PYTHON_ARCHIVE:-}" ]; then
  cp "$WORK"/downloads/cpython-*.tar.gz /tmp/
  BRAINO_PYTHON_ARCHIVE=$(ls /tmp/cpython-*.tar.gz)
  export BRAINO_PYTHON_ARCHIVE
fi

step "2. The installed copy's own tests and checks"
for t in test_needs.py test_patch.py test_setup.py test_making.py; do
  "$PY" "$DIR/tools/game_maker/$t" || fail "$t failed in the installed copy"
done
for c in check_licenses.py check_identifiers.py; do
  "$PY" "$DIR/tools/$c" || fail "$c failed in the installed copy"
done

step "3. Start it from the launcher's entry, and ask its page"
sh -c "$(exec_line "$OPEN_ENTRY")"
state=
n=0
while [ $n -lt 30 ]; do
  sleep 2
  n=$((n + 1))
  state=$("$PY" -c 'import sys, urllib.request; print(urllib.request.urlopen(sys.argv[1] + "api/state", timeout=5).read().decode())' "$URL" 2>/dev/null) && break
  state=
done
[ -n "$state" ] || { cat "$WORK/maker.log" 2>/dev/null; fail "the installed game maker's page did not answer"; }
printf '%s' "$state" | "$PY" -c '
import json, sys
s = json.load(sys.stdin)
if not s.get("installed"):
    sys.exit("::error::the page does not know it is an installed copy")
setup = s.get("setup") or {}
if setup.get("ready") or not setup.get("todo"):
    sys.exit("::error::the page does not offer the first start")
for t in setup["todo"]:
    print("  %-58s %9s  from %s" % (t["what"], t["size"], t["from"]))
print("First start offers %s in %d downloads; needs %s, %s free"
      % (setup["total_size"], len(setup["todo"]), setup["needs_size"], setup["free_size"]))
if not any(t["from"] == "huggingface.co" for t in setup["todo"]):
    sys.exit("::error::the first start does not list the coding model")
'
[ ! -e "$WORK/models" ] || fail "asking the page downloaded a model"
sh -c "$(exec_line "$OPEN_ENTRY")"
sleep 3
count=0
for p in /proc/[0-9]*; do
  tr '\0' ' ' 2>/dev/null < "$p/cmdline" | grep -q "$DIR/tools/game_maker/maker.py" && count=$((count + 1))
done
[ "$count" = 1 ] || fail "opening it again left $count game makers running, not 1"

for f in engine/bge-choose.wasm console/braino-web.js console/braino-web.wasm console/THIRD-PARTY-LICENSES.txt; do
  [ -s "$WORK/$f" ] || fail "the installer brought no $f"
done

step "4. Stop it from the launcher's Stop entry"
sh -c "$(exec_line "$STOP_ENTRY")"
if running; then fail "the game maker is still running after Stop"; fi
grep -q "Ctrl+C to stop" "$WORK/maker.log" || fail "the maker's log is not in $WORK/maker.log"

step "5. Uninstall, keeping the model and the games"
mkdir -p "$WORK/models" "$WORK/made/20270101-100000/0001" "$WORK/games/apple-count" "$WORK/card/apps/apple-count" "$DIR/wasm/apple-count"
echo model > "$WORK/models/test.gguf"
echo '{}' > "$WORK/made/20270101-100000/0001/description.json"
echo '{}' > "$WORK/games/apple-count/spec.json"
echo card > "$WORK/card/apps/apple-count/game.wasm"
echo 'int main(void) { return 0; }' > "$DIR/wasm/apple-count/game.c"
printf 'n\nn\n' | sh "$DIR/tools/game_maker/installer/fydeos/uninstall.sh"
want=".game-maker/card/apps/apple-count/game.wasm .game-maker/games/apple-count/spec.json .game-maker/made/20270101-100000/0001/description.json .game-maker/models/test.gguf wasm/apple-count/game.c "
[ "$(remains)" = "$want" ] || fail "kept: $(remains); expected only: $want"
[ ! -e "$OPEN_ENTRY" ] && [ ! -e "$STOP_ENTRY" ] || fail "the launcher entries are still there"

step "6. Install again over what was kept, then uninstall, deleting both"
sh "$INSTALLER" --no-start
[ -f "$WORK/models/test.gguf" ] || fail "installing again lost the kept model"
[ -f "$DIR/wasm/apple-count/game.c" ] || fail "installing again lost the kept game"
printf 'y\ny\n' | sh "$DIR/tools/game_maker/installer/fydeos/uninstall.sh"
[ ! -e "$DIR" ] || fail "$DIR is still there: $(remains)"

step "7. The home folder as it was"
snapshot > /tmp/after.txt
if ! diff /tmp/before.txt /tmp/after.txt; then
  fail "the install and uninstall left the home folder changed (above: < was there before, > is new)"
fi
echo "Installed, started, asked, stopped and uninstalled twice; nothing left behind."
