# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
#
# Part of Braino! -- https://github.com/iamankushpandit/Gume
# Free software under GPL-3.0-or-later. Reusing any part of this file, in
# any work, must keep this notice, credit iamankushpandit as the
# author, and stay under the same licence with corresponding source
# offered. See LICENSE and NOTICE.md.

# Everything in this tree is the board's: the Raspberry Pi firmware and
# kernel, the card layout and the init scripts. Braino itself comes from
# host/buildroot/ (BRAINO_PROGRAM), the same packages every image builds. The system files
# (overlay, BusyBox options) are the Zero 2 W's, shared: only the boot
# layer differs.
# This tree has no packages of its own yet.
include $(sort $(wildcard $(BR2_EXTERNAL_BRAINO_RPIZEROW_PATH)/package/*/*.mk))
