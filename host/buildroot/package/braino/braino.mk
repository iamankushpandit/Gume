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
# braino
#
################################################################################

# This repository, as it stands: host/buildroot is two levels below its root.
BRAINO_SITE = $(realpath $(BR2_EXTERNAL_BRAINO_PROGRAM_PATH)/../..)
BRAINO_SITE_METHOD = local
# build.sh works the commit out (a worktree's .git names a Windows path that
# git in WSL cannot follow) and passes it down.
BRAINO_VERSION = $(or $(BRAINO_GIT_COMMIT),local)
BRAINO_SUBDIR = host
# The tree is copied into the build whole; leave out what a desk build of
# the PC program or the boards left in it, which Buildroot never reads and
# which is over a gigabyte (it filled the disk once).
BRAINO_OVERRIDE_SRCDIR_RSYNC_EXCLUSIONS = --exclude /build --exclude /.pio \
	--exclude /site/_build --exclude /site/_releases
# The font compiled into the binary is GPL-3.0-or-later with the font
# exception (host/fonts/README.md); stb_truetype is public domain or MIT.
BRAINO_LICENSE = GPL-3.0-or-later, GPL-3.0-or-later WITH Font-exception-2.0 (FreeSans), Unlicense or MIT (stb_truetype)
BRAINO_LICENSE_FILES = LICENSE NOTICE.md host/fonts/COPYING host/third_party/stb/stb_truetype.h
# The libraries are packages of their own (package/braino-*), so they
# are fetched and listed in legal-info like everything else.
BRAINO_DEPENDENCIES = sdl2 libcurl braino-tft-espi braino-arduinojson braino-map-n-flag braino-wasm3 mbedtls

BRAINO_CONF_OPTS = \
	-DFETCHCONTENT_FULLY_DISCONNECTED=ON \
	-DFETCHCONTENT_SOURCE_DIR_TFT_ESPI=$(BRAINO_TFT_ESPI_DIR) \
	-DFETCHCONTENT_SOURCE_DIR_ARDUINOJSON=$(BRAINO_ARDUINOJSON_DIR) \
	-DFETCHCONTENT_SOURCE_DIR_MAP_N_FLAG=$(BRAINO_MAP_N_FLAG_DIR) \
	-DFETCHCONTENT_SOURCE_DIR_WASM3=$(BRAINO_WASM3_DIR) \
	-DBRAINO_CARD_GAMES=ON \
	-DBRAINO_SYSTEM_MBEDTLS=ON \
	-DBRAINO_HOST_DRM=ON \
	-DBRAINO_HOST_BATTERY=ON \
	-DBRAINO_HOST_STRICT_SECRETS=ON \
	-DBRAINO_HOST_SCREEN_POWER=ON \
	-DBRAINO_VERSION_TAG=$(BRAINO_FAMILY_TAG)

# One program per processor family, so the version names the family, not a
# board: 5.16.0+linux-aarch64 on the RG40XX V and on the Raspberry Pi Zero
# 2 W alike. Which board it is running on is found at start-up and logged
# (`[console] ...`), never compiled in. The battery, the backlight and the
# screen power above are found at run time too, and a board without them
# (the Pi has none of the three) runs without.
BRAINO_FAMILY_TAG = linux-$(BR2_ARCH)

# The copied tree has no .git, so the build stamp is told which commit it is.
BRAINO_MAKE_ENV = BRAINO_BUILD_COMMIT=$(or $(BRAINO_GIT_COMMIT),unknown) \
	BRAINO_BUILD_BRANCH=$(or $(BRAINO_GIT_BRANCH),unknown)

define BRAINO_INSTALL_TARGET_CMDS
	$(INSTALL) -D -m 0755 $(BRAINO_BUILDDIR)/braino $(TARGET_DIR)/usr/bin/braino
endef

$(eval $(cmake-package))
