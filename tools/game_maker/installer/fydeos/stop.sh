#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
#
# Part of Braino! -- https://github.com/iamankushpandit/Gume
# Free software under GPL-3.0-or-later. Reusing any part of this file, in
# any work, must keep this notice, credit iamankushpandit as the
# author, and stay under the same licence with corresponding source
# offered. See LICENSE and NOTICE.md.

# What Stop Braino! Game Maker in the FydeOS or ChromeOS launcher runs, and
# what the uninstaller runs first: stop the game maker of this install
# folder, and the coding model it started. The maker stops the model itself
# when it is asked to stop (SIGTERM); anything of this folder's still
# running after fifteen seconds is ended. Nothing outside the folder is
# touched: a process is this install's only if its command line names it.
set -u

HERE=$(cd "$(dirname "$0")" && pwd)
DIR=$(cd "$HERE/../../../.." && pwd)
WORK="$DIR/.game-maker"

# The processes whose command line names this folder's maker or its model.
ours() {
  for p in /proc/[0-9]*; do
    pid=${p#/proc/}
    [ "$pid" = "$$" ] && continue
    cmd=$(tr '\0' ' ' 2>/dev/null < "$p/cmdline") || continue
    case "$cmd" in
      *"$DIR/tools/game_maker/talk_server.py"*|*"$WORK/runtime/llama/"*|*"$WORK/voice/"*) echo "$pid" ;;
      *"$DIR/tools/game_maker/maker.py"*) echo "$pid" ;;     # an earlier version's page
    esac
  done
}

pids=$(ours)
if [ -z "$pids" ]; then
  echo "The game maker is not running."
  rm -f "$WORK/maker.pid"
  exit 0
fi
echo "Stopping the game maker."
# shellcheck disable=SC2086
kill -TERM $pids 2>/dev/null || true
n=0
while [ -n "$(ours)" ] && [ $n -lt 15 ]; do
  sleep 1
  n=$((n + 1))
done
left=$(ours)
if [ -n "$left" ]; then
  echo "Still running after 15 seconds; ending it."
  # shellcheck disable=SC2086
  kill -KILL $left 2>/dev/null || true
fi
rm -f "$WORK/maker.pid"
echo "Stopped."
