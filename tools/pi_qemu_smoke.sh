#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
#
# Part of Braino! -- https://github.com/iamankushpandit/Gume
# Free software under GPL-3.0-or-later. Reusing any part of this file, in
# any work, must keep this notice, credit iamankushpandit as the
# author, and stay under the same licence with corresponding source


# Boots a Raspberry Pi Zero card image once in QEMU and checks that Braino
# itself is running on it and answering. A test of the image, not of the
# board:
#
#   tools/pi_qemu_smoke.sh ~/braino-rpizero2w/out/images   # Zero 2 W
#   tools/pi_qemu_smoke.sh ~/braino-rpizerow/out/images    # Zero W / WH
#   BRAINO_EXPECT_COMMIT=1a2b3c4 tools/pi_qemu_smoke.sh ...  # and that build
#
# Which board it is comes from the image found there. QEMU's raspi3b machine
# is the Zero 2 W's BCM2837 and its raspi0 the Zero W's BCM2835, but each
# it has no GPU firmware, HDMI or Wi-Fi. So the kernel and the device tree
# are handed to QEMU directly instead of booted by start.elf, the kernel
# command line is given here (cmdline.txt is the firmware's to read), and
# the serial port is the second UART, as on the board. What it shows: the
# kernel boots, the read-only system partition mounts, the image's init
# scripts run, the data partition mounts, braino-run starts Braino, and
# Braino answers its serial console's `identify` with this image's version
# -- the program past its start-up, in its loop, reading and replying.
#
# The command line carries braino.selftest=1, which braino-run reads: with no
# display for the kernel to drive, Braino draws into memory
# (BRAINO_DISPLAY=none, host/src/HostDrm.h) instead of waiting for a
# television, and its output goes to this console as well as its log. That
# is the only difference from a card in a Pi, and the card's own cmdline.txt
# never says it.
set -eu
IMAGES=${1:?usage: $0 <images directory>}
if [ -f "$IMAGES/braino-rpizero2w.img" ]; then
    CARD=braino-rpizero2w.img DTB=bcm2710-rpi-zero-2-w.dtb KERNEL=Image
    QEMU_BIN=qemu-system-aarch64 MACHINE=raspi3b MEM=1G
else
    CARD=braino-rpizerow.img DTB=bcm2708-rpi-zero-w.dtb KERNEL=zImage
    QEMU_BIN=qemu-system-arm MACHINE=raspi0 MEM=512M
fi
WORK=$(mktemp -d)
QEMU=
cleanup() {
    [ -n "$QEMU" ] && kill "$QEMU" 2>/dev/null || true
    rm -rf "$WORK"
}
trap cleanup EXIT
cp "$IMAGES/$CARD" "$WORK/card.img"
# QEMU's SD card must be a power of two in size.
qemu-img resize -q -f raw "$WORK/card.img" 1G
# On both boards the PL011 belongs to Bluetooth and the console is the mini
# UART, which QEMU's machines do not let the 8250 driver register: the
# kernel boots and nothing after the early console is seen. The test's own
# copy of the device tree drops the Bluetooth node, so the PL011 is a plain
# console (ttyAMA1, by the tree's aliases). The card's device tree is
# not touched.
cp "$IMAGES/$DTB" "$WORK/test.dtb"
fdtput -r "$WORK/test.dtb" /soc/serial@7e201000/bluetooth
# QEMU's raspi0 maps nothing at the ASB bridge (0x2000a000; its monitor says
# "Cannot access memory"), so the power driver's read of the bridge's ID is
# a bus error that stops the kernel. raspi3b answers that read with 0 and the
# driver gives up politely. The test's copy leaves the bridge out, which the
# driver takes as "no power domains"; everything else boots as on the card.
if [ "$MACHINE" = raspi0 ]; then
    fdtput -t s "$WORK/test.dtb" /soc/watchdog@7e100000 reg-names pm
    fdtput -t x "$WORK/test.dtb" /soc/watchdog@7e100000 reg 7e100000 114
fi
LOG="$WORK/serial.log"
# The serial port is QEMU's standard input and output. Its input is a FIFO
# this script holds open both ways, so QEMU never sees the end of it and
# whatever is written to it is typed on the console.
mkfifo "$WORK/in"
exec 3<>"$WORK/in"
timeout 900 "$QEMU_BIN" -M "$MACHINE" -m "$MEM" -nographic -no-reboot \
    -kernel "$IMAGES/$KERNEL" -dtb "$WORK/test.dtb" \
    -drive file="$WORK/card.img",if=sd,format=raw \
    -append "root=/dev/mmcblk0p2 rootfstype=ext4 rootwait ro console=ttyAMA1,115200 loglevel=4 braino.selftest=1" \
    -serial mon:stdio -serial null <"$WORK/in" >"$LOG" 2>&1 &
QEMU=$!

alive() { kill -0 "$QEMU" 2>/dev/null; }
seen() { grep -q "$1" "$LOG"; }

# Up to five minutes for the kernel, init and braino-run.
started=
for _ in $(seq 1 300); do
    if seen "braino: starting Braino"; then started=1; break; fi
    alive || break
    sleep 1
done

# Then up to ten minutes for Braino to answer. TCG emulates a Zero W's one
# core slowly, and Braino's first start runs the boot splash before its
# loop, so `identify` is typed every fifteen seconds until a reply comes;
# the console holds a line typed before Braino reads it. Only the reply's
# own shape counts -- the console echoes what is typed.
answer=
if [ -n "$started" ]; then
    i=0
    while [ "$i" -lt 600 ]; do
        if [ $((i % 15)) -eq 0 ]; then printf 'identify\n' >&3; fi
        answer=$(grep -a -o 'ok v="1" device="[^"]*" board="[^"]*" version="[^"]*" build="[^"]*"' "$LOG" | head -n 1 || true)
        [ -n "$answer" ] && break
        alive || break
        sleep 1
        i=$((i + 1))
    done
fi
# Then the tests every platform is given, as far as a console with no screen
# can take them (docs/TESTING-A-PLATFORM.md, tools/driver_pi.py): the same
# program, still running, typed at through the same FIFO.
played=1
if [ -n "$answer" ]; then
    python3 "$(dirname "$0")/walk_test.py" "$WORK" --on pi || played=
fi
kill "$QEMU" 2>/dev/null || true
wait "$QEMU" 2>/dev/null || true
QEMU=
exec 3>&-

echo "---- serial (last 80 lines) ----"
tail -n 80 "$LOG"
echo "--------------------------------"
ok=1
for want in "braino: system up" "braino: starting Braino" "signatures: the check works"; do
    if seen "$want"; then echo "seen:     $want"; else echo "NOT SEEN: $want"; ok=; fi
done
seen "data partition unusable\|no data partition" && echo "the data partition did not mount" && ok=
# A module the kernel cannot read is a driver missing on the board: Wi-Fi,
# CEC, sound. It was every module once, xz-compressed for a BusyBox modprobe.
seen "Invalid ELF header magic" && echo "a kernel module was refused (compressed?)" && ok=
# QEMU never reads config.txt, so it cannot show the display driver waiting
# on HDMI sound; this is the half of that it can see (S05hardware).
seen "no HDMI sound codec" && echo "the HDMI sound codec did not load, and the display waits for it" && ok=
# The card starts a Braino that died again, so a second start is a crash
# whatever answered afterwards. Its output is a pipe here, so how it ended is
# not said; a start is.
starts=$(grep -a -c "braino: starting Braino" "$LOG" || true)
[ "$starts" -gt 1 ] && echo "Braino was started $starts times: it died and the card started it again" && ok=
# A sanitizer's or the C++ runtime's last words, if Braino died on the way.
seen "terminate called\|Segmentation fault\|Aborted" && echo "Braino stopped abnormally" && ok=
if [ -n "$answer" ]; then
    echo "Braino answered: $answer"
    case "$answer" in
        *'version="'*'+linux-'*) ;;
        *) echo "its version does not name a Linux build"; ok= ;;
    esac
    if [ -n "${BRAINO_EXPECT_COMMIT:-}" ]; then
        case "$answer" in
            *"@ $BRAINO_EXPECT_COMMIT\""*) echo "it is commit $BRAINO_EXPECT_COMMIT" ;;
            *) echo "it is not commit $BRAINO_EXPECT_COMMIT"; ok= ;;
        esac
    fi
else
    echo "NOT SEEN: Braino's answer to identify"
    ok=
fi
[ -n "$played" ] || { echo "pi_qemu_smoke: Braino answers, and a test of its console failed (above)"; exit 1; }
[ -n "$ok" ] || { echo "pi_qemu_smoke: Braino did not start and answer on this image"; exit 1; }
echo "pi_qemu_smoke: Braino is running and answering"
