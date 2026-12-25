#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
#
# Part of Braino! -- https://github.com/iamankushpandit/Gume
# Free software under GPL-3.0-or-later. Reusing any part of this file, in
# any work, must keep this notice, credit iamankushpandit as the
# author, and stay under the same licence with corresponding source
# offered. See LICENSE and NOTICE.md.

# Builds runaway.wasm with clang and wasm-ld alone: no libc, no WASI.
#
#   sh wasm/runaway/build.sh          (clang 15 or later with the wasm32 target)
#
# The linear memory is one 64 KB page as wasm declares it, but the console
# allocates only what it lets an app have (WASM_MEMORY_LIMIT in
# src/wasm/WasmApp.cpp), so the data, the buffers and the 4 KB stack must fit
# under that; --stack-first puts the stack at the bottom, where an overflow
# traps instead of running into the data.
set -eu
cd "$(dirname "$0")"
CLANG=${CLANG:-clang}
"$CLANG" --target=wasm32 -Os -nostdlib -fno-builtin \
  -Wl,--no-entry -Wl,--strip-all -Wl,--allow-undefined \
  -Wl,--stack-first -Wl,-z,stack-size=1024 \
  -Wl,--initial-memory=65536 -Wl,--max-memory=65536 \
  -Wl,--export=__heap_base \
  -o runaway.wasm runaway.c
ls -l runaway.wasm
