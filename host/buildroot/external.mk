# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
#
# Part of Braino! -- https://github.com/iamankushpandit/Gume
# Free software under GPL-3.0-or-later. Reusing any part of this file, in
# any work, must keep this notice, credit iamankushpandit as the
# author, and stay under the same licence with corresponding source
# offered. See LICENSE and NOTICE.md.

# Braino itself and the three Arduino libraries it compiles, shared by every
# whole-device Linux image (host/rg40xxv/, host/rpizero2w/). Each image adds
# its own external tree beside this one for everything that is the board's:
# bootloader, kernel, device tree, firmware blobs, init scripts, card layout.
# So two boards of one processor family -- the RG40XX V and the Raspberry Pi
# Zero 2 W are both aarch64 -- build the same braino with the same options,
# and the program finds out at start-up which board it is on
# (host/src/HostConsole.h).
include $(sort $(wildcard $(BR2_EXTERNAL_BRAINO_PROGRAM_PATH)/package/*/*.mk))
