# Build it yourself, page 3 of 3

[&larr; Back](07-02-the-linux-build.md) &middot; [Build it yourself](07-build.md) &middot; [Contents](../../README.md#the-guide) &middot; [Next &rarr;](08-releases.md)

<!-- page -->

### Diagnostics

Some environments in `platformio.ini` are for the bench and not for players:
hardware probes -- `bringup`, `batdiag`, `audiodiag`, `wifidiag`, `s3diag`,
`diag4`, `diag32p` and their per-board copies -- and two builds of the whole
console: `wasmspike`, which measures [games from a card](03-04-games-from-a-card.md#games-from-a-card),
and `qemu`, which runs in the emulator. Each environment declares which it is
with `custom_env_kind`, and `tools/envs.py` is what every workflow asks:

```bash
python tools/envs.py --product        # Braino!, one environment a board
python tools/envs.py --experimental   # Braino! for a board not offered yet
python tools/envs.py --diagnostic     # the ones for the bench
```

CI builds one of these when its own source or `platformio.ini` changes, and
`qemu` whenever it has built a board's image to start in the emulator; nothing
publishes one. Build the one you need by name:

```bash
pio run -e batdiag -t upload
```

An isolated Wi-Fi radio test, built with **no** display, touch or game code:

```bash
pio run -e wifidiag -t upload
```

It scans and prints every network with RSSI, channel and encryption. This is
what proved the radio was fine when the app's scan was returning nothing — the
async `scanNetworks()`/`scanComplete()` pair was silently failing on this board,
while a blocking scan found 58 access points.

The same serial port (115200) is a small console, and a running board answers
it without being reset. One command per line; every reply is one line,
`ok key="value" ...` or `err <code> <message>`:

```
identify      ok v="1" device="R28T-9F3A2C71" board="E32R28T-1" version="…" build="…" …
get           ok v="1" theme="Dark" brightness="80" layout="horizontal" flip="off" sound="on" …
get theme     ok key="theme" value="Dark" values="Dark|Light|Midnight|…"
help          ok commands="identify get set wifi profiles profile-add …"
```

Those are open, and carry only facts about the device — never a player's name,
a score, the Wi-Fi network's name or the MAC. Everything else needs the admin
PIN: after `unlock <PIN>`,

| What | Commands |
|---|---|
| Settings | `set <key> <value>` for every setting the Settings and Wi-Fi screens offer: theme, language, brightness, layout, flip, sound, volume, saver, saver_style, sleep, idle, wakelock, deep_sleep (only where the device can suspend), kiosk (only on Android), light, beacon, nearby, ntp, ntp_hours, timezone |
| Wi-Fi | `wifi "<network>" "<password>"`, `wifi clear` |
| Players | `profiles` (list), `profile-add "<name>"`, `profile-rename <slot> "<name>"`, `profile-remove <slot>` |
| Games per player | `games` (every game id), `games <slot>` (which are switched off), `game <slot|all> <game-id> on|off` |
| A player's look | `look <slot>` (their theme and saver, or `console`), `look <slot> theme <name>`, `look <slot> saver <key>`, `look <slot> console` (back to the console's). Not for the administrator or Guest, who see the console's |
| A notice | `notice "<words>"` shows the words as a [notice](04-08-notices.md#notices) for six seconds, to look at one on a panel; `notice ""` takes it down |
| Levels | `level <game-id>` (the level the player in use has reached in that game; 0 if never set), `level <game-id> <1-63>` (put them on that level), `level <game-id>:<track> [<level>]` for a game that keeps more than one, tracks 0-3 |
| Games from a card | In an image with card games: `wasm <name>` opens one for the player using the console -- only a game the launcher would give that player, anything for the administrator, nothing for Guest; a refusal leaves the game that is open as it was, and a game this console does not play opens the page that says why -- `wasm stop` goes Home. On a bench image only (`env:wasmspike*`, or a PC build with `-DBRAINO_CARD_BENCH=ON`), `wasm log <name>` and `wasm clear <name>` read and delete its measurements and `wasm-put <name> <offset> <hex>` writes part of a game over the cable (`tools/wasm_bench.py` sends a whole one); every other image keeps no log and answers `wasm-put` with `err bench`. `wasm` alone lists the apps folder and needs no PIN |
| Lights | `lights` blinks every light the firmware drives, one at a time and each for four seconds: the status LED's red, green and blue, then the lights of any module clipped on, and last of all every light at rest. The serial log names each step as it starts. `lights <step>` holds one step for twelve seconds, `lights off` stops |

then `lock`. Every change goes through the same code the screens use, with the
same refusals: the admin profile and the player currently in use cannot be
removed, and Nearby needs the beacon. The password is never echoed, and three
wrong PINs lock the console for 30 seconds. `game all <id> off` switches one
game off for every player at once. A level set while that game is open, or
kept to carry on, is where the next game of it starts (the reply says
`applies="next visit"`); the one in progress keeps its own. Every game can be
switched off, and the setting follows the game rather than its place in the
launcher.

`python tools/ESP32_boardUtil.py` uses `identify` to say which board is on
which port. To set up several boards at once, copy
`tools/bench_config.example.json` to `tools/bench_config.json` (gitignored)
and run `python tools/configure_boards.py`.

The main firmware also traces the clock over serial at 115200:

```
[boot] ntp=1 creds=1 tzmin=-360
[time] wifi up, ip=192.168.1.142 rssi=-57
[time] configTzTime US Central (CST6CDT,M3.2.0,M11.1.0)
[time] UDP NTP OK, clock set from pool.ntp.org
[time] SYNCED 2026-08-11 01:00:16 (US Central)
```

<!-- /page -->

---

[&larr; Back](07-02-the-linux-build.md) &middot; [Build it yourself](07-build.md) &middot; [Contents](../../README.md#the-guide) &middot; [Next &rarr;](08-releases.md)

<!-- SPDX-License-Identifier: GPL-3.0-or-later -->
<!-- SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit -->

---

*Part of [Braino!](https://github.com/iamankushpandit/Gume) by [iamankushpandit](https://github.com/iamankushpandit). Copyright © 2026 iamankushpandit, licensed [GPL-3.0-or-later](https://github.com/iamankushpandit/Gume/blob/main/LICENSE) alongside the code — reuse of this document, in whole or in part, must keep this attribution and stay under the same licence. See [NOTICE.md](https://github.com/iamankushpandit/Gume/blob/main/NOTICE.md).*
