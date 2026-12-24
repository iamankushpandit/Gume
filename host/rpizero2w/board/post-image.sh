#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
#
# Part of Braino! -- https://github.com/iamankushpandit/Gume
# Free software under GPL-3.0-or-later. Reusing any part of this file, in
# any work, must keep this notice, credit iamankushpandit as the
# author, and stay under the same licence with corresponding source

# Assembles the card image from what Buildroot produced, then a gzip copy for
# downloading and the hashes of both, as host/rg40xxv/ does.
set -eu
EXT=$BR2_EXTERNAL_BRAINO_RPIZERO2W_PATH
GENIMAGE_TMP="$BUILD_DIR/genimage.tmp"
ROOTPATH_TMP=$(mktemp -d)
trap 'rm -rf "$ROOTPATH_TMP"' EXIT
rm -rf "$GENIMAGE_TMP"
# Buildroot copies these two when it installs the firmware package and not
# again, so a rebuild after changing one shipped the old settings.
cp "$EXT/board/config.txt" "$EXT/board/cmdline.txt" "$BINARIES_DIR/rpi-firmware/"
genimage --rootpath "$ROOTPATH_TMP" --tmppath "$GENIMAGE_TMP" \
    --inputpath "$BINARIES_DIR" --outputpath "$BINARIES_DIR" \
    --config "$EXT/board/genimage.cfg"
cd "$BINARIES_DIR"
gzip -9 -n -k -f braino-rpizero2w.img
sha256sum braino-rpizero2w.img braino-rpizero2w.img.gz >braino-rpizero2w.sha256
ls -l braino-rpizero2w.img braino-rpizero2w.img.gz Image
