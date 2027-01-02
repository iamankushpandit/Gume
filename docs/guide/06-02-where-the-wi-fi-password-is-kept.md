# Privacy, page 2 of 5

[&larr; Back](06-01-what-the-two-radios-do.md) &middot; [Privacy](06-privacy.md) &middot; [Contents](../../README.md#the-guide) &middot; [Next &rarr;](06-03-android.md)

<!-- page -->

### Where the Wi-Fi password is kept, and what that is worth

In the ESP32's own flash, **in plain text**. It is stored once -- the Wi-Fi
stack's habit of keeping a second copy of its own is switched off, and `Forget`
removes the one that releases up to 5.10.0 let it keep -- and nothing ever
sends it anywhere: not over the radio, not over the cable, not to the screen.

`Forget` and *Reset device* also take the console off the network there and
then. What `Forget` removes can still be read out of the flash, over a cable
and with the right tools, until something else is stored in its place; *Reset
device* erases all of that flash. So reset a console before you give it away.

It is not encrypted, and saying it plainly is better than implying otherwise.
Encrypting it would need a key, and a key stored in the same flash protects
nothing at all: this firmware is open source and published as a binary anyone
can download, so a key inside it is a key everybody has. Real protection here
means the ESP32's own flash encryption, whose key lives in one-time fuses the
CPU can use and software cannot read -- the same shape of answer a phone gives,
where the file is encrypted with a key held in hardware rather than by the app
that wrote it. That is not switched on: it is burned into each chip
individually, cannot be undone, and would stop the web installer from being
able to flash that board again.

So: someone who picks the device up, opens the case and attaches a USB cable
can read the network password out of it, the same as they could from most
hobbyist hardware and from a router's own flash. Someone across the network
cannot. If that trade is wrong for where you keep yours, the honest fix is
flash encryption rather than a scrambled string, and it is worth opening an
issue about.

### The USB cable

A computer connected by USB can ask the device what it is (board, firmware
version, an id the firmware generated) and what its settings are (as counts
and on/off flags), and gets nothing about a player. With the admin PIN, the
same one the device asks for on screen, it can also change settings, list the
players' names, and read or set the level of the player in use. It never
answers with a score, the Wi-Fi network's name or its password, PIN or no
PIN. Nothing about this involves a radio.

### The card images (the RG40XX V and the Raspberry Pi)

Each card holds Braino and the Linux under it, and nothing else: no other
program on it uses the network, and there is no login or remote access of any
kind. Only Braino starts Wi-Fi: to join the network chosen on its Wi-Fi
screen, or, on a television with no network to be on, to make its own for the
phones, which reaches nothing beyond the console. The one thing that answers a
connection is the phones' page described above.

On a network it makes the same three requests a board makes over Wi-Fi -- the
clock sync, the time-zone lookup at each start until a zone is picked, and
the daily update check -- from the same code, and sends nothing in them that
a board would not. Its Bluetooth beacon is a board's opt-in beacon, built by
the same code and off until it is switched on in Settings; it advertises from
a random address the device made up, never the chip's own. The card has no
IPv6 at all, because a Linux system's default IPv6 address is built from the
Wi-Fi chip's hardware address, and when it asks the router for an address it
sends no name, no client identifier and no software version. The router and
other devices on the same network still see the Wi-Fi chip's hardware
address, as they do for a board and for every other Wi-Fi device; it does not
leave that network.

Profiles and scores are kept on the microSD card, which any laptop can read,
so the Wi-Fi network's name and password and the admin PIN are **encrypted**
before they are written to it. The key is derived from the console's own
processor serial, read each time Braino starts and never written down, so the
card read on a computer, or moved to another console, shows only scrambled
bytes. What this does not stop is someone with the whole console who knows
where to look: the code is open, so they can derive the same key -- about the
same effort as reading a board's flash. If the processor serial cannot be
read, the console does not fall back to writing the password readably; it
asks for it again after a restart. The part of Linux that holds the network
has the password in memory only, and `Forget` and *Reset device* clear it
there too, so the console leaves the network at once. What they erase is also
written over on the card, as every setting and score is when it changes; what
a memory card keeps for itself as it moves data about, no program can reach.

### The update check

Once a day, a console with Wi-Fi configured downloads one small file listing the
current firmware version of every supported board, compares it with its own
version, and — if there is something newer — says so in a notice and on
*About -> Updates*. **Braino never updates itself.** Nothing is downloaded,
nothing is installed, and no firmware image is fetched; a person decides, and
does it from the web installer.

The request **says nothing about your device**. It carries no version, no board
model, no profile and no query string, so it is byte-identical to the request
every other Braino makes — which is exactly why the file lists all boards rather
than being fetched per board. What it unavoidably reveals is the same thing any
web request reveals: an IP address, and that something asked.

While a [game from a card](03-04-games-from-a-card.md#games-from-a-card) is open the check waits,
and it runs once the game is closed.

Three honest notes. The check has no switch of its own: it stops when the time
is turned off or Wi-Fi is not set up. On an ESP32 board it needs about 60 KB
of free memory; with less it is not made, *System Info → Traffic* lists it as
*not sent*, and the console tries again half an hour later. And the address
shown to you is compiled into the firmware, never taken from the downloaded
file, so a tampered response can at worst display a wrong version number; it
cannot point you somewhere else.

<!-- /page -->

---

[&larr; Back](06-01-what-the-two-radios-do.md) &middot; [Privacy](06-privacy.md) &middot; [Contents](../../README.md#the-guide) &middot; [Next &rarr;](06-03-android.md)

<!-- SPDX-License-Identifier: GPL-3.0-or-later -->
<!-- SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit -->

---

*Part of [Braino!](https://github.com/iamankushpandit/Gume) by [iamankushpandit](https://github.com/iamankushpandit). Copyright © 2026 iamankushpandit, licensed [GPL-3.0-or-later](https://github.com/iamankushpandit/Gume/blob/main/LICENSE) alongside the code — reuse of this document, in whole or in part, must keep this attribution and stay under the same licence. See [NOTICE.md](https://github.com/iamankushpandit/Gume/blob/main/NOTICE.md).*
