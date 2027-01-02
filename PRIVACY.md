# Braino privacy policy

**Last updated: 25 December 2026.**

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
- **A phone in the room talks to the console and to nothing else.** On a
  console that can show on a television, a phone on the same Wi-Fi network can
  be a buzzer in group games and, once it has typed the code on the screen,
  the console's remote. That stays between the phone and the console.

## Who decides

One profile on each console is the **administrator**, protected by a
four-digit PIN. Only the administrator can set up Wi-Fi, change settings,
switch Bluetooth on, choose which games each player sees, or erase the
device. Other players can play, but do not see the settings. A new console
asks for a PIN when it is first set up; until one is chosen it is `0000`, the
same as on every new console.

## What Braino stores, and where

All of this is kept on the device and nowhere else:

- **Players:** up to five names, and which one is playing. A Guest player
  stores nothing at all.
- **Progress, for each player:** scores, the level reached in each game, how
  well each item is known in games that track it, saved games, a thirty-day
  practice history, and which games that player sees.
- **How each player gets on, for the administrator:** for each game played, the
  last eight weeks: how many questions, how many right, how many of those were
  on harder levels, the level and the day it was last played, or how many games
  were finished and won. No question and no answer is kept. The administrator
  reads it in Progress, and it cannot be given to a player. It is only for the
  administrator, and it never leaves the console: not to phones, not over
  Bluetooth, not over the cable, and not into a log. It goes when the player is
  removed and when the console is reset.
- **Settings:** display, sound, sleep, time zone and similar choices; the
  Wi-Fi network name and password; and the administrator's PIN.
- **Names for other consoles,** if the administrator gives any. They are
  never sent.
- **A record of the console's own requests to the internet** in the last 31
  days, for the administrator to read in System Info: when, which service,
  and a short summary of the result, such as the time zone offset. It holds
  no IP address, no network name and no place.
- **For a game from a card** that the administrator has given to a player:
  which players have it, and a checksum of the game's file, so that a
  different file under the same name is not taken for it. The game's own
  scores and saves are on its card, not on the console.

On an ESP32 console these live in the console's own flash memory, and the
Wi-Fi password is stored there unencrypted. The README explains why and what
that means in practice:
[Where the Wi-Fi password is kept](docs/guide/06-02-where-the-wi-fi-password-is-kept.md#where-the-wi-fi-password-is-kept-and-what-that-is-worth).
On the Linux and Android builds they live in a data folder on that
device, with the Wi-Fi password and PIN sealed. Whatever is changed or erased
there is written over, but a memory card, like a tablet's own storage, moves
its data about by itself and may keep an old copy that Braino cannot reach.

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
network address, as every device does. An ESP32 board gives it the fixed name
`braino` as well; a console started from a card image gives it no name.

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

**Games from a card**, on a console that runs them (the ESP32 boards, the
RG40XX V, the Raspberry Pi, and Android tablets with a card slot or a USB
stick; not the Meta Portal+), are programs somebody
else wrote, and the console runs them shut in. A game from a card can draw,
read the controls, play sounds and keep files in its own folder on its own
card. It cannot reach the internet, another game's files, a player's name or
the console's settings. If Bluetooth and Nearby are both on, a game for two
consoles sends its moves on the same beacon as the built-in games, as a few
small numbers. The files it keeps are named with numbers, never a player's
name, and they stay on the card. A saved game between two consoles also
holds the other console's four-character ID and the number of their game, so
that the two find each other again; the game itself is never told the ID. On
an Android tablet they are in Braino's own folder on that card, because
Android lets an app write nowhere else on it: no other console reads them
there, and uninstalling Braino deletes them. Nobody but the administrator
sees a card's games until the administrator gives one to a player.

**Only over a USB cable:** a computer plugged into the console can ask what
it is and how it is set up. Player names and levels need the administrator's
PIN, and the Wi-Fi password is never given out.

**Only on the network the console has joined, and only on a console with an
HDMI socket** (a Raspberry Pi, the RG40XX V, or a PC or tablet that has
one): phones in the room. The console serves
one web page to the Wi-Fi network it is on. A phone on that network that
scans the picture code on the screen opens the page. It can then be a buzzer
in group games, and can become the console's remote once it has typed the
four-digit code the screen shows.

- **What the phone sends the console:** the buttons pressed, anything typed
  or drawn on the page, a finger's place on its touch pad, a pin put on a
  group game's map, the four-digit code, and the name a player types to join
  a group game.
- **Where it goes:** to the console, across the local network, and no
  further. In a group game, names, answers, drawings and map pins are held
  in memory only: a name until about a minute after its phone leaves the
  page (ten minutes after a phone that fell asleep or went out of range was
  last heard from), the rest until another round or game takes its place, and all of it
  gone when the console is switched off. What a paired phone types into one
  of the console's own screens -- a player's name, the Wi-Fi password -- is
  kept exactly as if it had been typed on the console. None of it is sent
  anywhere.
- **What the phone keeps:** in its browser, two random numbers from the
  console, so that a page opened again has the same seat and need not type
  the code again. The console forgets both when it is switched off.
- **What the page loads:** nothing from the internet. The whole page comes
  from the console.
- **Who can open it:** anyone on the same network, while the page is
  being served (the console answers private network addresses only) -- on the console's own network, anyone who reads its
  password off the television -- and play group games on it. To be the
  console's remote a phone must first type the four-digit code the
  television shows, on its phone card and in About; until then the console
  ignores that phone's buttons, typing and touch pad, and the one thing it
  can press is an answer to a quiz played in a group: one of four equal
  buttons in two rows while a game is on the screen, and nothing on any
  other screen. The code is made when
  the console starts, is kept in memory only and is never stored or written
  to a log; the administrator can make a new one from About, which every
  phone then has to type. After three wrong codes, or three wrong PINs typed
  on phones, no phone may try again for 30 seconds. A paired phone can press
  what a remote can press, so everything the administrator's PIN guards
  stays guarded.
- **When it is served:** a Raspberry Pi on a television serves it from
  start-up, because the phone is its remote. Every other console serves it
  only after the phone button or the Group games tile is pressed, and stops
  after ten minutes with no phone.
- **How long the code can be read off the television:** the phone card has
  the four-digit code on it and, where the console has made its own network,
  that network's password. It is up for twenty seconds when somebody asks for
  it, or when the network changes while a phone has the page open, and longer
  while its buttons are being used. On a Raspberry Pi that nothing has been
  pressed on yet, it is up from the start, and again when the network changes,
  until a phone has used it or something is pressed, and the console stays
  awake for it for up to half an hour. While group games are on the screen,
  the picture code in their corner holds that password too, and the screen
  their tile opens writes it out for as long as it is up. About shows the
  four-digit code for as long as its page on phones is open.
- **The network:** the one the console is already on. A console on a
  television that has no network to be on -- none saved, or the saved one
  out of reach for a minute and a half -- makes a Wi-Fi network of its own
  for the phones and gives it up once it is on Wi-Fi (on the RG40XX V nobody
  has yet seen this working). It is WPA2, with a
  name and a password drawn at random each time it starts; both are shown
  on the television and in its code, and written nowhere else -- not to the
  settings, not to a log. It reaches nothing: the console forwards nothing
  through it, and its DNS answers every name with the console's own
  address. A console without HDMI never makes one. When the administrator
  joins or forgets a network on the Wi-Fi screen and phones are on the one
  that goes, the console asks first and then tells the phones. A change from
  the serial console tells them and asks nobody; Reset device does neither.
  The phones are given the name of the network it is joining, never its
  password: whoever wants to play on needs to be on that network already or
  to be told its password by somebody in the room.

This adds no request to the internet: the console answers phones that ask
it, on the local network, and asks nothing itself. An ESP32 console has no
such page, and nor does a tablet or PC without an HDMI socket.

The console says this itself, in About: on a console that serves the page,
the radios page names the phones among the things its Wi-Fi is for, and the
next page, **Phones in the room**, says what the page is for, that nothing
leaves the network for it, that the code, which phone it is and the name
given to join a group game are never stored, and that what a phone types
into a screen is kept, with whether the page is up just now, how many phones have
it open, and the code.

**Never:** player names, profile names, answers, practice history, how a player
gets on, the Wi-Fi password or any location. Braino does not read a location on any device.

## Platform notes

- **PC build (Linux).** Wi-Fi is the computer's own. If you join a network
  from Braino on a computer that uses NetworkManager, that network and its
  password are also saved in the computer's own network settings.
- **Anbernic RG40XX V card.** The card holds Braino and the minimum of Linux
  under it. Nothing listens on the network except the page for phones
  described above, and that only after its button or the Group games tile is
  pressed.
- **Raspberry Pi card (Zero W, Zero 2 W).** The card holds Braino and the
  minimum of Linux under it. The one thing that listens on the network is
  the page for phones described above.
- **Android (experimental, not published).** The Wi-Fi network is added to
  Android's own Wi-Fi settings. While Braino's beacon is on, the tablet's
  Bluetooth name is changed to `Braino-` and its id, and put back afterwards.
  The app asks for Android's location permission when Nearby is switched on,
  because Android requires it, and location switched on, before an app may
  scan for Wi-Fi and Bluetooth. Braino looks whether location is on, so that
  it can say why it hears nobody; it does not read a location, and stores and
  sends nothing about it. The
  daily update check cannot complete on Android: the request fails before
  anything is sent. Android itself, and any Google
  services on the tablet, have their own privacy policies.

## Erasing all data

*Reset device* also takes the console off its Wi-Fi network, as *Forget* on
the Wi-Fi screen does. A PC and an Android tablet stay on theirs, because
that network is the system's.

- **ESP32 consoles and the Attaky Core:** as administrator, Settings, Device,
  *Reset device*, then *Tap to ERASE* and the admin PIN. Every player, score, setting and the
  Wi-Fi password are erased and the console restarts. *Forget* on its own
  leaves the password readable in the console's flash, to somebody with a
  cable and the right tools, until something else is stored there. For a
  complete wipe, reinstall from the website with *Erase device* ticked. An
  ordinary update keeps everything.
- **PC build:** *Reset device*, or delete the data folder
  (`~/.local/share/braino` by default). Remove any saved network from the
  computer's network settings too.
- **RG40XX V card:** *Reset device*, or write the card image again. Updating
  the card does not erase players.
- **Raspberry Pi card:** *Reset device*, or write the card image again.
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
site counts visits, which pages and tabs are opened, which links and buttons
are pressed, what is chosen in its lists, which parts are read, how long a
page is in use and what was being read when it was left, that something was
copied or printed, and whether an install on a board finished. It does not read
anything typed or copied, and it stores nothing in the
browser. Three services do the counting, so their figures can be compared.
GoatCounter's script loads from `gc.zgo.at` and reports to `goatcounter.com`.
Umami gets the same counts; its script loads from `cloud.umami.is` and reports
to `gateway.umami.is`. Cloudflare Web Analytics counts visits and how fast a
page loads; its script loads from `static.cloudflareinsights.com` and reports to
`cloudflareinsights.com`. Each of them receives the visitor's IP address, as
any web server does, and learns the country, the browser, the screen size and
the page the visitor came from; Umami also learns the browser's language, the
region and the city. GoatCounter and Umami turn the IP address and browser
details into a scrambled code on their own servers, to tell one visit from
another. Until 10 January 2027 Umami is also sent the message and the place in
the code when one of the website's own scripts fails, to find browsers the
installer does not work in. GoatCounter keeps the scrambled code for hours, and Umami changes it every month. It
is not stored in the browser, and none of them is told a name. These counters are on the website only; no Braino device
contains them. There are no
cookies, no ad trackers and no third-party fonts.
Installing Braino on a board happens inside your browser over a USB cable;
nothing about the board is sent anywhere.

## FERPA and COPPA

*This section is not legal advice. It describes what the software does.*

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

<!-- SPDX-License-Identifier: GPL-3.0-or-later -->
<!-- SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit -->

---

*Part of [Braino!](https://github.com/iamankushpandit/Gume) by [iamankushpandit](https://github.com/iamankushpandit). Copyright © 2026 iamankushpandit, licensed [GPL-3.0-or-later](https://github.com/iamankushpandit/Gume/blob/main/LICENSE) alongside the code — reuse of this document, in whole or in part, must keep this attribution and stay under the same licence. See [NOTICE.md](https://github.com/iamankushpandit/Gume/blob/main/NOTICE.md).*
