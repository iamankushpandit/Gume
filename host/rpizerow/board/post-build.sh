#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
#
# Part of Braino! -- https://github.com/iamankushpandit/Gume
# Free software under GPL-3.0-or-later. Reusing any part of this file, in
# any work, must keep this notice, credit iamankushpandit as the
# author, and stay under the same licence with corresponding source

# Runs on the finished root filesystem before it is packed: keeps only the
# firmware this board uses, installs the console profiles, drops the init
# scripts of services Braino does not have, and checks what the image
# promises about the network on what was really built.
set -eu
TARGET=$1
EXT=$BR2_EXTERNAL_BRAINO_RPIZEROW_PATH

# Firmware: the Zero W's CYW43430 (Wi-Fi as brcmfmac43430-sdio*, Bluetooth
# as BCM43430A1) and the regulatory database. The package carries every Pi's.
FW=$TARGET/lib/firmware
if [ -d "$FW" ]; then
    find "$FW" \( -type f -o -type l \) | while read -r f; do
        case "${f#"$FW"/}" in
            brcm/brcmfmac43430-sdio*|brcm/BCM43430A1*|cypress/cyfmac43430-sdio*|regulatory.db*) ;;
            *) rm -f "$f" ;;
        esac
    done
    find "$FW" -depth -type d -empty -delete
fi

# The root filesystem is mounted read-only, so every mount point has to be
# in it already: /data is Braino's partition (S01data), /media holds the
# game cards in the USB port (S03cards).
mkdir -p "$TARGET/data" "$TARGET/media"

# The console profiles: Braino picks one at start-up from the device tree
# (host/src/HostConsole.h). This board's device tree must have one.
CONSOLES=$EXT/../consoles
rm -rf "$TARGET/etc/braino/consoles"
mkdir -p "$TARGET/etc/braino/consoles"
install -m 0644 "$CONSOLES"/*.conf "$TARGET/etc/braino/consoles/"
DTS=$(ls "$BUILD_DIR"/linux-*/arch/arm/boot/dts/broadcom/bcm2708-rpi-zero-w.dts 2>/dev/null | head -1)
if [ -n "$DTS" ]; then
    model=$(sed -n 's/^[[:space:]]*compatible = "\([^"]*\)".*/\1/p' "$DTS" | head -n 1)
    if [ -z "$model" ] || ! grep -qs "^match = $model[[:space:]]*$" "$CONSOLES"/*.conf; then
        echo "post-build: no profile in host/consoles/ has \"match = $model\" (${DTS##*/})" >&2
        exit 1
    fi
fi

# No logging daemons, no network services: the overlay's scripts are the
# system. dnsmasq and hostapd are installed for the console's own network
# for phones, which Braino starts and stops itself; neither runs at boot.
for s in S01syslogd S01seedrng S02klogd S02sysctl S10mdev S11modules S15watchdog \
         S41ifplugd S50crond S50telnet S80dnsmasq S90httpd; do
    rm -f "$TARGET/etc/init.d/$s"
done

KCONFIG=$(ls "$BUILD_DIR"/linux-*/.config 2>/dev/null | grep -v headers | head -1)
if [ -z "$KCONFIG" ]; then
    echo "braino: no kernel .config to check under $BUILD_DIR" >&2
    exit 1
fi
if grep -q '^CONFIG_IPV6=' "$KCONFIG"; then
    echo "braino: this kernel has IPv6, which would give the console an address" >&2
    echo "  built from its Wi-Fi MAC. board/linux.fragment switches it off; if it" >&2
    echo "  changed after the kernel was configured, run: build.sh linux-dirclean" >&2
    exit 1
fi
# The kernel in the image has the timer patch (board/patches/linux): without
# it an alarm written too late stops everything that sleeps for up to 71
# minutes, on a board or in QEMU. A kernel unpacked before the patch was
# added keeps building without it, so the source that was built is read.
TIMER=${KCONFIG%/.config}/drivers/clocksource/bcm2835_timer.c
if ! grep -q 'return -ETIME;' "$TIMER"; then
    echo "braino: this kernel's timer can be left with an alarm in the past" >&2
    echo "  (board/patches/linux was not applied); run: build.sh linux-dirclean" >&2
    exit 1
fi
if grep -q '^[[:space:]]*network=' "$TARGET/etc/wpa_supplicant.conf"; then
    echo "braino: /etc/wpa_supplicant.conf names a network; the overlay's must not" >&2
    exit 1
fi
