# Data flows: what leaves a Braino device, with evidence

This is the audit the [privacy policy](../PRIVACY.md) rests on. It lists every
way data leaves a Braino device or the project's website, read from the code
on the `dev` branch on 3 December 2026. Each row points at the file and line
that does it. Where a fact depends on a library whose source is not in this
repository, the row says **inferred** and why.

Things that are going into the next release but are not on `dev` yet are
marked *next release*. They are named by file rather than linked, because
the files are not in this tree yet.

The project's own rule is that exactly four kinds of request may leave the
device: an NTP time query, an `ip-api.com` time zone lookup, the opt-in
Bluetooth beacon, and a daily update check. See "No data collection" in
[CLAUDE.md](../CLAUDE.md#no-data-collection-the-rule-that-outranks-the-feature)
and the checker [tools/check_privacy.py](../tools/check_privacy.py). This
audit found no fifth.

## The flows

"Admin" means the administrator: the one profile that has the PIN. Wi-Fi,
Settings and System Info are administrator-only apps
([src/engine/AppRegistry.cpp:158-166](../src/engine/AppRegistry.cpp)). The
serial console's changes also need the PIN
([src/engine/AppRuntimeConsole.cpp:85-99](../src/engine/AppRuntimeConsole.cpp)).

| # | Flow | What is sent, to whom | When | Default | Who controls it | Player data? | Evidence |
|---|---|---|---|---|---|---|---|
| 1 | NTP time query | A 48-byte NTP request, nothing else in it, over UDP port 123 to `pool.ntp.org`, falling back to `time.google.com` and `time.cloudflare.com`. Each name is looked up first through the router's DNS server | At start-up and on wake once a Wi-Fi network is saved; when a network is joined; on the Wi-Fi screen's Sync; retried every 5 minutes after a failure; then on the clock's own resync schedule | On, but only once Wi-Fi has been set up | Admin: the Wi-Fi screen's Time switch, or `set ntp off` on the serial console | None | [src/hal/BoardNetwork.cpp:22](../src/hal/BoardNetwork.cpp), `:395-412`, `:513`, `:531-542`, `:636-641`; [src/games/WifiApp.cpp:146-154](../src/games/WifiApp.cpp) |
| 2 | Time zone lookup | Plain HTTP `GET http://ip-api.com/line/?fields=offset` to `ip-api.com`. The service sees the network's public IP address and answers with an offset in seconds. **Inferred:** the ESP32 HTTP library sends its default `User-Agent: ESP32HTTPClient` (no code sets one); the PC, handheld and Android builds send none | Once per start-up, on the first connection, again on each manual Sync, and when the administrator sets the zone back to Automatic in the setup, for as long as no time zone has been picked by hand | On, while NTP is on and no zone is picked | Admin: pick a time zone on the Wi-Fi screen (or `set timezone`), or turn NTP off | None besides the IP address | [src/hal/Board.h:660-662](../src/hal/Board.h) (the "once" flag is in memory only), [src/hal/BoardNetwork.cpp:313](../src/hal/BoardNetwork.cpp), asked for at `:284`, `:440`, `:660` and `:692`; [host/src/HostNet.cpp:260-295](../host/src/HostNet.cpp) |
| 3 | Update check | HTTPS `GET https://iamankushpandit.github.io/Gume/firmware/latest.txt` to GitHub Pages. No query string, version or board id. GitHub sees the IP address. **Inferred:** the same default User-Agent on the ESP32 boards. The certificate is not checked, so the answer is accepted only if it is a version number and is only ever shown as one | At most once a day, 30 minutes after a failure, once the clock is set and Wi-Fi is connected | On, once Wi-Fi is set up | No switch of its own. It stops if Wi-Fi is not set up, and in practice if the admin turns NTP off, because it waits for a set clock | None | [include/UpdateChannel.h:78-79](../include/UpdateChannel.h); [src/hal/BoardUpdate.cpp:383-404](../src/hal/BoardUpdate.cpp) |
| 4 | Joining Wi-Fi (local network only) | To the router: the console's Wi-Fi hardware address, as any device sends, and the fixed DHCP host name `braino`. Scans are active: they send probe requests with the hardware address | When the admin joins a network or taps Scan, and at start-up with a saved network. The station is stopped after 5 minutes of the screen being asleep | Off until the admin sets Wi-Fi up | Admin (Wi-Fi is an admin-only app); `wifi clear` on the console | None | [src/hal/Board.h:561](../src/hal/Board.h), [src/hal/BoardNetwork.cpp:238-240](../src/hal/BoardNetwork.cpp), `:719-754`; [src/games/WifiConnect.cpp:120](../src/games/WifiConnect.cpp) |
| 5 | Bluetooth beacon | A non-connectable Bluetooth LE advertisement, once a second, to anyone in radio range (a broadcast, not a connection to anyone). It carries the name `Braino-XXXX` and a small manufacturer block: a format version, two id bytes and flags. On an ESP32 board the two id bytes are the last two bytes of the Bluetooth hardware address. **Inferred:** an ESP32 board also advertises from its permanent public Bluetooth address, because no code chooses another and that is the library's default; the PC and handheld builds use a random address, and Android its rotating private one | Continuously while on, including while the screen sleeps | **Off** | Admin: Settings, Device, Beacon; or `set beacon` | None | [src/hal/BleBeaconPayload.cpp:62-70](../src/hal/BleBeaconPayload.cpp); [src/hal/BleBeacon.cpp:53-68](../src/hal/BleBeacon.cpp); [src/hal/BoardFeedback.cpp:80-82](../src/hal/BoardFeedback.cpp); [src/games/SettingsApp.cpp:358-365](../src/games/SettingsApp.cpp); [host/src/HostNimBLE.cpp:200-201](../host/src/HostNimBLE.cpp) |
| 5a | Nearby (inside the beacon) | Adds which game is open and **the playing player's best score in it**: a number, with no name or profile attached | While Nearby is on | **Off**; needs the beacon on as well | Admin: Settings, Nearby; or `set nearby` | A nameless best score | [src/engine/NearbyPlay.cpp:402-418](../src/engine/NearbyPlay.cpp); [src/hal/BoardFeedback.cpp:96](../src/hal/BoardFeedback.cpp) |
| 5b | Pokes, finds and invitations (inside the beacon) | For a few seconds: the target console's own advertised id and a counter, in place of the score. Everyone in range hears it; only the target reacts | When a player sends one | Only with Nearby on | Admin, through Nearby | None | [src/hal/BleBeacon.h:81-142](../src/hal/BleBeacon.h) |
| 5c | Moves between consoles (inside the beacon) | Per move, 32 bits: a session number, a move number, two squares and an acknowledgement. No names, dice, hands or money. A broadcast; the receiving console checks each move on its own board | During a game against another console, until the next move replaces it; a finished game's last move for up to a minute | Only with Nearby on | Admin, through Nearby | None | [src/hal/BleBeacon.h:91-128](../src/hal/BleBeacon.h); [docs/BLE_BEACON_SPEC.md](BLE_BEACON_SPEC.md) |
| 6 | Bluetooth listening | Nothing sent: a passive scan for other consoles' beacons, kept in memory only | While Nearby is on | Off | Admin | None | [src/hal/BleScanner.cpp:238](../src/hal/BleScanner.cpp) |
| 7 | USB serial console | Only to a computer plugged in by cable: board, firmware version, a generated device id, settings as on/off flags and counts. Player names and levels only after the admin PIN. Never the Wi-Fi network's name or password | When a computer asks | Always available over the cable | Changes need the admin PIN; three wrong PINs lock it for 30 seconds | Names and levels behind the PIN only | [src/engine/AppRuntimeConsole.cpp:85-99](../src/engine/AppRuntimeConsole.cpp), `:171-174`, `:255-280`; [src/hal/Board.cpp:484-516](../src/hal/Board.cpp) |

Not present anywhere in `src/`, `include/` or `host/`: analytics, crash
upload, advertising, accounts, mDNS, over-the-air update, a web server, a
Bluetooth connection (GATT) service, ESP-NOW or a Wi-Fi access point. The
crash record the watchdog keeps stays on the device
([src/hal/Watchdog.cpp:25](../src/hal/Watchdog.cpp)).

*Next release:* System Info gains a *Traffic* tab that lists every request
above as it is made (when, which server, the result), kept on the device for
31 days and never sent (`src/hal/TrafficLog.h`, `src/games/SystemInfoTraffic.cpp`).
It adds no request of its own.

## Differences by platform

| Platform | What differs | Evidence |
|---|---|---|
| ESP32 boards and the Attaky Core | As the table | `src/` |
| PC build (Linux) | NTP is a single query at connect and on Sync, with no background client. HTTP goes through libcurl, IPv4 only, with no User-Agent. Wi-Fi is the computer's own: **a network joined through NetworkManager is saved, with its password, in the operating system's settings**, outside Braino's reset. Bluetooth uses a random address from a file Braino generates, never the computer's hardware address | [host/src/HostNet.cpp:138-196](../host/src/HostNet.cpp), `:280-283`; [host/src/HostWifiOs.cpp](../host/src/HostWifiOs.cpp); [host/shim/esp_mac.h](../host/shim/esp_mac.h) |
| Anbernic RG40XX V card image | The PC build's code on a Linux image with nothing else on it: no SSH, no web or file server, no time daemon, no mDNS, no IPv6. The DHCP client sends no host name and no vendor string. Wi-Fi starts only when Braino starts it | [host/rg40xxv/configs/braino_rg40xxv_defconfig](../host/rg40xxv/configs/braino_rg40xxv_defconfig); [host/rg40xxv/board/post-build.sh](../host/rg40xxv/board/post-build.sh); [host/src/HostWifiOs.cpp](../host/src/HostWifiOs.cpp) |
| Android (Meta Portal+, Galaxy Tab A; experimental, not published) | The update check cannot complete: the bundled libcurl has no TLS. **The Wi-Fi network is added to Android's own Wi-Fi settings**, and Braino's Forget does not remove it there. While the beacon is on, **the tablet's Bluetooth name is changed to `Braino-XXXX`**, and put back when it stops. The app holds the location permission because Android requires it to scan Wi-Fi and Bluetooth; Braino never reads a location. Android itself and its services make their own traffic, which is not Braino's | [host/android/AndroidManifest.xml:34-55](../host/android/AndroidManifest.xml); [host/android/CLAUDE.md](../host/android/CLAUDE.md); [host/android/src/HostWifiOsAndroid.cpp:258-270](../host/android/src/HostWifiOsAndroid.cpp); [host/android/src/HostNimBLEAndroid.cpp](../host/android/src/HostNimBLEAndroid.cpp) |

## What is stored on the device

Nothing below is sent anywhere by Braino.

| What | Where | Scope |
|---|---|---|
| Player names (up to five), which player is active, which profile is the administrator, the administrator's PIN | ESP32: flash storage (NVS). Other platforms: `nvs.txt` in the data folder, with the PIN and Wi-Fi password sealed | Device |
| Scores, levels in each game, per-item mastery, saved games, which games each player sees | Same, keyed by player | Each player; Guest stores nothing |
| Practice history: questions and right answers per level, per day, for thirty days | ESP32: the data partition. Others: the data folder | Each player |
| Settings (theme, brightness, sound, sleep, and so on), the Wi-Fi network and password, time settings, the beacon and Nearby switches, the administrator's own names for other consoles | Same as player names | Device |
| A crash record (last screen, uptime, memory) | ESP32: a separate storage area | Device; survives a reset; no player data |

Data folders: PC `~/.local/share/braino` (or `$BRAINO_DATA_DIR`); RG40XX V
card image `/data/braino` on the `BRAINODATA` partition; Android the app's
private storage. See [host/src/HostPlatform.cpp](../host/src/HostPlatform.cpp).

On an ESP32 the Wi-Fi password is stored in plain text; the
[README](../README.md#where-the-wi-fi-password-is-kept-and-what-that-is-worth)
explains why.

## Erasing everything

| Platform | How | What is left |
|---|---|---|
| ESP32 boards and the Attaky Core | As administrator: Settings, Device, *Reset device*, then *Tap to ERASE*. It clears every setting, player, score and practice file and restarts ([src/hal/BoardStorage.cpp:348-355](../src/hal/BoardStorage.cpp)). For a complete wipe, tick *Erase device* in the web installer, or erase the flash with esptool. An ordinary update keeps everything | After *Reset device*, the crash record (no player data) |
| PC build | *Reset device* as above, or delete the data folder | Delete the folder to remove everything. A network saved by NetworkManager stays in the operating system's settings |
| RG40XX V card | *Reset device* as above. For everything, rewrite the card; the card *update* never touches the players' partition | Logs and a hardware report on the card until it is rewritten |
| Android | *Reset device*, or uninstall the app, which removes all its data | The Wi-Fi network in Android's settings (remove it there) |

## The website

| Resource | When | Evidence |
|---|---|---|
| The pages, pictures, video and firmware, from GitHub Pages (`iamankushpandit.github.io`). GitHub sees the visitor's IP address and browser | Page load | [tools/gen_site.py](../tools/gen_site.py) |
| The *Install* button's code, esp-web-tools, from the `unpkg.com` CDN, at one pinned version. unpkg also serves that script's own dependencies | Page load, on the pages with an installer | `INSTALLER_SCRIPT` in [tools/gen_site.py](../tools/gen_site.py) |
| YouTube videos, from `youtube-nocookie.com` | Only when a visitor clicks a video | [site/index.template.html](../site/index.template.html) |
| The visit counter, GoatCounter: its script from `gc.zgo.at`, its count to `goatcounter.com`. It counts page visits and clicks on the download and install links, without cookies | Page load, and a click on one of those links | `GOATCOUNTER_CODE` in [tools/gen_site.py](../tools/gen_site.py) |

No cookies, local storage, ad trackers or third-party fonts. The counter is on
the website only: nothing under `src/`, `include/` or `host/` contains it.
Flashing a board happens inside the browser over Web Serial; nothing about
the board is sent anywhere. Links to other sites (shops, Reddit, articles)
make no request until clicked.

## Where the code and the existing documents disagree

These were found by this audit and are **reported, not fixed**: each needs
the maintainer's decision, and fixing firmware is outside this change.

1. **The time zone lookup is not one-off.** The README, CLAUDE.md,
   CONTRIBUTING.md, the site and About's radio page say "one lookup on first
   connect". The code looks up once per start-up and on every Sync, until a
   zone is picked by hand, because the "done" flag is kept only in memory
   ([src/hal/Board.h:638-640](../src/hal/Board.h)).
2. **Nearby sends a player's score.** The README and the site say nothing
   profile-scoped is on air. Nearby advertises the active player's best score
   for the open game ([src/engine/NearbyPlay.cpp:416-418](../src/engine/NearbyPlay.cpp)).
   It carries no name, but it is that player's score.
3. **The beacon's address on a board.** The README and the site describe the
   identifier as two bytes of the Bluetooth hardware address. Because no
   code sets the advertising address type, a board most likely advertises
   from its full, permanent public address (inferred from the library's
   default; `TODO(verify)` with a Bluetooth scanner).
4. **The update check can be stopped.** The docs say it cannot be declined
   except by not setting up Wi-Fi. Turning NTP off stops it too, because it
   waits for a set clock. A stored "check for updates" switch exists, and
   About can say "Checking is switched off", but nothing can set it.
5. **"Says nothing about the device."** True of the request's content.
   Inferred: the ESP32's HTTP library sends a User-Agent that says it is an
   ESP32.
6. **About's radio page leaves out the update check**, and its resync
   interval may not be what the background time client uses on a board
   (inferred; the interval is set inside the Arduino core).
7. **"Or whichever NTP server is configured."** Nothing can configure it: no
   screen or console command sets the server.
8. **Stale counts of flows.** [tools/check_privacy.py](../tools/check_privacy.py)
   (its docstring and an error message), [host/CLAUDE.md](../host/CLAUDE.md) and
   [host/android/src/HostWifiOsAndroid.cpp](../host/android/src/HostWifiOsAndroid.cpp)
   still say three flows; there are four.
9. **Android.** The README says Android makes the same requests as a board;
   the update check cannot complete there. The README does not say the
   Wi-Fi network is copied into Android's settings, or that the tablet's
   Bluetooth name is borrowed while the beacon is on.
10. **PC build.** The README does not say a NetworkManager join saves the
    network and password in the operating system.
11. **Reset's scope.** *Reset device* leaves the crash record on a board, and
    on the other platforms some files in the data folder. None holds player
    data.
12. **The README's learning sections are out of date.** "Spaced repetition"
    and "Adaptive difficulty" still describe Flags and US States on the
    per-item mastery engine with Easy/Medium/Hard tiers; both are now
    courses, and per-item mastery is used by Sign ABC. The list of course
    games also has two duplicated lines. Its "Ages are a guide" line and
    Tic-Tac-Toe's "grown-up" go against the project's wording.

---

*Part of [Braino!](https://github.com/iamankushpandit/Gume) by [iamankushpandit](https://github.com/iamankushpandit). Copyright © 2026 iamankushpandit, licensed [GPL-3.0-or-later](https://github.com/iamankushpandit/Gume/blob/main/LICENSE) alongside the code — reuse of this document, in whole or in part, must keep this attribution and stay under the same licence. See [NOTICE.md](https://github.com/iamankushpandit/Gume/blob/main/NOTICE.md).*

<!-- SPDX-License-Identifier: GPL-3.0-or-later -->
<!-- SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit -->

---

*Part of [Braino!](https://github.com/iamankushpandit/Gume) by [iamankushpandit](https://github.com/iamankushpandit). Copyright © 2026 iamankushpandit, licensed [GPL-3.0-or-later](https://github.com/iamankushpandit/Gume/blob/main/LICENSE) alongside the code — reuse of this document, in whole or in part, must keep this attribution and stay under the same licence. See [NOTICE.md](https://github.com/iamankushpandit/Gume/blob/main/NOTICE.md).*
