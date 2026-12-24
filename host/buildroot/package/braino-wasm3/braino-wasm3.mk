# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
#
# Part of Braino! -- https://github.com/iamankushpandit/Gume
# Free software under GPL-3.0-or-later. Reusing any part of this file, in
# any work, must keep this notice, credit iamankushpandit as the
# author, and stay under the same licence with corresponding source
# offered. See LICENSE and NOTICE.md.

################################################################################
#
# braino-wasm3
#
################################################################################

# The interpreter for games from a card (src/wasm/), at the version
# host/cmake/BrainoSources.cmake and platformio.ini pin. As a package it is fetched,
# hash-checked and listed in legal-info under its own licence.
BRAINO_WASM3_VERSION = v0.5.0
BRAINO_WASM3_SITE = $(call github,wasm3,wasm3,$(BRAINO_WASM3_VERSION))
BRAINO_WASM3_LICENSE = MIT
BRAINO_WASM3_LICENSE_FILES = LICENSE
BRAINO_WASM3_INSTALL_TARGET = NO

$(eval $(generic-package))
