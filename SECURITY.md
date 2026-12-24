# Security Policy

Braino! runs on hardware that young players hold, so a few of the things below are
stated more bluntly than a firmware project usually bothers with.

## Reporting a vulnerability

**Please do not open a public issue for a security problem.** Use either:

1. **GitHub private vulnerability reporting** — the *Report a vulnerability*
   button under this repository's **Security** tab. This is the preferred
   route: it keeps the report private until there is a fix, and it keeps the
   whole exchange attached to the repository.
2. **Email** — esp32.gume@proton.me. Use this if you would rather not have
   a GitHub account involved.

A useful report says what you did, what happened, and what you expected. If it
is board-specific, say which board and which firmware build — the `[boot]`
lines on the serial console name the branch, commit and build time, and pasting
them saves a round trip. Proof-of-concept code is welcome and never required.

This is a single-maintainer hobby project, so set your expectations
accordingly: you should get an acknowledgement within about a week. There is no
bounty, and there is no embargo clock being run against you — if a fix takes a
while, that is capacity, not stalling. You are welcome to disclose publicly
once a fix ships or after 90 days, whichever comes first.

## Supported versions

Only the latest release on `main` is supported. Braino! has no update
mechanism of its own: fixes reach a board when somebody reflashes it, from
[the web installer](https://iamankushpandit.github.io/Gume/) or a toolchain,
and a card console when its card is updated or written again.
There is no way to push a fix to a console in the field, which is worth knowing
before you weigh how serious something is.

## What is in scope

- Anything that lets a remote party reach the device. The attack surface is
  small and enumerated: Wi-Fi association, an NTP exchange, the `ip-api.com`
  HTTP request, the daily update-availability check, the BLE advertisement,
  and, with Nearby on, the scan that reads other consoles' advertisements.
  On a Linux or Android console with an HDMI socket, also the page for
  phones: HTTP and a WebSocket on the local network
  ([host/src/HostPhoneServer.cpp](host/src/HostPhoneServer.cpp)). Anyone on
  that network may open it and play group games; its remote keys, typing,
  touch pad and PIN pad are taken only from a phone that has typed the
  four-digit pairing code the television shows
  ([host/src/PhonePairing.h](host/src/PhonePairing.h)). An answer to a quiz
  played in a group needs no code: it presses one of four equal buttons in
  two rows while a game is on the screen, and nothing on any other screen
  ([host/src/PhoneGuard.h](host/src/PhoneGuard.h)). The code is drawn at
  each start and on the administrator's **New code**, kept in RAM, and never
  stored or logged, and no console can be given a fixed one (the variable
  the walk uses, `BRAINO_PHONE_CODE`, is read only in a test build, which no
  image is, like every variable that drives the program or logs what is on
  its screen: [host/src/HostTestEnv.h](host/src/HostTestEnv.h)). Where a phone may be all there is
  to press with, the code, and
  the password of the console's own network where it has made one, are on the
  television from the start, and again when that network changes, until a
  phone has used them or something is pressed; the console stays awake for
  that for up to half an hour. Whoever can see the television can read them.
  A paired phone is given 64 bits from the system's random source to
  reconnect with, forgotten when the code changes. Wrong codes are
  counted for every phone together: three, then 30 seconds in which none is
  judged, so a guesser gets at most 360 tries an hour at 10,000 codes --
  even odds of finding it in about 14 hours of guessing, which the
  television showing the join card and About makes noticeable. Three wrong
  admin PINs typed on phones stop every phone's PIN, and the serial
  console's `unlock`, for 30 seconds
  ([src/engine/PinTries.h](src/engine/PinTries.h)); each press is judged as
  it reaches the screen, so nothing sent before the wait is taken in it. A
  room playing on its phones keeps the screen on and does not keep an
  administrator's session open: that ends when nobody has been at the
  console's own controls, or used a phone that typed the code, for the idle
  time ([src/engine/IdleClock.h](src/engine/IdleClock.h)). A television
  console with no network to join also makes a Wi-Fi access point for the
  phones, with DHCP and a DNS that answers every name with the console: WPA2,
  its name and password drawn at each start and shown on the television, and
  nothing forwarded through it
  ([host/src/HostHotspot.cpp](host/src/HostHotspot.cpp)). A way to drive the
  remote without the code, to press anything outside a game or hold an
  administrator's session open from a phone without it, to try PINs from
  phones faster than that, or to read the code off the network or a log, is
  in scope. See
  [docs/BLE_BEACON_SPEC.md](docs/BLE_BEACON_SPEC.md),
  [include/UpdateChannel.h](include/UpdateChannel.h) and
  [docs/DATA-FLOWS.md](docs/DATA-FLOWS.md).
- Anything that causes the device to transmit data it is not supposed to. The
  complete list of what leaves the device is in
  [CONTRIBUTING.md](CONTRIBUTING.md#no-data-collection), and a way to make the
  firmware exceed that list is a security bug in this project even when it is
  harmless by ordinary standards. That list is the product's central promise.
- Memory-safety bugs reachable from any of the above, or from data on an SD
  card.
- A game from a card doing anything outside the host functions the console
  gives it, or outliving its memory and time limits
  ([src/wasm/](src/wasm/)).
- Anything that extracts stored Wi-Fi credentials, profile names or scores off
  the device by a route other than physically holding it.

## What is not in scope

Stated plainly, because two of these look like vulnerabilities and are not:

- **The admin PIN is a parental control, not a security boundary.** It is four
  digits, on an ESP32 board it is stored in plaintext NVS, and anyone with the board and a USB
  cable can read or erase it. It exists to stop a young player unhiding a
  game, and it is documented that way in the README. A PIN bypass is a bug
  report, not a security report.
- **The lock screen is an accidental-touch guard**, not access control. It is
  deliberately disjoint from the PIN and grants nothing.
- **Physical access is total access.** Anyone holding the board can reflash it,
  dump NVS, or read the serial console. There is no secure boot and no flash
  encryption, and enabling them is out of scope for a device with no secrets
  worth that complexity.
- Anything that requires modifying the firmware first.
- Denial of service by holding the device, jamming its radios, or unplugging
  it.

## Hardening that already exists, so you know what you are looking at

- **No dynamic allocation.** There is no `new`, `delete`, `malloc` or `free` in
  the firmware; a check (`tools/check_frame_rules.py`) fails the build if one
  appears. Every screen is a static instance. The one exception is the
  card-game runtime (`src/wasm/`, wasm3), which takes heap memory while a
  game from a card is loaded and gives it back when the game ends.
- **A watchdog** reboots the device if the loop stalls past 12 seconds.
- **The BLE advertisement has exactly one encoder and one decoder**, and the
  device shows the raw bytes it is transmitting on its own System Info screen.
- **Network names never reach the serial console.** The saved SSID is
  deliberately absent from every `Serial` write in the product firmware,
  because a serial log is the artifact of this device most likely to be pasted
  into a public bug report.
- **Nothing a network sends is trusted, and each reply is bounded twice.** The
  timezone lookup is plain HTTP and the update check does not verify its
  server's certificate, both on purpose, so whoever runs the network can write
  either answer. What an answer can *say* is bounded where it is parsed: an
  offset in seconds within the range the world's timezones span, or a release
  version in digits, which is all the update notice will draw. What it can
  *cost* is bounded where it is read: a fixed buffer and one deadline for the
  body. A time is taken only from the NTP server that was asked.

## Known limits

- **A network can still hold the console still for a while.** The two HTTP
  requests run on the main loop behind a watchdog pause, and the HTTP
  library reads the status line and headers with a timeout between bytes but
  none overall. Whoever runs the network a console has joined can therefore
  freeze it for as long as they keep a reply trickling. It needs the network,
  not the console, and it ends when they stop; closing it means moving those
  requests off the main loop.
- **The website runs two third-party scripts.** The installer's,
  esp-web-tools from the unpkg CDN, is pinned to an exact version but not to
  a hash, and its own dependencies are resolved by the CDN. The visit
  counter's, GoatCounter's `count.js` from `gc.zgo.at`, is on every page and
  pinned to nothing.

<!-- SPDX-License-Identifier: GPL-3.0-or-later -->
<!-- SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit -->

---

*Part of [Braino!](https://github.com/iamankushpandit/Gume) by [iamankushpandit](https://github.com/iamankushpandit). Copyright © 2026 iamankushpandit, licensed [GPL-3.0-or-later](https://github.com/iamankushpandit/Gume/blob/main/LICENSE) alongside the code — reuse of this document, in whole or in part, must keep this attribution and stay under the same licence. See [NOTICE.md](https://github.com/iamankushpandit/Gume/blob/main/NOTICE.md).*
