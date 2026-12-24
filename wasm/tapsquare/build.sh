#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
#
# Part of Braino! -- https://github.com/iamankushpandit/Gume
# Free software under GPL-3.0-or-later. Reusing any part of this file, in
# any work, must keep this notice, credit iamankushpandit as the
# author, and stay under the same licence with corresponding source
# offered. See LICENSE and NOTICE.md.

# Builds tapsquare.wasm with clang and wasm-ld alone: no libc, no WASI.
#
#   sh wasm/tapsquare/build.sh        (clang 15 or later with the wasm32 target)
#
# The flags are the ones every game the game maker makes is built with
# (tools/game_maker/card.py, FLAGS); wasm/duel/build.sh says why each is
# there.
set -eu
cd "$(dirname "$0")"
CLANG=${CLANG:-clang}
"$CLANG" --target=wasm32 -Os -fno-inline -nostdlib -fno-builtin \
  -Wl,--no-entry -Wl,--strip-all \
  -Wl,--allow-undefined -Wl,--stack-first \
  -Wl,-z,stack-size=1024 -Wl,--initial-memory=65536 \
  -Wl,--max-memory=65536 -Wl,--export=__heap_base \
  -o tapsquare.wasm tapsquare.c
ls -l tapsquare.wasm
