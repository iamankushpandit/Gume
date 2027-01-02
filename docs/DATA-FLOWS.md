# Data flows: what leaves a Braino device, with evidence

This is the audit the [privacy policy](../PRIVACY.md) rests on. It lists every
way data leaves a Braino device or the project's website, read from the code
on the `dev` branch on 3 December 2026, and brought up to date for phones
in the room and for games from a card on 23 December 2026. Each row points at the file and line
that does it. Where a fact depends on a library whose source is not in this
repository, the row says **inferred** and why.

The project's own rule is that exactly four kinds of request may leave the
device: an NTP time query, an `ip-api.com` time zone lookup, the opt-in
Bluetooth beacon, and a daily update check. See "No data collection" in
[CLAUDE.md](../CLAUDE.md#no-data-collection-the-rule-that-outranks-the-feature)
and the checker [tools/check_privacy.py](../tools/check_privacy.py). This
audit found no fifth.

## The flows

"Admin" means the administrator: the one profile that has the PIN. Wi-Fi,
Settings and System Info are administrator-only apps
([src/engine/AppRegistry.cpp](../src/engine/AppRegistry.cpp), `APP_CAP_ADMIN_ONLY`). The
serial console's changes also need the PIN
([src/engine/AppRuntimeConsole.cpp](../src/engine/AppRuntimeConsole.cpp), `GATED_CAPS` and `needsUnlock()`).

| # | Flow | What is sent, to whom | When | Default | Who controls it | Player data? | Evidence |
|---|---|---|---|---|---|---|---|
| 1 | NTP time query | A 48-byte NTP request, nothing else in it, over UDP port 123 to `pool.ntp.org`, falling back to `time.google.com` and `time.cloudflare.com`. Each name is looked up first through the router's DNS server | At start-up and on wake once a Wi-Fi network is saved; when a network is joined; on the Wi-Fi screen's Sync; retried every 5 minutes after a failure; then on the clock's own resync schedule | On, but only once Wi-Fi has been set up | Admin: the Wi-Fi screen's Time switch, or `set ntp off` on the serial console | None | [src/hal/BoardNetwork.cpp](../src/hal/BoardNetwork.cpp), `DEFAULT_NTP_SERVER`, `applyTimeConfig()`, `beginTimeSync()`, `tickTimeSync()` and `syncTimeNow()`; [src/games/WifiApp.cpp](../src/games/WifiApp.cpp), `update()` |
| 2 | Time zone lookup | Plain HTTP `GET http://ip-api.com/line/?fields=offset` to `ip-api.com`. The service sees the network's public IP address and answers with an offset in seconds. **Inferred:** the ESP32 HTTP library sends its default `User-Agent: ESP32HTTPClient` (no code sets one); the PC, handheld and Android builds send none | Once per start-up, on the first connection, again on each manual Sync, and when the administrator sets the zone back to Automatic in the setup, for as long as no time zone has been picked by hand | On, while NTP is on and no zone is picked | Admin: pick a time zone on the Wi-Fi screen (or `set timezone`), or turn NTP off | None besides the IP address | [src/hal/Board.h](../src/hal/Board.h), `lookUpTimezoneOnce()` (its flag, `tzAutoDetected_`, is in memory only); [src/hal/BoardNetwork.cpp](../src/hal/BoardNetwork.cpp), `detectTimezone()`, asked for by `beginTimeSync()`, `tickTimeSync()`, `syncTimeNow()` and `setTzAutomatic()`; [host/src/HostNet.cpp](../host/src/HostNet.cpp), `HTTPClient::GET()` |
| 3 | Update check | HTTPS `GET https://iamankushpandit.github.io/Gume/firmware/latest.txt` to GitHub Pages. No query string, version or board id. GitHub sees the IP address. **Inferred:** the same default User-Agent on the ESP32 boards. The certificate is not checked, so the answer is accepted only if it is a version number and is only ever shown as one | At most once a day, 30 minutes after a failure, once the clock is set and Wi-Fi is connected | On, once Wi-Fi is set up | No switch of its own. It stops if Wi-Fi is not set up, and if the admin turns NTP off | None | [include/UpdateChannel.h](../include/UpdateChannel.h), `BRAINO_UPDATE_MANIFEST_URL`; [src/hal/BoardUpdate.cpp](../src/hal/BoardUpdate.cpp), `fetchUpdateManifest()` and `tickUpdateCheck()` |
| 4 | Joining Wi-Fi (local network only) | To the router: the console's Wi-Fi hardware address, as any device sends, and the fixed DHCP host name `braino`. Scans are active: they send probe requests with the hardware address | When the admin joins a network or taps Scan, and at start-up with a saved network. The station is put away after 5 minutes of the screen being asleep and, on a board without extra memory, while a game from a card is open | Off until the admin sets Wi-Fi up | Admin (Wi-Fi is an admin-only app); `wifi clear` on the console | None | [src/hal/Board.h](../src/hal/Board.h), `WIFI_HOSTNAME`; [src/hal/BoardNetwork.cpp](../src/hal/BoardNetwork.cpp), `applyWifiHostname()`, `joinSavedNetwork()` and `restWifi()`; [src/games/WifiConnect.cpp](../src/games/WifiConnect.cpp), `runScan()` and `startConnect()` |
| 5 | Bluetooth beacon | A non-connectable Bluetooth LE advertisement, once a second, to anyone in radio range (a broadcast, not a connection to anyone). It carries the name `Braino-XXXX` and a small manufacturer block: a format version, two id bytes and flags. On an ESP32 board the two id bytes are the last two bytes of the Bluetooth hardware address. **Inferred:** an ESP32 board also advertises from its permanent public Bluetooth address, because no code chooses another and that is the library's default; the PC and handheld builds use a random address, and Android its rotating private one | Continuously while on, including while the screen sleeps | **Off** | Admin: Settings, Device, Beacon; or `set beacon` | None | [src/hal/BleBeaconPayload.cpp](../src/hal/BleBeaconPayload.cpp), `deriveIdentity()` and `buildPayload()`; [src/hal/BleBeacon.cpp](../src/hal/BleBeacon.cpp), `startRadio()`; [src/hal/BoardFeedback.cpp](../src/hal/BoardFeedback.cpp), `bleBeaconEnabled()`; [src/games/SettingsApp.cpp](../src/games/SettingsApp.cpp), where it calls `setBleBeaconEnabled()`; [host/src/HostNimBLE.cpp](../host/src/HostNimBLE.cpp), where it calls `radioId()` |
| 5a | Nearby (inside the beacon) | Adds which game is open and **the playing player's best score in it**: a number, with no name or profile attached | While Nearby is on | **Off**; needs the beacon on as well | Admin: Settings, Nearby; or `set nearby` | A nameless best score | [src/engine/NearbyPlay.cpp](../src/engine/NearbyPlay.cpp), `publish()`; [src/hal/BoardFeedback.cpp](../src/hal/BoardFeedback.cpp), `nearbyEnabled()` |
| 5b | Pokes, finds and invitations (inside the beacon) | For a few seconds: the target console's own advertised id and a counter, in place of the score. Everyone in range hears it; only the target reacts | When a player sends one | Only with Nearby on | Admin, through Nearby | None | [src/hal/BleBeacon.h](../src/hal/BleBeacon.h), `FLAG_POKE`, `FLAG_INVITE` and `FLAG_FIND` |
| 5c | Moves between consoles (inside the beacon) | Per move, 32 bits: a session number, a move number, two squares and an acknowledgement. No names, dice, hands or money. A broadcast; the receiving console checks each move on its own board | During a game against another console, until the next move replaces it; a finished game's last move for up to a minute | Only with Nearby on | Admin, through Nearby | None | [src/hal/BleBeacon.h](../src/hal/BleBeacon.h), `FLAG_TURN` and `setTurn()`; [docs/BLE_BEACON_SPEC.md](BLE_BEACON_SPEC.md) |
| 6 | Bluetooth listening | Nothing sent: a passive scan for other consoles' beacons, kept in memory only | While Nearby is on | Off | Admin | None | [src/hal/BleScanner.cpp](../src/hal/BleScanner.cpp), `startScan()` |
| 7 | USB serial console | Only to a computer plugged in by cable: board, firmware version, a generated device id, settings as on/off flags and counts. Player names and levels only after the admin PIN. Never the Wi-Fi network's name or password | When a computer asks | Always available over the cable | Changes need the admin PIN; three wrong PINs, counted together with those typed on phones, lock it for 30 seconds | Names and levels behind the PIN only | [src/engine/AppRuntimeConsole.cpp](../src/engine/AppRuntimeConsole.cpp), `needsUnlock()`, `cmdUnlock()` and `cmdIdentify()`; [src/engine/PinTries.h](../src/engine/PinTries.h); [src/hal/Board.cpp](../src/hal/Board.cpp), `deviceId()` |

Not present anywhere in `src/`, `include/` or `host/`: analytics, crash
upload, advertising, accounts, mDNS, over-the-air update or a Bluetooth
connection (GATT) service. Not present in `src/` or `include/`, and so on no
ESP32 board: a web server, ESP-NOW or a Wi-Fi access point. The Linux and
Android builds have a web server for phones in the room, which is the next
section; a console with HDMI whose profile says `hotspot = yes` (both
Raspberry Pis, the RG40XX V) makes a Wi-Fi access point for phones when it
has no network to be on, and forwards nothing through it -- the same
section. The
crash record the watchdog keeps stays on the device
([src/hal/Watchdog.cpp](../src/hal/Watchdog.cpp), `NVS_NAMESPACE`).

System Info's *Traffic* tab lists every request above as it is made (when,
which server, the result), kept on the device for 31 days and never sent
([src/hal/TrafficLog.h](../src/hal/TrafficLog.h),
[src/games/SystemInfoTraffic.cpp](../src/games/SystemInfoTraffic.cpp)).
It adds no request of its own.

## Phones in the room (inbound, local network only)

Not one of the four outbound flows: the console answers and requests
nothing. On a console with an HDMI socket -- a Raspberry Pi, the RG40XX V,
a PC or tablet that has one -- `HostPhoneServer`
serves one self-contained page over HTTP and a WebSocket on the network the
console has joined ([host/src/HostPhoneServer.cpp](../host/src/HostPhoneServer.cpp),
[host/src/HostPhonePage.h](../host/src/HostPhonePage.h)). It is not in
`src/`, so no ESP32 board has it. Whether a console offers it is decided
once at start-up, by looking for an HDMI connector
([host/src/HostPhones.cpp](../host/src/HostPhones.cpp), `hasHdmiSocket()`).

| What | Detail | Evidence |
|---|---|---|
| Who can open it | Any device that can reach the console on its network from a private, link-local or this machine's own address; the page itself has no password. A connection from any other address is closed as it is accepted | [host/src/HostPhoneServer.h](../host/src/HostPhoneServer.h), `inRoom()` |
| What a phone can do without the code | Join, start and play group games, and show the join card. The only thing of the console's own it can press is an answer to a quiz played in a group: one of four equal buttons in two rows while a game is on the screen, and nothing on any other screen. Its keys, typing and touch pad are ignored | [host/src/PhoneGuard.h](../host/src/PhoneGuard.h) |
| What a phone can do with the code | Once it has typed the four-digit code the television shows, it is the remote: it presses what a remote presses, so the administrator's PIN still guards what it guards | [host/src/PhonePairing.h](../host/src/PhonePairing.h) |
| The code | Drawn at each start and whenever the administrator asks for a new one, which puts out every phone. Kept in memory only, never stored or logged | [host/src/PhonePairing.h](../host/src/PhonePairing.h); `check_pairing_code_kept_in_memory()` in [tools/check_privacy.py](../tools/check_privacy.py) |
| How long it can be read off the television | On the join card: twenty seconds when somebody asks for it, or when the network changes while a phone has the page open, and longer while its buttons are being used. On a Raspberry Pi that nothing has been pressed on yet: from the start, and again when the network changes, until a phone has used the console or something on it is pressed, and the console stays awake for that for up to half an hour. In About: while its page on phones is open. Where the console has made its own network, its password is on the card with the code, in the picture code in the corner of the group games while they are on the screen, and written out on the screen their tile opens | [host/src/PhoneJoinCard.h](../host/src/PhoneJoinCard.h), `SHOW_MS`, `HOLD_AWAKE_MS` and `afterChange()`; [src/games/AboutApp.cpp](../src/games/AboutApp.cpp), `renderPhones()`; [host/src/HostParty.cpp](../host/src/HostParty.cpp), `paintBands()` |
| Guessing | Three wrong codes, from all phones together, and no phone may try one for 30 seconds. Three wrong PINs, from phones and the serial console together, and neither may try one for 30 seconds; each press is judged as it lands, so none sent earlier is taken in the wait | [src/engine/PinTries.h](../src/engine/PinTries.h), [host/src/PhoneGuard.h](../host/src/PhoneGuard.h) |
| What a phone sends | The code, key presses, touch-pad positions, typed characters, a name for a group game, what is played in one (answers, guesses, drawings, map pins), and on opening the page again the two numbers below | [host/src/HostPhones.cpp](../host/src/HostPhones.cpp) |
| Where it is kept | A group game's names, answers, drawings and map pins: in the console's memory only. A name goes about a minute after its phone leaves the page, or ten minutes after a phone that only fell asleep or went out of range was last heard from, the rest when another round or game takes its place, and all of it when the console is switched off. What a paired phone types into one of the console's own screens (a player's name, the Wi-Fi password) is kept as if typed on the console. Nothing a phone sends is sent on. On the phone, in its browser's storage for the page: a random seat number and a random 64-bit key, both the console's, so a page opened again keeps its seat and need not type the code | [src/engine/PartyRoom.h](../src/engine/PartyRoom.h), `expire()`; [host/src/HostParty.cpp](../host/src/HostParty.cpp); [host/src/HostPhones.cpp](../host/src/HostPhones.cpp), `handle()`; [host/src/HostPhonePage.h](../host/src/HostPhonePage.h) (`brainoToken`, `brainoKey`) |
| What the page loads | Nothing from another host: script, styles and the mark are in the page or served by the console | [host/src/HostPhonePage.h](../host/src/HostPhonePage.h) |
| When it listens | From start-up on a console shown on a television (`display = hdmi`), where the phone is the remote. Elsewhere only after the phone button or the Group games tile is pressed, and it stops after ten minutes with no phone, whatever is on the screen (`IDLE_MS`) | [host/src/HostPlatform.cpp](../host/src/HostPlatform.cpp), [host/src/HostPhones.h](../host/src/HostPhones.h) |
| The network | The one the console is on. A console that rests its Wi-Fi between jobs keeps it up while phones use it | [host/src/HostHotspot.cpp](../host/src/HostHotspot.cpp) |
| What phones are told when the network goes | Before a network is joined or forgotten on the Wi-Fi screen with phones on the one that goes, the console asks, there and on a phone that typed the code; the serial console's `wifi` asks nobody. Either way every phone with the page open is told the name of the network to join, never its password, and the join card says the same | [host/src/HostPhonesMove.cpp](../host/src/HostPhonesMove.cpp) |
| The console's own network | Only on a console with HDMI, only while no Wi-Fi network is saved or the saved one has not been joined for 90 seconds, and gone once it joins one. WPA2 (CCMP); a name and password drawn from `/dev/urandom` at each start, shown on the join card, in its picture code, in the one in the corner of the group games and on the screen their tile opens, never logged or stored, handed to the script on standard input. DHCP for the phones; DNS answers every name with the console (`no-resolv`, no `server=`); nothing is forwarded. On Android, Android's own local-only hotspot | [host/src/HotspotPolicy.h](../host/src/HotspotPolicy.h), [host/src/HostHotspot.cpp](../host/src/HostHotspot.cpp), [host/rpizero2w/board/overlay/usr/bin/braino-hotspot](../host/rpizero2w/board/overlay/usr/bin/braino-hotspot), `check_hotspot_keeps_its_password()` and `check_linux_images_stay_quiet()` in [tools/check_privacy.py](../tools/check_privacy.py) |

## Games from a card (no flow of their own)

Not a flow: a game from a card makes no request and has no call that could.
It is a WebAssembly program somebody else wrote, run by the console on the
ESP32 boards, the Linux card images and Android tablets with a card slot
or a USB stick (`GUME_CARD_GAMES`; the Meta Portal+ takes no cards). What it can do is the list of host functions the console links
into it, and nothing outside that list exists for it.

| What | Detail | Evidence |
|---|---|---|
| What a game can call | Drawing in its own area, the touch point and the keys, how long it has been open, a picture it was packed with, by number | [src/wasm/WasmDraw.cpp](../src/wasm/WasmDraw.cpp) |
| | Its own saved files, the data files it came with (`data1.bin` to `data8.bin` in its own folder, by number and never by path, read only), its score, the console's sounds and light, a random number, the nearby service, going home | [src/wasm/WasmPlay.cpp](../src/wasm/WasmPlay.cpp) |
| The internet | No host function opens a socket, resolves a name or makes a request, and a WebAssembly module can call only what it is given | `CALLS` in [src/wasm/CardCalls.cpp](../src/wasm/CardCalls.cpp) is the whole interface, in the order of [wasm/braino.h](../wasm/braino.h) |
| The radio | Through the nearby service alone: the same numbered, move-shaped turn the built-in games send, on the same opt-in beacon, only while the administrator has Nearby on, and only for a game whose `game.txt` says `nearby`. It is not told who the other consoles are; a saved game's file holds the other console's four-character ID, which the console writes and the game never gets, and the number, 0 to 63, of their game. A game cannot put bytes of its choosing on the air | `near_*` in `CALLS`; [src/engine/NearbyPlay.h](../src/engine/NearbyPlay.h) |
| What it stores, and where | Files in its own `saves` folder on its own card. On an Android tablet that folder is inside Braino's own on the same card (`Android/data/<package>/apps/<id>/saves`), because Android lets an app write nowhere else there; no other console reads it, and Android deletes it with Braino. Nothing it keeps is on the console, and a program with no folder of its own keeps nothing; only a bench image runs one, or takes a game over the cable. A file is named by the console's generated id and a number the console drew for the player, never a name | [src/wasm/CardGame.h](../src/wasm/CardGame.h), `saveName()`; [src/wasm/WasmPlay.cpp](../src/wasm/WasmPlay.cpp), `cardFile()`; [host/android/src/HostCardFoldersAndroid.cpp](../host/android/src/HostCardFoldersAndroid.cpp), `savesRoot()`; [src/wasm/CardBench.h](../src/wasm/CardBench.h) |
| What it cannot read | A player's name, the settings, the Wi-Fi details, another game's files: no host function returns them | `CALLS`, as above |
| What stays on the console | Which players the administrator gave the game to, with the players' other settings, and for each game given (at most 32) the SHA-256 of its `game.wasm`, which is how a changed file is noticed. Both stay when the card is taken out. Nothing of the game's own | [src/wasm/CardGrant.h](../src/wasm/CardGrant.h), `Approvals`; [src/wasm/WasmShelf.cpp](../src/wasm/WasmShelf.cpp), `storeApprovals()`; [src/engine/AppRegistry.cpp](../src/engine/AppRegistry.cpp), `AppDefinition::visible()`; [src/hal/GameVisibility.h](../src/hal/GameVisibility.h) |
| The limits | A fixed amount of memory, and three seconds for any one call into the game before it is stopped, not counting up to five seconds of waiting for the card. A game that would use up the stack it runs on is ended too, before it does, and one that would leave the console too little memory is not started | [src/wasm/WasmBudget.h](../src/wasm/WasmBudget.h), `MEMORY_MAX`; [src/wasm/WasmGuard.h](../src/wasm/WasmGuard.h), `LIMIT_MS`; [src/wasm/WasmDepth.h](../src/wasm/WasmDepth.h) |
| Is it the file that was given | The file's SHA-256 is worked out as the card is read and again as the game is opened. A player gets the game only if it is the one kept when the administrator gave it; a changed file is taken back from every player until it is given again. A listing may carry the SHA-256 too, and a file that does not match its listing is not run. A game's data files (`data1.bin` and on) are named by SHA-256 inside its `game.wasm`, each is checked as the game opens, and one that does not match stops it from starting. A listing's signature is checked on the console, with public keys built into it; nothing is asked of a server, and no key has been made yet | [src/wasm/WasmShelf.cpp](../src/wasm/WasmShelf.cpp), `fileGiven()`; [src/wasm/WasmApp.cpp](../src/wasm/WasmApp.cpp), `load()`, `filesChecked()`; [src/wasm/CardGame.h](../src/wasm/CardGame.h); [src/wasm/CardFiles.h](../src/wasm/CardFiles.h) |

## Differences by platform

| Platform | What differs | Evidence |
|---|---|---|
| ESP32 boards and the Attaky Core | As the table | `src/` |
| PC build (Linux) | NTP is a single query at connect and on Sync, with no background client. HTTP goes through libcurl, IPv4 only, with no User-Agent. Wi-Fi is the computer's own: **a network joined through NetworkManager is saved, with its password, in the operating system's settings**, outside Braino's Forget and reset, and neither takes the computer off it. Bluetooth uses a random address from a file Braino generates, never the computer's hardware address | [host/src/HostNet.cpp](../host/src/HostNet.cpp), `WiFiUDP` and `HTTPClient::GET()`; [host/src/HostWifiOs.cpp](../host/src/HostWifiOs.cpp); [host/shim/esp_mac.h](../host/shim/esp_mac.h) |
| Anbernic RG40XX V card image | The PC build's code on a Linux image with nothing else on it: no SSH, no file server, no web server but the page for phones below, no time daemon, no mDNS, no IPv6. The DHCP client sends no host name and no vendor string. Wi-Fi starts only when Braino starts it | [host/rg40xxv/configs/braino_rg40xxv_defconfig](../host/rg40xxv/configs/braino_rg40xxv_defconfig); [host/rg40xxv/board/post-build.sh](../host/rg40xxv/board/post-build.sh); [host/src/HostWifiOs.cpp](../host/src/HostWifiOs.cpp) |
| Raspberry Pi Zero W and Zero 2 W cards | As the RG40XX V card: nothing on the image but Braino, no network service, no IPv6 in the kernel. The page for phones listens from start-up, because a phone is the remote | [host/rpizero2w/board/busybox.fragment](../host/rpizero2w/board/busybox.fragment); [host/rpizero2w/board/linux.fragment](../host/rpizero2w/board/linux.fragment); [host/consoles/](../host/consoles/) |
| Android (Meta Portal+, Galaxy Tab A; experimental, not published) | The update check cannot complete: the bundled libcurl has no TLS. **The Wi-Fi network is added to Android's own Wi-Fi settings**, and Braino's Forget does not remove it there. While the beacon is on, **the tablet's Bluetooth name is changed to `Braino-XXXX`**, and put back when it stops. The app holds the location permission because Android requires it, and location switched on, to scan Wi-Fi and Bluetooth. Braino looks whether they are on, to say why it hears nobody, and never reads a location; nothing about it is stored or sent. Android itself and its services make their own traffic, which is not Braino's | [host/android/AndroidManifest.xml](../host/android/AndroidManifest.xml); [host/android/CLAUDE.md](../host/android/CLAUDE.md); [host/android/src/HostWifiOsAndroid.cpp](../host/android/src/HostWifiOsAndroid.cpp), `runJoin()`; [host/android/src/HostNimBLEAndroid.cpp](../host/android/src/HostNimBLEAndroid.cpp) |

## What is stored on the device

Nothing below is sent anywhere by Braino.

| What | Where | Scope |
|---|---|---|
| Player names (up to five), which player is active, which profile is the administrator, the administrator's PIN | ESP32: flash storage (NVS). Other platforms: `nvs.txt` in the data folder, with the PIN and Wi-Fi password sealed | Device |
| Scores, levels in each game, per-item mastery, saved games, which hand traces in Trace, Cursive and Likho, which games each player sees | Same, keyed by player | Each player; Guest stores nothing |
| Practice history: questions and right answers per level, per day, for thirty days; on a board whose storage is full, the record written longest ago is given up sooner | ESP32: the data partition. Others: the data folder | Each player |
| How each player gets on: per game and week, for eight weeks, how many questions, how many right and points for harder levels, how many in Practice at another level, or games finished and won; the level, since when, and the day last played ([src/engine/PlayRecord.h](../src/engine/PlayRecord.h)) | Same as the practice history | Each player; only for the administrator, in Progress, which no player can be given and which never leaves the console; Guest stores nothing |
| Settings (theme, brightness, sound, sleep, and so on), the Wi-Fi network and password, time settings, the beacon and Nearby switches, the administrator's own names for other consoles | Same as player names | Device |
| The record of the console's own internet requests, the last 31 days and at most 128 of them: when, which service, the result; no IP address, network name or place ([src/hal/TrafficLog.h](../src/hal/TrafficLog.h)) | Same as player names | Device; only the administrator sees it, in System Info |
| A crash record (last screen, uptime, memory) | ESP32: a separate storage area | Device; survives a reset; no player data |

Data folders: PC `~/.local/share/braino` (or `$BRAINO_DATA_DIR`); RG40XX V
and Raspberry Pi card images `/data/braino` on the `BRAINODATA` partition; Android the app's
private storage. See [host/src/HostPlatform.cpp](../host/src/HostPlatform.cpp).

On an ESP32 the Wi-Fi password is stored in plain text; the
[README](../docs/guide/06-02-where-the-wi-fi-password-is-kept.md#where-the-wi-fi-password-is-kept-and-what-that-is-worth)
explains why. Releases up to 5.10.0 let the Wi-Fi stack store a second copy;
*Forget* removes that one too ([src/hal/SecretStoreEsp32.cpp](../src/hal/SecretStoreEsp32.cpp)).
What is removed can be read from the flash until something else is stored
there; *Reset device* erases the flash the settings are in.

On the RG40XX V and Raspberry Pi cards the password is in `nvs.txt`, sealed,
and nowhere else on the card: the system's own part is read-only or in
memory, the configuration of `wpa_supplicant`, which holds the network, has
none in it, and no log carries it. `wpa_supplicant` keeps it in memory while
the console is on; *Forget* and *Reset device* clear it there and leave the
network ([host/src/HostWifiOs.cpp](../host/src/HostWifiOs.cpp), `forget()`).

In a data folder, when the settings file or a practice file is replaced or
deleted, the old one is overwritten where it lies before its place is given
back: at every change, not only after *Forget* and *Reset device*
([host/src/HostErase.h](../host/src/HostErase.h)). A program can do no more
than that. A memory card moves its blocks about by itself and may keep an old
one; some file systems, often Android's, never write in one place twice; and
what versions before 5.16 left in a card's free space stays there until it is
used again or the card is rewritten.

## Erasing everything

| Platform | How | What is left |
|---|---|---|
| ESP32 boards and the Attaky Core | As administrator: Settings, Device, *Reset device*, then *Tap to ERASE*. It leaves the Wi-Fi network, clears every setting, player, score and practice file, erases the flash the settings were in and restarts ([src/hal/BoardStorage.cpp](../src/hal/BoardStorage.cpp), `factoryReset()`). For a complete wipe, tick *Erase device* in the web installer, or erase the flash with esptool. An ordinary update keeps everything | After *Reset device*, the crash record (no player data) |
| PC build | *Reset device* as above, or delete the data folder | Delete the folder to remove everything. A network saved by NetworkManager stays in the operating system's settings |
| RG40XX V card | *Reset device* as above. For everything, rewrite the card; the card *update* never touches the players' partition | Logs and a hardware report on the card until it is rewritten; what was erased is overwritten, as far as a program can (above) |
| Raspberry Pi card | *Reset device* as above. For everything, rewrite the card | Logs on the card's `BRAINODATA` partition until it is rewritten; what was erased is overwritten, as above |
| Android | *Reset device*, or uninstall the app, which removes all its data | The Wi-Fi network in Android's settings (remove it there) |

## The website

| Resource | When | Evidence |
|---|---|---|
| The pages, pictures, video and firmware, from GitHub Pages (`iamankushpandit.github.io`). GitHub sees the visitor's IP address and browser | Page load | [tools/gen_site.py](../tools/gen_site.py) |
| The *Install* button's code, esp-web-tools, from the `unpkg.com` CDN, at one pinned version. unpkg also serves that script's own dependencies | Page load, on the pages with an installer | `INSTALLER_SCRIPT` in [tools/gen_site.py](../tools/gen_site.py) |
| YouTube videos, from `youtube-nocookie.com` | Only when a visitor clicks a video | [site/index.template.html](../site/index.template.html) |
| The visit counter, GoatCounter: its script from `gc.zgo.at`, its count to `goatcounter.com`. It counts page visits, tabs opened, links and buttons pressed, choices made in lists, which parts are read, how long the page is in use, what was being read when it was left, that something was copied or printed, and how an install ended, without cookies. Nothing typed or copied is read. It receives the IP address and browser details, as any web server does, and tells visits apart by a code made from them on its own server | Page load, a tab, a click, a choice, and a few times while the page is being read | `GOATCOUNTER_CODE` in [tools/gen_site.py](../tools/gen_site.py) |
| Umami, beside it to compare: its script from `cloud.umami.is`, its count to `gateway.umami.is`. The same counts, and the same IP address and browser details, without cookies; it also works out region and city. Until 10 January 2027 it also receives the message and the place in the code when one of the website's own scripts fails | The same | `UMAMI_ID` in [tools/gen_site.py](../tools/gen_site.py) |
| Cloudflare Web Analytics, beside it to compare: its script from `static.cloudflareinsights.com`, its count to `cloudflareinsights.com`. Visits and page load times, no clicks, without cookies | Page load, and leaving the page | `CLOUDFLARE_TOKEN` in [tools/gen_site.py](../tools/gen_site.py) |

No cookies, local storage, ad trackers or third-party fonts. The counter is on
the website only: nothing under `src/`, `include/` or `host/` contains it.
Flashing a board happens inside the browser over Web Serial; nothing about
the board is sent anywhere. Links to other sites (shops, Reddit, articles)
make no request until clicked.

## Where the code and the existing documents disagree

These were found by this audit and are **reported, not fixed**: each needs
the maintainer's decision, and fixing firmware is outside this change.

1. **Nearby sends a player's score.** The README and the site say nothing
   profile-scoped is on air. Nearby advertises the active player's best score
   for the open game ([src/engine/NearbyPlay.cpp](../src/engine/NearbyPlay.cpp), `publish()`).
   It carries no name, but it is that player's score.
2. **The beacon's address on a board.** The README and the site describe the
   identifier as two bytes of the Bluetooth hardware address. Because no
   code sets the advertising address type, a board most likely advertises
   from its full, permanent public address (inferred from the library's
   default; `TODO(verify)` with a Bluetooth scanner).
3. **The update check has a switch nobody can reach.** It stops when the
   time is turned off or Wi-Fi is not set up, and the documents say so. A
   stored "check for updates" switch exists, and
   About can say "Checking is switched off", but nothing can set it.
4. **"Says nothing about the device."** True of the request's content.
   Inferred: the ESP32's HTTP library sends a User-Agent that says it is an
   ESP32.
5. **About's radio page leaves out the update check**, and its resync
   interval may not be what the background time client uses on a board
   (inferred; the interval is set inside the Arduino core).
6. **Android.** The README says Android makes the same requests as a board;
   the update check cannot complete there. The README does not say the
   Wi-Fi network is copied into Android's settings, or that the tablet's
   Bluetooth name is borrowed while the beacon is on.
7. **PC build.** The README does not say a NetworkManager join saves the
    network and password in the operating system.
8. **Reset's scope.** *Reset device* leaves the crash record on a board, and
    on the other platforms some files in the data folder. None holds player
    data.

<!-- SPDX-License-Identifier: GPL-3.0-or-later -->
<!-- SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit -->

---

*Part of [Braino!](https://github.com/iamankushpandit/Gume) by [iamankushpandit](https://github.com/iamankushpandit). Copyright © 2026 iamankushpandit, licensed [GPL-3.0-or-later](https://github.com/iamankushpandit/Gume/blob/main/LICENSE) alongside the code — reuse of this document, in whole or in part, must keep this attribution and stay under the same licence. See [NOTICE.md](https://github.com/iamankushpandit/Gume/blob/main/NOTICE.md).*
