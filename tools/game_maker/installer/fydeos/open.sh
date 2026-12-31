#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
#
# Part of Braino! -- https://github.com/iamankushpandit/Gume
# Free software under GPL-3.0-or-later. Reusing any part of this file, in
# any work, must keep this notice, credit iamankushpandit as the
# author, and stay under the same licence with corresponding source
# offered. See LICENSE and NOTICE.md.

# What Braino! Game Maker in the FydeOS or ChromeOS launcher runs: start the
# game maker, with no window of its own, and open its page in the browser.
# The page is on 127.0.0.1 inside the Linux container; the system's own
# port forwarding brings it to the browser outside, at the same address.
# When the maker is already running it only opens the page again.
#
# What it prints goes to .game-maker/maker.log in the install folder.
# Stop Braino! Game Maker (stop.sh) stops it.
set -eu

HERE=$(cd "$(dirname "$0")" && pwd)
DIR=$(cd "$HERE/../../../.." && pwd)
WORK="$DIR/.game-maker"
PY="$WORK/runtime/python/bin/python3"
URL="http://127.0.0.1:${BRAINO_MAKER_PORT:-8765}/"
LOG="$WORK/maker.log"

# The browser outside the container: garcon-url-handler is how the Linux
# environment hands a link to it, where there is one.
if [ -z "${BROWSER:-}" ] && command -v garcon-url-handler >/dev/null 2>&1; then
  BROWSER=garcon-url-handler
  export BROWSER
fi

answers() {
  "$PY" -c 'import sys, urllib.request; urllib.request.urlopen(sys.argv[1], timeout=2)' "$URL" \
    >/dev/null 2>&1
}

mkdir -p "$WORK"
if [ ! -x "$PY" ]; then
  # The installer stopped before its Python was there: fetch it now.
  sh "$DIR/tools/game_maker/setup.sh" --status >>"$LOG" 2>&1
fi

if answers; then
  echo "The game maker is already running; opening $URL"
  exec "$PY" -m webbrowser -t "$URL"
fi

cd "$DIR"
echo "Starting the game maker; its page is $URL and what it prints goes to $LOG"
nohup "$PY" "$DIR/tools/game_maker/talk_server.py" >"$LOG" 2>&1 </dev/null &
echo $! > "$WORK/maker.pid"
# talk_server.py opens the page itself once it is listening.
