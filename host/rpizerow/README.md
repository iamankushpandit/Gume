# Braino! for the Raspberry Pi Zero W and Zero WH — on a television

This directory builds a microSD card image on which a Raspberry Pi Zero W, or
a Zero WH (the same board with its header soldered on), is Braino and nothing
else. Plug it into a television's HDMI input, plug in a gamepad or a
keyboard, power it, and the television shows Braino.

**Booted on a Zero WH on 2026-12-15, with its picture on a television.**
Wi-Fi, phones, sound and controls on it are not yet
reported. `tools/pi_qemu_smoke.sh` boots it in QEMU's `raspi0`
until Braino answers `identify` on the serial console. QEMU maps nothing at the ASB bridge
(`0x2000a000`), and the kernel's power driver reads that bridge's ID, so the
test's own copy of the device tree leaves the bridge out; the card's keeps
it. Given a virtual HDMI display (the kernel's `vkms`, built for a one-off
test and not in the image), the image's Braino also ran there on the emulated
ARMv6 core and drew its first screen at 720p. Wi-Fi, phones, sound
and speed are the board's to show: the checklist below.

It is the Zero 2 W's image ([`host/rpizero2w/`](../rpizero2w/README.md)) for
an older processor, and everything that README says about
[what it needs](../rpizero2w/README.md#what-it-needs) -- a TV remote over
HDMI-CEC, a USB keyboard or a USB gamepad to hand for the first start, and
phones, on your Wi-Fi or on the network the console makes when it has none --
controls, the network, group games, games from a card, writing a card and
[updating one while keeping the players](../rpizero2w/README.md#updating-a-card-keeping-the-players)
holds here unchanged. Its update is `braino-rpizerow-update.zip`, written by
the same `Update-Braino-Card.cmd`, which tells the boards apart by the kernel on
`BRAINO` (`zImage` here) and refuses the other board's. What differs:

## Its own processor family, so its own Braino program

The Zero 2 W has a 64-bit Cortex-A53 with four cores; the Zero W has one
32-bit ARMv6 core (ARM1176JZF-S) at 1 GHz. A 64-bit image does not start on
it, so this is a second processor family and a second Braino program,
reporting `<version>+linux-arm`. `tools/check_linux_images.py` holds its
toolchain block as the one for every 32-bit ARM image, as it does the
aarch64 block for the RG40XX V and the Zero 2 W. Nothing in `src/` or
`host/src/` changed for it: which board it is, is still found at start-up,
from the device tree (`raspberrypi,model-zero-w`, profile
`host/consoles/raspberrypi-zero-w.conf`).

| | Shared | This board's own |
|---|---|---|
| Braino | `host/buildroot/`, built for ARMv6 at `-O2` (one core draws every frame) | — |
| System | The Zero 2 W's overlay and BusyBox options (`host/rpizero2w/board/`), by path | — |
| Boot layer | — | `config.txt` (32-bit `zImage`), `bcmrpi` kernel with one patch (below), `bcm2708-rpi-zero-w` device tree, CYW43430 firmware, card layout |

## The kernel's one patch: an alarm set too late

Everything that sleeps on this processor waits for one timer, which rings
only when its counter equals the time it was set to. An alarm written just
after its moment was therefore missed, and nothing that sleeps woke again
until the counter came round, up to 71 minutes later: a still picture that
answers nothing. In QEMU on a busy computer that stopped about a third of
the starts. A board can meet it too, because the USB driver's interrupt can
come between the two steps; nobody has reported it on one.

**If the picture stops and nothing answers for a minute, unplug the Pi and
plug it in again**; players and saved scores are kept. A card written before
this fix can do it, and an update cures that; on a card with the fix, please
report it.

`board/patches/linux/` holds Raspberry Pi's own fix, commit `dcc3a57b713f`
of [their kernel](https://github.com/raspberrypi/linux) (Phil Elwell,
17 November 2026, GPL-2.0+ as the file it changes); this image's kernel is
older than it. Take the patch away when `braino_rpizerow_defconfig` names a
kernel that has it. `board/post-build.sh` refuses an image whose kernel was
built without it: a build folder from before the patch needs
`host/rpizerow/build.sh linux-dirclean` once. The Zero 2 W's and the
RG40XX V's kernels use the processor's own timer and do not need it.

## The screen: 720p

One core converts and presents every frame in software, so the profile says
`display_max = 1280x720`: Braino lays out on 426x240 at scale 3, and a 1080p
or 4K television upscales. A quarter of 1080p's pixels is what makes a frame
fit the budget on this processor; the first boot measures it.

## Building and writing

```sh
host/rpizerow/build.sh      # ~/braino-rpizerow/out/images/braino-rpizerow.img(.gz)
tools/pi_qemu_smoke.sh ~/braino-rpizerow/out/images
```

**Build both Pi images together**, so they never drift apart:
`tools/build_pi_images.sh` builds this one and the Zero 2 W's from one
commit, starts each in QEMU and fails unless both hold that commit.

CI builds it beside the Zero 2 W's (`.github/workflows/pi-image.yml`, one job
per board, on an OS base of its own when only Braino changed: the Zero 2 W's
README says how), on a push that reaches it, on a pull request that changes the platform and on every release, which
publishes it only once it has answered in QEMU, in the release
`card-rpi-v<version>`. Write it as the Zero 2 W's README says.

## First boot on the board

The Zero 2 W's checklist, with these differences:

1. **Wi-Fi and Bluetooth** are the CYW43430: `brcmfmac43430-sdio` and
   `BCM43430A1` in `dmesg.txt`.
2. **Speed is the question.** System Info's Memory tab at 720p: worst frame
   under ~40 ms on the launcher and in a busy game. If it is not, the next
   step is drawing into a 16-bit DRM buffer so no frame is converted.
3. **The GPU's memory** is `gpu_mem=64`, kept generous for the first boot;
   lower it once the board is seen to boot with less.
4. **Power.** A 5 V 1.2 A supply is the board's own figure; check for
   `Undervoltage detected` in `dmesg.txt` with a gamepad plugged in.

<!-- SPDX-License-Identifier: GPL-3.0-or-later -->
<!-- SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit -->

---

*Part of [Braino!](https://github.com/iamankushpandit/Gume) by [iamankushpandit](https://github.com/iamankushpandit). Copyright © 2026 iamankushpandit, licensed [GPL-3.0-or-later](https://github.com/iamankushpandit/Gume/blob/main/LICENSE) alongside the code — reuse of this document, in whole or in part, must keep this attribution and stay under the same licence. See [NOTICE.md](https://github.com/iamankushpandit/Gume/blob/main/NOTICE.md).*
