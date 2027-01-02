# Install it, page 4 of 4

[&larr; Back](01-03-esp32-2432s028-dual-usb.md) &middot; [Install it](01-install.md) &middot; [Contents](../../README.md#the-guide) &middot; [Next &rarr;](02-games.md)

<!-- page -->

### A Raspberry Pi Zero, on a television

A Zero W or Zero WH takes the 32-bit image, `braino-rpizerow.img.gz`, a Zero 2 W
the 64-bit one, `braino-rpizero2w.img.gz`, from the `card-rpi-v<version>` release; the
[Install tab](https://iamankushpandit.github.io/Gume/#flash-pi) has the
commands. The Pi has no buttons and no screen of its own, so besides a
microSD card of 1 GB or more, a television with HDMI and a power supply,
**it needs something to press with**:

- **To set it up**, one of: the **television's remote**, if the television
  passes its keys on over HDMI-CEC (not every one does); a **USB keyboard**;
  or a **USB gamepad**. A keyboard or gamepad goes in the port marked USB,
  not PWR, through a micro-USB OTG adapter. The first-time setup and joining
  Wi-Fi are done with it. Each screen comes up with the selector already on
  the button that goes on, so going on is OK.
- **To play**, the same, or **a phone on the same Wi-Fi network** as the
  console, with nothing to install: it scans the code the television shows
  and is the buzzer in group games, and a remote as well once the four digits
  beside that code are typed into it. With no Wi-Fi network saved, the
  console makes one of its own and the code joins the phone to it, so a phone
  can set the console up too. The code is on the
  television from the start, until a phone has used it or something else is
  pressed, and the console stays awake for it for up to half an hour. Then
  it goes to sleep like any console nobody is using: with only a phone to
  press with, turn it off and on to see the code again.
- Bluetooth gamepads are not supported yet.

**Updating keeps the players.** Writing the card image again replaces
everything on the card: the players, their scores and levels, the settings
and the Wi-Fi network. A card that already has Braino takes the update
instead, from the same release: `braino-rpizerow-update.zip` or
`braino-rpizero2w-update.zip`, with its `.sha256`. It holds the card's boot
partition and its system partition, byte for byte, and replaces only those;
the third partition, `BRAINODATA`, where everything the players have is
kept, is not written. On Windows, download `Update-Braino-Card.cmd` from the
same release and double-click it: it asks for administrator rights, shows the
cards in the PC with a number beside yours, downloads the update for that
board and asks before it writes. The PC's own disks are never listed. It
checks the update against its checksum, refuses a card that is not a Braino Pi
card or is the other board's, and reads `BRAINODATA` before and after to show
it did not change. The same file updates an RG40XX V's card. If Windows blocks
it, press *More info*, then *Run anyway*; or right-click the file, choose
*Properties*, tick *Unblock* and press OK. On Linux and macOS the two parts
are written to the card's first and
second partitions with `dd`. Changes made by hand to `config.txt` on the
boot partition are replaced too.

How the card is built, what each control does, what to check at the first
start and what has been tried on a board are in
[host/rpizero2w/README.md](../../host/rpizero2w/README.md) for the Zero 2 W, and
[host/rpizerow/README.md](../../host/rpizerow/README.md) for what differs on the
Zero W and Zero WH.

---

> **About the images in this README.** These are **rendered mock-ups**, not
> device photos. They are redrawn on a PC by `tools/gen_screens.py` using the
> exact rectangles, fonts and colours from the C++ source, so the layout is
> accurate. The flag and outline artwork *is* the real pixel data, decoded from
> the generated arrays the device draws from. True screenshots aren't possible
> because the target board doesn't wire the panel's MISO line for read-back.

<!-- /page -->

---

[&larr; Back](01-03-esp32-2432s028-dual-usb.md) &middot; [Install it](01-install.md) &middot; [Contents](../../README.md#the-guide) &middot; [Next &rarr;](02-games.md)

<!-- SPDX-License-Identifier: GPL-3.0-or-later -->
<!-- SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit -->

---

*Part of [Braino!](https://github.com/iamankushpandit/Gume) by [iamankushpandit](https://github.com/iamankushpandit). Copyright © 2026 iamankushpandit, licensed [GPL-3.0-or-later](https://github.com/iamankushpandit/Gume/blob/main/LICENSE) alongside the code — reuse of this document, in whole or in part, must keep this attribution and stay under the same licence. See [NOTICE.md](https://github.com/iamankushpandit/Gume/blob/main/NOTICE.md).*
