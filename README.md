# Braino!

[![CI](https://github.com/iamankushpandit/Gume/actions/workflows/ci.yml/badge.svg)](https://github.com/iamankushpandit/Gume/actions/workflows/ci.yml)
[![Pages](https://github.com/iamankushpandit/Gume/actions/workflows/pages.yml/badge.svg)](https://github.com/iamankushpandit/Gume/actions/workflows/pages.yml)
[![Flash in browser](https://img.shields.io/badge/flash%20in%20browser-Web%20Serial-6f42c1)](https://iamankushpandit.github.io/Gume/)
[![Version](https://img.shields.io/badge/version-5.17.0--SNAPSHOT-9a6700)](CHANGELOG.md)
[![Games](https://img.shields.io/badge/games-56-2d7d9a)](docs/guide/02-01-what-each-game-is-and-what-it-builds.md#the-games)
[![Platforms](https://img.shields.io/badge/runs%20on-ESP32%20boards%20%7C%20Attaky%20Cyber%20Deck%20Plus%20%7C%20Anbernic%20RG40XX%20V%20%7C%20Raspberry%20Pi%20Zero-e25822)](#pick-your-device)
[![Framework](https://img.shields.io/badge/framework-Arduino%20%7C%20PlatformIO-orange)](https://platformio.org/)
[![C++17](https://img.shields.io/badge/C%2B%2B-17-00599c)](platformio.ini)
[![Flash](https://img.shields.io/badge/flash-98.1%25%20of%203.5%20MB%20app%20partition-yellow)](docs/guide/07-01-at-a-glance.md#build-and-flash)
[![No telemetry](https://img.shields.io/badge/telemetry-none-brightgreen)](docs/guide/06-01-what-the-two-radios-do.md#privacy)
[![License: GPL v3](https://img.shields.io/badge/license-GPLv3-blue)](LICENSE)

**A 56-game learning console for young players.** Hand it over and it boots into
learning games and nothing else. No accounts, no telemetry.

[![The Braino film: different devices, same console](docs/guide/images/play-film.jpg)](https://www.youtube.com/watch?v=wSSd0LfBNXs)

**Press the picture to watch the film.** Set it up: [on a Raspberry Pi Zero](https://www.youtube.com/watch?v=TH2CZlMC_JU) (a minute and a half) and [on the Anbernic RG40XX V](https://www.youtube.com/watch?v=1CQ-U838KlI) (one minute).

<p align="center">
  <img src="site/assets/devices-lineup5.jpg" width="100%" alt="Braino's four platforms, each on the home screen: an ESP32 board in a pink case, the Attaky Cyber Deck Plus, the Anbernic RG40XX V, and a television with a Raspberry Pi Zero; beside them a dashed outline: more to come">
</p>
<p align="center">
  <img src="site/assets/in-hand-flags.jpg" width="360" alt="A Braino console in a pink printed case on a table, showing the home screen">
</p>

**See it running.**

| [![A one-minute Short of Braino on a board](docs/guide/images/play-uudDh8QGjKI.jpg)](https://www.youtube.com/shorts/uudDh8QGjKI) | [![The six-minute walkthrough](docs/guide/images/play-bESbkhq6tcc.jpg)](https://www.youtube.com/watch?v=bESbkhq6tcc) | [![Hacktuber's showcase](docs/guide/images/play-xvjQwQaIYu8.jpg)](https://www.youtube.com/watch?v=xvjQwQaIYu8&t=14) |
|---|---|---|
| One minute on a board | The six-minute walkthrough | [Hacktuber](https://www.youtube.com/@Hacktuber)'s showcase |

**Discussion is open on Reddit:** [r/vibeesp32](https://www.reddit.com/r/vibeesp32/) —
questions, ideas and feedback, in public, where the next person finds them.

## Pick your device

| Device | What it is | How to get Braino on it |
|---|---|---|
| **ESP32 touchscreen boards** | The Cheap Yellow Display family and its relatives, 2.8 to 4 inch, resistive or capacitive touch | [Install from the browser](https://iamankushpandit.github.io/Gume/), no toolchain. See [Which board do you have?](docs/guide/01-01-install-it-without-a-toolchain.md#which-board-do-you-have) |
| **Attaky Cyber Deck Plus** | Attaky's handheld deck on the ESP32-S3 Attaky Core, with a keyboard and a gamepad | [Attaky's firmware store](https://fwstore.attaky.com/en/), or the [browser installer](https://iamankushpandit.github.io/Gume/) from 5.16.0. See [the Attaky Core](docs/boards/Attaky-Core.md) |
| **Anbernic RG40XX V** | A handheld games console; Braino replaces its whole system | A card image that boots straight into Braino, from [the releases page](https://github.com/iamankushpandit/Gume/releases). See [the RG40XX V card](host/rg40xxv/README.md) |
| **Raspberry Pi Zero** | A Zero W, Zero WH or Zero 2 W on a television, with phones in the room as remotes and as buzzers in group games; Braino is the whole card | A card image per board, from [the releases page](https://github.com/iamankushpandit/Gume/releases), and an update that keeps the players. Set up with a TV remote over HDMI-CEC, a USB keyboard, a USB gamepad or a phone. There is a 32-bit image for the Zero W and WH and a 64-bit one for the Zero 2 W. See [A Raspberry Pi Zero, on a television](docs/guide/01-04-a-raspberry-pi-zero.md#a-raspberry-pi-zero-on-a-television) |

Braino also runs on two Android devices, the Meta Portal+ and the Samsung
Galaxy Tab A, as an
[experimental build](https://iamankushpandit.github.io/Gume/android.html)
that is not offered for download.

## The guide

Everything else, in chapters.

| | Chapter | What is in it |
|---|---|---|
| 1 | [Install it](docs/guide/01-install.md) | Every board, the Raspberry Pi card, and which one you have |
| 2 | [The games](docs/guide/02-games.md) | All the games: what each one is, what it builds, and its pictures |
| 3 | [How it plays](docs/guide/03-how-it-plays.md) | Levels and practice, phones as remotes, group games, games from a card, players, sound |
| 4 | [The screens](docs/guide/04-screens.md) | The home screen, Settings, languages, the administrator, Nearby, screen savers, battery |
| 5 | [For educators](docs/guide/05-educators.md) | Using it with a group of players |
| 6 | [Privacy](docs/guide/06-privacy.md) | Exactly what leaves the device, and how to check it yourself |
| 7 | [Build it yourself](docs/guide/07-build.md) | PlatformIO, the Linux build, the diagnostics and the serial console |
| 8 | [Checks and releases](docs/guide/08-releases.md) | How a change is tested and how a release is made |
| 9 | [The code](docs/guide/09-code.md) | Every file and what it is for |
| 10 | [Help wanted](docs/guide/10-help-wanted.md) | Board ports, cases, ideas, and a game of your own |
| 11 | [New in 5.16](docs/guide/11-whats-new.md) | The long version of the list |
| 12 | [Credits and licensing](docs/guide/12-credits.md) | Whose work is in here, and the terms |

## New in 5.16

Braino! on a television with phones as its remotes, new games, games
from a card, five languages and the Attaky Cyber Deck Plus. More in
[New in 5.16](docs/guide/11-whats-new.md) and the [CHANGELOG](CHANGELOG.md).

## Private by design

No accounts, no analytics, no telemetry. Wi-Fi is optional: it fetches the
time, asks `ip-api.com` once per start for the time zone until you pick one,
and checks for a newer version without saying anything about the device.
Bluetooth is off until you turn it on. [Every byte of it](docs/guide/06-privacy.md).

## Version

Current release: **5.17.0-SNAPSHOT**. See
[CHANGELOG.md](CHANGELOG.md) for what has changed since.

## Join in

Star the repository if you like it, and tell us how it went in the
[discussions](https://github.com/iamankushpandit/Gume/discussions). A photo or a
video of it running is always welcome. [Help wanted](docs/guide/10-help-wanted.md)
lists the rest.

Contribution workflow lives in [CONTRIBUTING.md](CONTRIBUTING.md), alongside
a [code of conduct](CODE_OF_CONDUCT.md), a
[security policy](SECURITY.md) and [NOTICE.md](NOTICE.md) on copyright, on
how the project is built, and the one thing a fork is asked to do. What the
firmware does *not* do yet is written down too, as
[open issues](https://github.com/iamankushpandit/Gume/issues).

**Featured in.** Where Braino has been written about, filmed and listed is
kept on the site's [Featured page](https://iamankushpandit.github.io/Gume/featured.html),
each piece with the date it was published, a screenshot taken on a stated
date, that screenshot's SHA-256 and an archived copy, so the record outlives
the page. The data is [`site/featured.json`](site/featured.json).

## Licence

[GPL-3.0-or-later](LICENSE). Whose work is in here, and the terms:
[Credits and licensing](docs/guide/12-credits.md) and [NOTICE.md](NOTICE.md).

<!-- SPDX-License-Identifier: GPL-3.0-or-later -->
<!-- SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit -->

---

*Part of [Braino!](https://github.com/iamankushpandit/Gume) by [iamankushpandit](https://github.com/iamankushpandit). Copyright © 2026 iamankushpandit, licensed [GPL-3.0-or-later](https://github.com/iamankushpandit/Gume/blob/main/LICENSE) alongside the code — reuse of this document, in whole or in part, must keep this attribution and stay under the same licence. See [NOTICE.md](https://github.com/iamankushpandit/Gume/blob/main/NOTICE.md).*
