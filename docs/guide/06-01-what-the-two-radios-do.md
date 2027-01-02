# Privacy, page 1 of 5

[&larr; Back](06-privacy.md) &middot; [Privacy](06-privacy.md) &middot; [Contents](../../README.md#the-guide) &middot; [Next &rarr;](06-02-where-the-wi-fi-password-is-kept.md)

<!-- page -->

## What the two radios do

Everything is baked into the firmware: **no SD card needed, no accounts, no
telemetry, no data collection.** A card is only for [games somebody else
made](03-04-games-from-a-card.md#games-from-a-card). Two radios exist and both are narrow by design:

- **Wi-Fi** makes three requests, and none is about the player: the time
  from an NTP server, a public-IP lookup to guess the time zone at each start
  until a zone is picked, and a
  daily check for a newer Braino that says nothing about the device. See
  [The update check](06-02-where-the-wi-fi-password-is-kept.md#the-update-check).
- **Bluetooth LE** is **off by default**. Turned on, it broadcasts a device
  name (`Braino-<id>`) and a hardware id. Turn on **Nearby** as well and it also
  broadcasts which game is open and the best score for it — anonymously, with no
  name or profile attached. The device shows you the exact bytes it is
  transmitting either way. See [Privacy](#privacy).

## Privacy

No accounts, analytics, telemetry, or personal-data collection. The optional
Wi-Fi and Bluetooth LE features make only the limited exchanges described
below, and each one is listed. Scores, mastery data and the eight-week record
behind [Progress](04-09-scores.md#scores-profiles-about-and-system-info), which only the
administrator can open, live in the console's own storage and never leave it.

Wi-Fi connects only to reach an NTP server, to ask `ip-api.com`
to guess the time zone at each start-up until one is picked (the picker overrides it), and to make
the daily [update check](06-02-where-the-wi-fi-password-is-kept.md#the-update-check), which says nothing about the
device. You can skip Wi-Fi entirely. After the first clock set, automatic NTP resync is configurable
from 1 to 24 hours and defaults to 6 hours.

The battery diagnostic (*System Info -> Batt*) is held in memory and starts over
at every restart. It stores nothing in flash and adds nothing to what leaves the
device; its log lines go to the serial cable, or on a handheld to the log file
on its own card.

Group games, on a console with an HDMI socket (a Raspberry Pi Zero, the
RG40XX V, or a PC or tablet that has one, never an ESP32 board) -- Pin drop,
Draw and guess, Bluff quiz, Spelling bee, Number race, Which is more?, Name one
and Quiz time, played on the television with phones as the controllers --
answer phones in the room and add no request: the phones open a
page Braino serves, which turns away any connection from outside a private
network, a name given to join one is kept in memory only and gone about a
minute after its phone leaves the page, or ten minutes after a phone that fell
asleep or went out of range was last heard from, and
nothing leaves the room. It is not a fifth outbound flow, because
Braino makes no request for it. The page listens only once somebody presses
the phone button or the Group games tile, and stops again after ten minutes with no phone;
a television device with no other controls is the exception, and listens
from start-up so a phone can be its remote. Being on the same network is not
enough to drive the console: a phone becomes the remote only after typing the
four-digit code the television shows, and until then the one thing it can
press is an answer to a quiz played in a group: one of four equal buttons in
two rows while a game is on the screen, and nothing on any other screen. The
code is drawn afresh at each start, held in memory only and never stored or
logged; the
administrator can draw a new one from About, and three wrong codes, or three
wrong PINs typed on phones, make every phone wait 30 seconds. Such a console,
with no Wi-Fi network to be on, makes one of its own for the phones: WPA2,
its name and password drawn afresh at each start and shown only on the
television -- never logged or stored, and handed to the system's access point
on a pipe rather than in a command line -- and it forwards nothing, its DNS
answering every name with the console's own address; it stops once the console
is on Wi-Fi. On such a console About's radio page says the Wi-Fi is for the clock
and the phones, and its **Phones in the room** page says the rest, reading
whether the page is up, whether it is on the console's own network, and the
code from the console.

Games from a card, on the builds that run them (the ESP32 boards, the
RG40XX V's and the Raspberry Pi's card images, and Android tablets with a
card slot; never the Meta Portal+), are
programs somebody else wrote, so they are run shut in. A game can draw, read
the controls, play the console's sounds and keep files in its own folder on
its card, and that is all: it has no way to ask the internet for anything, to
read another game's folder, a player's name, the Wi-Fi settings or anything
in the console's storage, to write to the console's storage -- nothing it
does is kept there, not even a log -- or to draw outside its own part of
the screen. With Bluetooth and Nearby both on, a game for two
consoles sends its moves the way the built-in ones do -- a game number and a
few small numbers, on the same beacon -- and nothing else. Its files are
named by the console's generated id and a number the console drew for the
player, never a name, and they leave with the card (on an Android tablet,
in Braino's own folder on that card, which Android deletes if Braino is
uninstalled). Only the administrator
is shown a card's games until the administrator gives one to a player, and
while anybody else plays a game nobody was given is not even read. What is
given is that file: if it changes on the card, no player has it until the
administrator gives it again.

**The console keeps a record of what it asked the internet, and shows it to
you.** *System Info -> Traffic* lists every NTP time query, time-zone lookup
and update check from the last 31 days: when, which server, the status and
size of the answer, and a short summary of it -- the offset ip-api.com gave,
the version the update check found. It is kept in the console's own storage
(about 2 KB), the oldest dropped first after 31 days or past 128 entries, and
it is never sent anywhere: it adds nothing to what leaves the device. It
keeps summaries, not replies, and nothing that identifies your network or
you -- no IP address, no network name, no place. The time-zone lookup asks
ip-api.com for the offset alone, so no address or place comes back to keep.
The Bluetooth beacon is not a request and is not listed; see below. Only an
administrator can open System Info, and a factory reset clears the record.

On your own network every ESP32 board gives the router the same name,
`braino`, so the router's list of connected devices says what it is and not
which one. A console started from a card image gives the router no name.
The router also sees the console's Wi-Fi hardware address, as it does for
anything that joins it.

<!-- /page -->

---

[&larr; Back](06-privacy.md) &middot; [Privacy](06-privacy.md) &middot; [Contents](../../README.md#the-guide) &middot; [Next &rarr;](06-02-where-the-wi-fi-password-is-kept.md)

<!-- SPDX-License-Identifier: GPL-3.0-or-later -->
<!-- SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit -->

---

*Part of [Braino!](https://github.com/iamankushpandit/Gume) by [iamankushpandit](https://github.com/iamankushpandit). Copyright © 2026 iamankushpandit, licensed [GPL-3.0-or-later](https://github.com/iamankushpandit/Gume/blob/main/LICENSE) alongside the code — reuse of this document, in whole or in part, must keep this attribution and stay under the same licence. See [NOTICE.md](https://github.com/iamankushpandit/Gume/blob/main/NOTICE.md).*
