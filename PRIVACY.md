# Braino privacy policy

**Last updated: 3 December 2026.**

Braino is open-source firmware for handheld learning consoles. This policy
covers the Braino firmware on every device it runs on, and this project's
website. It is written from an audit of the code, which lists every flow with
the file and line that makes it: [docs/DATA-FLOWS.md](docs/DATA-FLOWS.md).
If this policy and the code ever disagree, that is a defect: please report
it (see [Contact](#contact)).

## The short version

- **No accounts.** Nobody signs up, signs in or gives an email address.
- **No telemetry, no analytics, no tracking, no advertising.** Braino does not
  record how anyone plays and send it anywhere. There are no ads and nothing
  to buy.
- **Player data stays on the device.** Names, scores, levels and settings are
  stored on the console itself. Braino has no servers, so there is nowhere
  for them to go.
- **Going online is optional.** With no Wi-Fi set up, Braino makes no internet
  requests at all. With Wi-Fi, it makes three kinds, listed below, and none of
  them carries anything about a player.
- **Bluetooth is off** until the administrator switches it on.

## Who decides

One profile on each console is the **administrator**, protected by a
four-digit PIN. Only the administrator can set up Wi-Fi, change settings,
switch Bluetooth on, choose which games each player sees, or erase the
device. Other players can play, and can read the settings, but cannot change
them. A new console asks for a PIN when it is first set up; until one is
chosen it is `0000`, the same as on every new console.

## What Braino stores, and where

All of this is kept on the device and nowhere else:

- **Players:** up to five names, and which one is playing. A Guest player
  stores nothing at all.
- **Progress, for each player:** scores, the level reached in each game, how
  well each item is known in games that track it, saved games, a thirty-day
  practice history, and which games that player sees.
- **Settings:** display, sound, sleep, time zone and similar choices; the
  Wi-Fi network name and password; and the administrator's PIN.
- **Names for other consoles,** if the administrator gives any. They are
  never sent.

On an ESP32 console these live in the console's own flash memory, and the
Wi-Fi password is stored there unencrypted. The README explains why and what
that means in practice:
[Where the Wi-Fi password is kept](README.md#where-the-wi-fi-password-is-kept-and-what-that-is-worth).
On the PC, handheld and Android builds they live in a data folder on that
device, with the Wi-Fi password and PIN sealed.

## What leaves the device

Each of these is listed with its evidence in
[docs/DATA-FLOWS.md](docs/DATA-FLOWS.md).

**Only if Wi-Fi is set up** (administrator only):

1. **The time.** The console asks a public time server (`pool.ntp.org`, or
   `time.google.com` or `time.cloudflare.com` if that fails) for the time. The
   request contains nothing but a request for the time. The administrator
   can turn this off.
2. **The time zone.** Until the administrator picks a time zone by hand, the
   console asks `ip-api.com` for the time zone offset each time it starts and
   connects, when Sync is pressed, and when the time zone is set back to
   automatic in the setup. That service sees the network's public
   IP address, which is how it guesses the zone. Picking a time zone, or
   turning the time off, stops it.
3. **Whether a newer version exists.** Once a day the console downloads one
   small file from this project's website on GitHub Pages saying what the
   newest version is. The request contains no version, no device id and no
   player information; GitHub sees the network's IP address. It stops when
   the time is turned off or Wi-Fi is not set up. It never installs anything.

Joining a network also tells that network's router the console's hardware
network address, as every device does, and the fixed name `braino`.

**Only if the administrator switches Bluetooth on:**

4. **The Bluetooth beacon.** The console broadcasts a short signal, about once
   a second, that other consoles nearby can hear: the name `Braino-` with
   four characters of its own id. It is a broadcast: anyone in range with a
   Bluetooth scanner can see it. No player name is ever in it. On an ESP32
   board the id comes from the board's Bluetooth hardware address.
5. **Nearby**, a second switch on top of Bluetooth, adds which game is open
   and the best score in it of whoever is playing, as a plain number with no
   name. It also lets consoles poke each other, invite each other to a game,
   and play board games together. A move is sent as a few small numbers (a
   game number, a move number, two squares); everyone in range can hear the
   moves, and only the two consoles playing act on them.

**Only over a USB cable:** a computer plugged into the console can ask what
it is and how it is set up. Player names and levels need the administrator's
PIN, and the Wi-Fi password is never given out.

**Never:** player names, profile names, answers, practice history, the Wi-Fi
password or any location. Braino does not read a location on any device.

## Platform notes

- **PC build (Linux).** Wi-Fi is the computer's own. If you join a network
  from Braino on a computer that uses NetworkManager, that network and its
  password are also saved in the computer's own network settings.
- **Anbernic RG40XX V card.** The card holds Braino and the minimum of Linux
  under it, and nothing listens on the network.
- **Android (experimental, not published).** The Wi-Fi network is added to
  Android's own Wi-Fi settings. While Braino's beacon is on, the tablet's
  Bluetooth name is changed to `Braino-` and its id, and put back afterwards.
  The app asks for Android's location permission because Android requires it
  to scan for Wi-Fi and Bluetooth; Braino does not read a location. The
  daily update check does not run on Android. Android itself, and any Google
  services on the tablet, have their own privacy policies.

## Erasing all data

- **ESP32 consoles and the Attaky Core:** as administrator, Settings, Device,
  *Reset device*, then *Tap to ERASE*. Every player, score, setting and the
  Wi-Fi password are erased and the console restarts. For a complete wipe,
  reinstall from the website with *Erase device* ticked. An ordinary update
  keeps everything.
- **PC build:** *Reset device*, or delete the data folder
  (`~/.local/share/braino` by default). Remove any saved network from the
  computer's network settings too.
- **RG40XX V card:** *Reset device*, or write the card image again. Updating
  the card does not erase players.
- **Android:** *Reset device*, or uninstall Braino, which removes all its
  data. Remove the Wi-Fi network from Android's Wi-Fi settings.

A crash record (which screen was open, how long the console had been on, how
much memory was free) survives *Reset device* on an ESP32 console. It holds
no player data and is never sent.

## This website

The website (`iamankushpandit.github.io/Gume`) is hosted on GitHub Pages,
which receives each visitor's IP address and browser details as any web host
does; see GitHub's privacy statement. The *Install* button's code is
loaded from the `unpkg.com` content network, at one fixed version. YouTube
videos load from `youtube-nocookie.com` only when a visitor clicks one. The
site counts visits, and clicks on its download and install links, with
GoatCounter, whose script loads from `gc.zgo.at` and reports to
`goatcounter.com`: no cookies, and nothing about who a visitor is. That
counter is on the website only; no Braino device contains it. There are no
cookies, no ad trackers and no third-party fonts.
Installing Braino on a board happens inside your browser over a USB cable;
nothing about the board is sent anywhere.

## FERPA and COPPA

*This section is not legal advice. It describes what the software does and
has not been reviewed by a lawyer. To be reviewed by the maintainer.*

Braino collects no personal information from players. It has no accounts, no
servers and no way to receive data from a console, so no player's name,
answers, scores or progress are ever disclosed to this project or to anyone
else. Player names are chosen by the administrator, can be any word, and stay
on the device.

- **FERPA.** Braino does not receive, store or disclose education records:
  everything a console holds stays on that console, under the control of
  whoever administers it. A school using Braino remains the only holder of
  anything recorded on its devices.
- **COPPA.** The project does not collect, use or disclose personal
  information from any user, online or otherwise. The network requests above
  carry no personal information; the time zone lookup and the update check
  reveal the network's public IP address to `ip-api.com` and GitHub
  respectively, as any internet request does.

Schools and administrators who want to avoid even those requests can run
Braino without Wi-Fi and without Bluetooth, which are both off until the
administrator turns them on.

## Changes to this policy

This policy is a file in the project's repository, so every change to it is
public and dated in the repository's history. A change to what the device
sends is a change to the product's own rules and is announced in the
[changelog](CHANGELOG.md).

## Contact

Questions, corrections and reports go through the project on GitHub:
[open an issue](https://github.com/iamankushpandit/Gume/issues) or
[start a discussion](https://github.com/iamankushpandit/Gume/discussions).

---

*Part of [Braino!](https://github.com/iamankushpandit/Gume) by [iamankushpandit](https://github.com/iamankushpandit). Copyright © 2026 iamankushpandit, licensed [GPL-3.0-or-later](https://github.com/iamankushpandit/Gume/blob/main/LICENSE) alongside the code — reuse of this document, in whole or in part, must keep this attribution and stay under the same licence. See [NOTICE.md](https://github.com/iamankushpandit/Gume/blob/main/NOTICE.md).*

<!-- SPDX-License-Identifier: GPL-3.0-or-later -->
<!-- SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit -->

---

*Part of [Braino!](https://github.com/iamankushpandit/Gume) by [iamankushpandit](https://github.com/iamankushpandit). Copyright © 2026 iamankushpandit, licensed [GPL-3.0-or-later](https://github.com/iamankushpandit/Gume/blob/main/LICENSE) alongside the code — reuse of this document, in whole or in part, must keep this attribution and stay under the same licence. See [NOTICE.md](https://github.com/iamankushpandit/Gume/blob/main/NOTICE.md).*
