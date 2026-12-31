# What we promise, and what proves it

Braino makes promises to players, owners and the administrator in
[README.md](../README.md), on the website (`site/*.template.html` and the
pages `tools/gen_site.py` writes), on About's pages on the console,
[PRIVACY.md](../PRIVACY.md), [SECURITY.md](../SECURITY.md) and
[DATA-FLOWS.md](DATA-FLOWS.md). This page lists each one once, with the
automated check or test that proves it, where that runs, and in which CI job.

A promise with no test is written down here as **open**, with the test that
would prove it. A promise only a device in somebody's hand can prove is
**hand**, with the check a person makes. `tools/check_docs.py` holds this page
to the tree: every check and test it names exists, every `tools/check_*.py`
and every `test/host/*_test.cpp` is named here, every row has one of the three
words, and the count below is the count of the rows.

**251 promises: 211 proved by a test, 20 only by hand, 20 open.**

## Where the checks run

| CI job | Workflow | What runs there |
|---|---|---|
| plan | `ci.yml` | every `tools/check_*.py`, on every pull request |
| host | `ci.yml` | `run_host_tests.py`: every `test/host/*_test.cpp`, built with the line it states; `test_switches_test.py` on the PC build |
| walk | `walk.yml` | the PC build with the sanitizers, walked by a phone's remote with `walk_test.py`, then short starts as a Raspberry Pi, as an Anbernic RG40XX V, as a console in use, as a computer already on Wi-Fi and as a tablet whose location is off with `walk_consoles_test.py`, `phone_guard_test.py` and `test_switches_test.py`, side by side (`pc_tests.py`), as much of it as the change reaches (`choose_tests.py`) |
| walk-cards | `walk.yml` | the same walk built with card games on, with a card game in its apps folder, and a start as the Meta Portal+ beside the Pi's, `about_fit_test.py`, `quiz_fit_test.py`, `wasm/sandbox/check.py`, `wasm/sandbox/two_folders.py`, `wasm/sandbox/wake.py` and `wasm/stuck/check.py`, and a card game opened on every shape of console by the game maker (`tools/game_maker/cli.py test`) |
| build | `ci.yml` | every ESP32 image, and `check_platforms.py --elf` and `check_credits.py --map` on each |
| esp32-qemu | `esp32-qemu.yml` | every ESP32 image started in Espressif's QEMU as far as its app; `env:qemu` asked over its serial console, then every screen opened, by `esp32_qemu.py`; its data storage filled and one more record written, by `esp32_qemu.py storage`; then the setup and Word Search played by `walk_test.py --on esp32`, the PC's own test; card games that go too deep sent to `env:qemu_cards`, by `wasm/stuck/on_chip.py` |
| android | `android.yml` | the Android build, compiled for both processors; then the setup and Word Search played in Google's emulator by `walk_test.py --on android`, the PC's own test; at night and before a release its sections `guest`, `admin`, `splash`, `small` and `party` as well, a job for each; and `android_crash_test.py`, which kills Braino there and fails unless the tests notice |
| cardgames | `card-games.yml` | `tools/game_maker/run_tests.py`: every test of the game maker; then the card games built from source and packed |
| game-engine | `game-engine.yml` | when the change reaches the game maker's engine: its images built, its example games played to their ends, and played again in the PC build with the sanitizers |
| card-update | `card-update.yml` | `pi_update_test.py`: the card updater, started as a double-click starts it, run on made-up card images, on Windows |
| pi-image | `pi-image.yml` | on every push to `dev` or `main`, and on a pull request that changes the platform (`card_inputs.py`): both Raspberry Pi card images, each booted in QEMU by `pi_qemu_smoke.sh`, which then tries players, settings and the PIN over its console with `walk_test.py --on pi`, and fails if the card had to start Braino again |
| card-image | `card-image.yml` | the RG40XX V card image, when the Pi's are built. No emulator has that machine, so its program is tested as the PC build started with its profile, in walk above |
| nightly | `nightly.yml` | everything above on `dev`, once a night if it changed (`ready_to_release.py`), red when something failed; none before `nightly.yml` is on `main`, from which alone GitHub starts it; on Saturdays the walks three times over on a busy runner |
| pages | `pages.yml` | the website, generated from the firmware |

The platforms column says where a test proves the promise: *source* is a rule
over the code every platform builds; *PC* is the Linux program the walk runs,
which is the same `src/` the RG40XX V, the Pi and Android build; *ESP32* is
the board images.

## Privacy and what leaves the console

| # | Promise | Said in | Proved by | Platforms | CI job | Status |
|---|---|---|---|---|---|---|
| 1 | No accounts, no telemetry, analytics, tracking, crash upload or advertising | README, site, About, PRIVACY, DATA-FLOWS | `check_privacy.py`: forbidden libraries, calls and dependencies in `platformio.ini` | source | plan | test |
| 2 | Exactly four kinds of request leave a console: the time, the time-zone guess, the opt-in beacon and the daily update check | README, site, PRIVACY, DATA-FLOWS | `check_privacy.py`: every endpoint, NTP server and network file against the closed list | source | plan | test |
| 3 | Every document that counts the flows counts four | README, CLAUDE.md, CONTRIBUTING | `check_privacy.py` (stated flow count) | docs | plan | test |
| 4 | No public page claims the console sends nothing at all | README, site, About | `check_privacy.py` (public privacy wording) | docs | plan | test |
| 5 | The time request asks pool.ntp.org, then time.google.com and time.cloudflare.com, and nothing else | PRIVACY, DATA-FLOWS | `check_privacy.py` (NTP servers) | source | plan | test |
| 6 | The time-zone lookup asks for the offset only, so no address or place comes back | README, PRIVACY, DATA-FLOWS | `check_privacy.py` (`check_timezone_lookup_asks_the_offset_only`) | source | plan | test |
| 7 | Picking a time zone, or turning the time off, stops the time-zone lookup | PRIVACY, DATA-FLOWS | `internet_requests_test.cpp`: the firmware's own network code over a network that is always up and counts what is asked: no lookup once a zone is picked, and with the time off, or turned off while running, no request of any kind | source | host | test |
| 8 | With no Wi-Fi set up the console makes no internet request at all | PRIVACY, site | `internet_requests_test.cpp`: the same counting network, two days of the main loop and every press and command that asks for the time or the zone, and nothing is asked; the same once a saved network is forgotten, which nothing then takes the console back to | source | host | test |
| 9 | The update request says nothing about the console: no version, board, player or query string, the same bytes from every Braino | README, site, About, PRIVACY, DATA-FLOWS | `check_privacy.py` (update channel is anonymous) | source | plan | test |
| 10 | The address an owner is shown for an update is built in, never read from the answer; a false answer can only show a wrong version | README, SECURITY | `check_privacy.py` (update channel is anonymous) | source | plan | test |
| 11 | The update check runs at most once a day, only with a set clock and a network, never beside a game from a card | README, PRIVACY, DATA-FLOWS | `update_gate_test.cpp`; `check_privacy.py` (`check_every_image_asks_for_updates`): every image makes the check, one with card games included | source | host, plan | test |
| 12 | Braino never updates itself: nothing is downloaded and installed, and no image has an over-the-air update | README, About, SECURITY, DATA-FLOWS | `check_privacy.py` (`check_absent_services`) | source | plan | test |
| 13 | The router is told the one fixed name `braino`, never a name made from the hardware address | README, PRIVACY, DATA-FLOWS | `check_privacy.py` (station host name is fixed) | source | plan | test |
| 14 | A Linux console's requests are IPv4 only and its DHCP request names nothing: no host name, client id or vendor | README, DATA-FLOWS | `check_privacy.py` (host network identity) | PC, RG40XX V, Pi | plan | test |
| 15 | The RG40XX V and Pi cards hold Braino and Linux only: no login, remote shell, time daemon, mDNS or IPv6, and nothing reaches out on its own | README, site, PRIVACY, DATA-FLOWS | `check_privacy.py` (Linux images stay quiet), `check_linux_images.py`; the Pi image booted by `pi_qemu_smoke.sh` | RG40XX V, Pi | plan, pi-image | test |
| 16 | No image has a Bluetooth connection service, and an ESP32 board has no web server, ESP-NOW, mDNS or Wi-Fi access point | DATA-FLOWS | `check_privacy.py` (`check_absent_services`) | source | plan | test |
| 17 | Never sent: player and profile names, answers, practice history, the Wi-Fi password or any location | README, site, About, PRIVACY | `check_privacy.py` (forbidden patterns, `check_beacon_reads_no_name`, `check_logs_name_no_network`) | source | plan | test |
| 18 | Braino reads no location on any device, though Android makes it hold the permission | README, PRIVACY, DATA-FLOWS | `check_privacy.py` (`check_no_location_is_read`: no location service anywhere but in `BrainoHear.java`, which may ask only whether location is on) | source, Android | plan | test |
| 19 | The Wi-Fi network's name and password are never written to a log or sent over the cable | README, SECURITY, PRIVACY | `check_privacy.py` (`check_logs_name_no_network`, which reads the console's replies too) | source | plan | test |
| 20 | System Info's Traffic record keeps 31 days of requests, oldest dropped, with no IP, network name or place in it, and is never sent | README, About, PRIVACY, DATA-FLOWS | `traffic_log_test.cpp`: the 31 days, the capacity, and an entry with no field to hold an address | source | host | test |
| 21 | A factory reset clears the Traffic record | README | none yet: the walk could reset the console and read the record | — | — | open |
| 22 | The battery diagnostic is held in memory only and starts over at a restart | README | none yet: `power_ledger_test.cpp` tests the analysis, not where it is kept | — | — | open |
| 23 | The crash record holds the screen, uptime and free memory, no player data, and is never sent | PRIVACY, DATA-FLOWS | none yet: a rule over the watchdog's breadcrumb struct | — | — | open |
| 24 | On Linux and Android the Wi-Fi password and the PIN are sealed on the card, and with no key the password is asked again rather than written readable | README, site, PRIVACY | By hand: write an RG40XX V card, join a network, read `nvs.txt` off the card on a computer and find no readable password | RG40XX V, Pi, Android | — | hand |
| 25 | The website sets no cookies and loads no ad trackers or third-party fonts; its only outside scripts are the install button's and the cookie-free visit counter | site, PRIVACY, SECURITY, DATA-FLOWS | none yet: a rule over the generated pages' outside addresses | — | — | open |
| 26 | Installing from the browser sends nothing about the board anywhere | site, PRIVACY, DATA-FLOWS | By hand: install with the browser's network panel open and see only the Pages site and the pinned install script | website | — | hand |
| 27 | Nothing that identifies one board, network or person is published in the source | CLAUDE.md, SECURITY | `check_identifiers.py`, the bench logs included; `wasm/sandbox/check.py`: the bench tool's own log names neither console | repository, PC | plan, walk-cards | test |
| 28 | Every file says who wrote it and under what licence | NOTICE.md, README | `check_licenses.py` | repository | plan | test |

## Bluetooth, Nearby and two consoles

| # | Promise | Said in | Proved by | Platforms | CI job | Status |
|---|---|---|---|---|---|---|
| 29 | Bluetooth is off until the administrator switches it on | README, site, PRIVACY, DATA-FLOWS | `walk_test.py`: a new console's `beacon` reads off before the setup answers anything | PC | walk, walk-cards | test |
| 30 | Nearby is a second switch, off by default, and cannot be on without the beacon | README, site, PRIVACY, DATA-FLOWS | `walk_test.py`: a new console's `nearby` reads off, and the console refuses Nearby with the beacon off | PC | walk, walk-cards | test |
| 31 | The beacon carries the console's own id and numbers only: no player name, and the names the administrator gives other consoles never reach it, so the bytes are the same named or not | README, site, PRIVACY | `check_privacy.py` (`check_beacon_reads_no_name`) | source | plan | test |
| 32 | With Nearby off the game and score fields are absent from the payload, not zero | README, DATA-FLOWS | `beacon_payload_test.cpp`: the bytes the radio is handed end at the flags with Nearby off, are the same to the byte once it is off again, and hold the game and the score, a score of nought too, while it is on | source | host | test |
| 33 | System Info shows the exact bytes on air, and what it shows and what is sent are one description | README, SECURITY | `beacon_payload_test.cpp` (what System Info reads is what the radio was handed, after every change: Nearby, a poke, an invitation, a move), `check_privacy.py` (`check_ble_screen_shows_what_is_sent`: the screen draws from those bytes and holds no others) | source | host, plan | test |
| 34 | A poke, a find and an invitation are broadcasts: every console hears them, only the one addressed acts, once | README, site, DATA-FLOWS | none yet: the same payload test, with the nonce | — | — | open |
| 35 | A move is a few small numbers; dice, money, cards and tiles are never sent, and every console checks each move it receives against its own board | README, site, PRIVACY, DATA-FLOWS | `chess_rules_test.cpp`, `go_rules_test.cpp`, `backgammon_rules_test.cpp`, `ludo_rules_test.cpp`, `mancala_rules_test.cpp`, `mosaic_rules_test.cpp`, `mirabble_rules_test.cpp`, `micropoly_rules_test.cpp`: legality and the dice from the table's seed | source | host | test |
| 36 | Consoles arriving together raise one notice, not one each | README | `nearby_arrivals_test.cpp` | source | host | test |
| 37 | Listening for other consoles is passive and sends nothing | README, DATA-FLOWS | By hand: with Nearby on and the beacon of a second console off, a BLE sniffer hears nothing from the second | ESP32, RG40XX V | — | hand |
| 38 | Naming another console is the administrator's alone | README, site | none yet: a walk step on the Nearby screen as a player | — | — | open |
| 39 | A two-console game pauses when the other goes quiet, names who it waits for, and only End game ends it | README | none yet: two PC programs over `BRAINO_BLE_LOOPBACK`, one stopped | — | — | open |
| 40 | On Android and the RG40XX V the beacon uses a made-up or private address, never the chip's own | README, DATA-FLOWS | By hand: a BLE scanner beside the console sees an address that is not the tablet's or the chip's | RG40XX V, Android | — | hand |

## The administrator, Guest and players

| # | Promise | Said in | Proved by | Platforms | CI job | Status |
|---|---|---|---|---|---|---|
| 41 | Guest stores nothing at all: no score, level, practice, saved game or game list | README, site, PRIVACY, DATA-FLOWS | `walk_test.py`: once the program has stopped, no setting and no file of Guest's slot, beside the files the players' visits wrote | PC | walk, walk-cards | test |
| 42 | A game across consoles is the console's and survives a change of player and a power cut, Guest's too | README | none yet: two PC programs over the BLE loopback, one restarted | — | — | open |
| 43 | Switching to the administrator asks the PIN, and so does the first pencil or Add Player of a visit to the picker | README, PRIVACY | `walk_test.py` (the PIN pad on the way in, on the administrator's own pencil, and on the first pencil and Add Player of each visit, by keys and by touch) | PC | walk, walk-cards | test |
| 44 | The PIN is asked every time, even of the administrator straight after typing it | README | `walk_test.py`: the administrator chooses the administrator again and is asked | PC | walk, walk-cards | test |
| 45 | Settings, Wi-Fi and System Info are the administrator's alone: no gear and no tile for anybody else | README, site, PRIVACY, DATA-FLOWS | `walk_test.py`: the gear is in the header for the administrator and nobody else | PC | walk, walk-cards | test |
| 46 | Going idle or locking ends the administrator's session, and a room playing on its phones does not keep it open | README | `walk_test.py`: after the lock screen, and after the screen saver has come up by itself, the launcher has no gear; `idle_clock_test.cpp` (what the session is counted from); `phone_guard_test.py`: phones that typed no code play for longer than the idle time over the administrator's Settings, then over a quiz | source, PC | host, walk, walk-cards | test |
| 47 | Starting up never leaves the administrator active: a remembered administrator is Guest again | README | `walk_test.py`: the walk ends as the administrator, starts the program again on the same data and finds Guest, with no gear | PC | walk, walk-cards | test |
| 48 | Only the administrator chooses which games a player sees; anybody may read the list | README, site, PRIVACY | none yet: a walk step pressing a game in a player's list as that player | — | — | open |
| 49 | The administrator's profile cannot be removed | README | `walk_test.py`: the cable's console refuses to remove it, as the screen does | PC | walk, walk-cards | test |
| 50 | The player in use cannot be removed from the cable | README | none yet: a walk step as a player, removing that player | — | — | open |
| 51 | A new PIN is typed twice and kept only if both agree | README | none yet: a walk step on Change admin PIN | — | — | open |
| 52 | A new console's PIN is 0000 until the setup's administrator chooses one | README, PRIVACY | `walk_test.py`: the setup's Keep 0000 and the PIN typed after it; `setup_flow_test.cpp` | PC | walk, host | test |
| 53 | Each player's game list is their own, keyed by the game, and a player removed takes only their own | README | `game_visibility_test.cpp` | source | host | test |
| 54 | A player's own theme and saver are the administrator's to give, Guest has none, and the screen that asks for a profile is in the console's, whoever played last | README | `player_look_test.cpp`; `walk_test.py`: after a player with a theme of their own, that screen and the lock screen over it are in the console's theme, one set over the cable meanwhile included, and a theme being picked for a player goes with the administrator's session | source, PC | host, walk, walk-cards | test |
| 55 | The lock screen is an accidental-touch guard: a hold of about a second unlocks, and it returns to the same screen | README, SECURITY | `walk_test.py` (the padlock, the hold and the screen after it), `wasm/sandbox/check.py` (a game opened over the cable stops at it) | PC | walk, walk-cards | test |
| 56 | The player picker stays open to everyone, so the administrator can always get back in | README | `walk_test.py`: Guest and the player reach Profiles from the launcher's name | PC | walk, walk-cards | test |

## The cable's console

| # | Promise | Said in | Proved by | Platforms | CI job | Status |
|---|---|---|---|---|---|---|
| 57 | `identify` and `get` say what the console is and how it is set up, and name no player | README, PRIVACY, DATA-FLOWS | `walk_test.py`: neither reply holds a player's name | PC | walk, walk-cards | test |
| 58 | Every change, and every read of a player's names or levels, needs the PIN | README, PRIVACY, DATA-FLOWS | `walk_test.py`: thirteen commands refused without `unlock`; `wasm/sandbox/check.py`: each card command, before `unlock` and after `lock` | PC | walk, walk-cards | test |
| 59 | It refuses what the screens refuse, answers `err limit` for a player or a game the storage did not take, and says whether a level was saved | README | `walk_test.py`: the administrator's removal and Nearby without the beacon; `wasm/sandbox/check.py`: a player added, renamed and removed, a level set and a game given and taken back while the storage takes no change, and everybody as they were | PC | walk, walk-cards | test |
| 60 | Three wrong PINs and the console waits 30 seconds, shared with the phones; a phone's press is judged as it reaches the screen, and an answer to a quiz played in a group reaches no PIN pad | README, SECURITY, PRIVACY | `phone_pairing_test.cpp` (the count, and a wait that ends once), `phone_guard_test.cpp` (a press is judged as it lands, and an answer lands on a game and nowhere else), `host_input_keys_test.cpp` (a phone's OKs still waiting their turn are refused one by one, and none of the console's own with them), `walk_test.py` (from the cable: the right PIN refused after three wrong), `phone_guard_test.py` (from phones: three wrong by keys, touch and typing start it for the cable too; in it no phone's PIN is taken, sent all at once, ahead of the pad, malformed or queued; the console's own controls are) | source, PC | host, walk | test |
| 61 | Every reply is one line, `ok` or `err` | README | `walk_test.py` reads every reply by that grammar, and fails when one never comes or comes inside a log line; `console_reply_test.cpp` (a reply reaches the port a line in one write) and `power_log_line_test.cpp` (the `[power]` log line is one write), so a log line from another task cannot land inside a reply | PC, source | walk, host | test |
| 62 | The bench-only card commands exist only on a bench image; a product refuses `wasm-put` and keeps no log | README | `wasm_sandbox_test.cpp`, `wasm/sandbox/check.py` | source, PC | host, walk-cards | test |

## The first-time setup

| # | Promise | Said in | Proved by | Platforms | CI job | Status |
|---|---|---|---|---|---|---|
| 63 | One question a screen, with Back, Leave setup, Skip and Next under it and a bar showing how far | README | `setup_flow_test.cpp` (Next and Back walk the same steps), `setup_footer_test.cpp` (the four stand in one row on every panel, whole and in the same places on every step), `walk_test.py` (each pressed just inside its edges on a small console held upright) | source, PC | host, walk | test |
| 64 | Every question but the administrator's PIN can be skipped, Next keeps what the screen shows and waits where there is nothing to keep yet, and the setup always ends | README | `setup_flow_test.cpp` (a step that has to be answered offers no Skip, one that can be passed by does; the two steps Next waits on), `walk_test.py` (each step's buttons on the screen; on Wi-Fi with no network neither a press on Next nor the page key goes on, and with one they do; the setup walked to its end), `walk_consoles_test.py` (a computer on Wi-Fi through its own system, with no network chosen here: Next goes on, and is dimmed while that network is away) | source, PC | host, walk | test |
| 65 | The language is asked only when the firmware carries more than one; a television is not asked which way up it is, and is drawn landscape and unflipped whatever was stored | README, site | `setup_flow_test.cpp`, `screen_orientation_test.cpp`; `walk_consoles_test.py`, started as a Raspberry Pi with Portrait and a half turn stored: no such step, no control in Settings, the cable refuses both, the launcher is landscape and what was stored is still there | source, PC | host, walk | test |
| 66 | The setup resumes where it was after a power-off | README | `setup_flow_test.cpp` (resumeAt) | source | host | test |
| 67 | Naming the consoles in the room is offered only with Nearby on, and can be skipped | README | `setup_flow_test.cpp`, `walk_test.py` (Nearby switched on, a second console named from the setup, and Home back to it) | source, PC | host, walk | test |
| 68 | A console updated with players already on it is not asked anything | README | `setup_flow_test.cpp` (atBoot), `walk_consoles_test.py` (started on the storage of a console with two players and no setup step: the player picker comes up, and its administrator is offered the tour) | source, PC | host, walk, walk-cards | test |
| 69 | Setting up again removes no player or score | README | none yet: the same, with Settings' Set up again | — | — | open |

## Games from a card

| # | Promise | Said in | Proved by | Platforms | CI job | Status |
|---|---|---|---|---|---|---|
| 70 | A card's games are the administrator's until given to a player, by name, and Guest is never given one | README, site, About, PRIVACY | `card_grant_test.cpp`, `game_sets_test.cpp` (no button of the setup that gives a set of games holds one), `walk_test.py --apps` (the administrator's launcher offers and opens it; Guest's and the player's do not, nor after Set up again's Scores and other apps), `walk_consoles_test.py --apps` (a game given one by one in a new console's first setup, on that player's launcher after it, and what About and Expansions tell the player then and once it is taken away), `wasm/sandbox/check.py` (the cable's `wasm <name>`, a splash, the lock and the look every ten seconds) | source, PC | host, walk-cards | test |
| 71 | While anybody else plays, the folders of games not given to them are not opened | README | `card_grant_test.cpp` (which folders a look may open) | source | host | test |
| 72 | A game's scores and saves are written in its own folder on the card, never on the console: they come and go with the card (on an Android tablet, row 151) | README, site, About, PRIVACY, DATA-FLOWS | `wasm/sandbox/check.py`: a game's score and slot land in its folder's saves and no key of it in `nvs.txt`; `wasm/sandbox/two_folders.py`: with one game in two folders, it saves where it was opened, ends when that folder goes and writes nothing to the other; `card_writes_test.cpp`; `card_game_test.cpp` | source, PC | walk-cards, host | test |
| 73 | A game's files are named by the console's id and a number, never a name | README, PRIVACY, DATA-FLOWS | `card_game_test.cpp` (the name of the file a player keeps on the card) | source | host | test |
| 74 | For a card game given to a player the console keeps its file's SHA-256 beside who was given it, and a released image takes no game over the cable | README, PRIVACY, DATA-FLOWS | `card_grant_test.cpp` (an approval keeps its file's hash), `wasm/sandbox/check.py` (`wasm-put` answers `err bench`) | source, PC | host, walk-cards | test |
| 75 | A card game cannot reach the internet | README, site, About, PRIVACY, DATA-FLOWS | `check_privacy.py` (card games reach no network: every linked call in `wasm/braino.h`) | source | plan | test |
| 76 | A card game cannot read a player's name, the settings, the Wi-Fi details or another game's files | README, site, About, PRIVACY, DATA-FLOWS | `check_privacy.py` (`check_card_games_read_nothing_of_the_console`): the calls linked into a game may include, ask the console for and open only what is on a list, and no name, setting, Wi-Fi detail or other game's folder is on it | source | plan | test |
| 77 | A card game draws only in its own part of the screen | README | `wasm_sandbox_test.cpp`, `wasm/sandbox/check.py` (nothing of its colour anywhere else, the top bar included) | source, PC | host, walk-cards | test |
| 78 | A card game gets a fixed amount of memory, and one that stops answering is stopped after three seconds, one that goes too deep for its stack before it can harm the console, and one that needs more memory than is free is not started; its screen is there again when the console wakes | README, DATA-FLOWS, SECURITY | `wasm/stuck/check.py` (games that loop at load, in `init()`, in a frame, copying, filling or growing memory, or drawing, are each stopped, and the console still answers; games that go too deep in calls, in a frame or in blocks are ended the same way), `wasm_guard_test.cpp`, `wasm_depth_test.cpp`, `wasm_budget_test.cpp` (the memory worked out for four games against what they were measured to take); `wasm/stuck/no_memory.py` (wasm3 with every allocation failing in turn and with every amount of memory: no crash, nothing left behind); `wasm/stuck/on_chip.py` (the same, and one long function, on the ESP32's own code in QEMU; games too big to start, one for each of the places that can say so, and what each game that plays takes; the PC build has memory for every game and refuses none); `wasm/sandbox/wake.py` (the screen after the lock and the saver, and a slow save that ends nothing), `wasm_picture_test.cpp` | PC, source | walk-cards, host | test |
| 79 | A loose `.wasm` outside a game's folder is neither listed nor played | README | `wasm_sandbox_test.cpp`, `wasm/sandbox/check.py` | source, PC | host, walk-cards | test |
| 80 | The SHA-256 a game's listing names is checked before the game runs | README, site, DATA-FLOWS | `card_game_test.cpp` (a listing with a bad hash is refused), `wasm/sandbox/check.py` (a card game whose listing names another file's checksum is refused, and cannot be given to a player) | source, PC | host, walk-cards | test |
| 81 | A card's games arrive with no restart, and taking the card out takes them away; a card changed for another is read again; a card pulled mid-game ends it with a notice, but on an ESP32 board not while the game fills the memory | README, site | By hand: put a card in a running ESP32 board and an RG40XX V, change it for another while Settings is open, open a game, pull the card. `card_look_test.cpp` holds when a board lists its card again; `braino_slots_test.cpp` runs the RG40XX V's slot script with stand-in cards, not a real slot | ESP32, RG40XX V, Android | — | hand |
| 82 | On Android only the card's `apps/` folder is read, and the Meta Portal+ and an ESP32 board with no card slot take no cards | README, PRIVACY | `android_cards_test.cpp`, `wasm_sandbox_test.cpp` (a board takes cards by its slot), `board_slots_test.cpp` (the E32R40T and the FNK0104B have theirs); `walk_consoles_test.py --apps`, started from the Portal+'s profile with a game in the folder: no Expansions, no game, and nothing about cards in the tour or About | source, Android, PC | host, walk-cards | test |
| 83 | A card with nowhere Braino may write keeps no saves, and never sends them to the console instead: a folder for them counts only on that same card | README | `card_saves_test.cpp` (a folder counts only inside its own volume), `card_writes_test.cpp` (saves apart from the game are written and read back there, nothing beside the code) | source | host | test |
| 84 | A two-console card game sends only numbered moves, on the same opt-in beacon | README, site, PRIVACY, DATA-FLOWS | none yet: a rule that the nearby host calls take numbers only | — | — | open |
| 85 | The card games build from their source, and the ready card zip is that build | README | `card-games.yml` | source | cardgames | test |
| 86 | A game given is that file, not just its name: if its `game.wasm` changes, the players it was given to lose it until the administrator gives it again; if one of its data files does, it does not start; and a listing whose SHA-256 is not its file's is not played. One more than the 32 a console remembers is refused as it is ticked | README | `card_files_test.cpp`, `card_grant_test.cpp` (an approval keeps its file's hash; a changed file is taken back, and only in the administrator's session; no file but the one the administrator ticked is ever approved, with the power cut after every write and with a storage that does not take the approvals), `wasm/sandbox/check.py` (the same on the PC build: a tick with no approval, a refused game, a folder that shares a given game's key; the 33rd game, by the cable and in Profiles; and a storage that takes no change for a while; and a game whose data file was changed, cut short or taken away), `wasm/stuck/on_chip.py` (a changed data file, on the ESP32's own code in QEMU), `nvs_writes_test.cpp` (on Linux and Android a change the card does not take is answered as one and undone), `sha256_stream_test.cpp` (the hash taken a piece at a time, as a look at the card takes it) | source, PC | host, walk-cards | test |

## Games kept, courses and levels

| # | Promise | Said in | Proved by | Platforms | CI job | Status |
|---|---|---|---|---|---|---|
| 87 | A game left in the middle is kept, for the player who left it, until another game is opened or the console is switched off; another player starts afresh; keeping it stores nothing | README, site | `kept_games_test.cpp` | source | host | test |
| 88 | Time away does not count: a countdown stops while the game is off screen, asleep or locked | README | none yet: a test of `Game::movedOn()` against a deadline | — | — | open |
| 89 | New game on the Carry on? question starts the score again and keeps the level | README | none yet: a walk step in Math | — | — | open |
| 90 | A right answer climbs one, a miss slips two, two right in three holds a player where they are | README, site | `course_test.cpp` (the ladder) | source | host | test |
| 91 | Every question in a level comes up once before any repeats, and a missed one returns three questions later | README, site | `course_test.cpp` (the deck) | source | host | test |
| 92 | A level too big to deal draws at random and never repeats within ten | README | `course_test.cpp`, `math_course_test.cpp` | source | host | test |
| 93 | The wrong answers offered are the mistakes players make, never a second right answer, and every question fits where it is drawn | README | `math_course_test.cpp`, `multiplication_course_test.cpp`, `counting_course_test.cpp`, `fractions_course_test.cpp`, `percent_course_test.cpp`, `roman_course_test.cpp`, `money_course_test.cpp`, `time_course_test.cpp`, `calendar_course_test.cpp`, `number_line_course_test.cpp`, `shape_arith_course_test.cpp`, `shapes_course_test.cpp`, `fingers_course_test.cpp`, `color_mix_course_test.cpp`, `odd_one_course_test.cpp`, `sort_course_test.cpp`, `memory_course_test.cpp`, `cinnamon_course_test.cpp`, `flag_course_test.cpp`, `state_image_course_test.cpp`, `states_course_test.cpp`, `space_course_test.cpp`, `gre_course_test.cpp`, `elements_course_test.cpp`, `tracing_course_test.cpp`, `animals_course_test.cpp`, `body_systems_course_test.cpp`, `botany_course_test.cpp`, `circuits_course_test.cpp`, `crossword_course_test.cpp`, `humanbody_course_test.cpp`, `pencil_math_course_test.cpp`, `spanish_course_test.cpp`, `word_search_course_test.cpp` | source | host | test |
| 94 | A player's level in each game is kept between visits, and one player's never moves another's | README, site | none yet: a walk step setting a level with `level` as one player and reading it as another | — | — | open |
| 95 | A step up is celebrated and a step down says nothing | README, site | none yet: the screens' cue on a ladder move | — | — | open |
| 96 | The Scores app's practice history is kept thirty days, per player | README, PRIVACY, DATA-FLOWS | `practice_log_test.cpp` | source | host | test |
| 97 | Players' scores and levels survive a firmware update and a card update | README, site | By hand: update a board from the installer without Erase, and an RG40XX V and a Pi with their update zip; the players are still there. The Pi's script is also run by a test (154) | ESP32, RG40XX V, Pi | — | hand |

## Phones and the console's own network

| # | Promise | Said in | Proved by | Platforms | CI job | Status |
|---|---|---|---|---|---|---|
| 98 | The phone page is served only by a console with an HDMI socket; no ESP32 board serves one | README, site, PRIVACY, DATA-FLOWS | `check_privacy.py` (`check_absent_services`: no web server under `src/`), `compatibility_test.cpp` | source | plan, host | test |
| 99 | The page answers phones on a private network only and loads nothing from the internet | README, site, PRIVACY, DATA-FLOWS | `phone_room_test.cpp` (which addresses are answered), `check_privacy.py` (the phone page answers the room), `check_phone_page.py` | PC, RG40XX V, Pi | host, plan | test |
| 100 | A phone must type the four-digit code before it is the remote; until then its keys, typing and touch pad are ignored, and all it can press is an answer to a quiz played in a group: one of four equal buttons in two rows while a game is on the screen, and nothing on any other screen | README, PRIVACY, DATA-FLOWS, SECURITY | `phone_guard_test.cpp` (which messages are the remote's, which screens take an answer), `phone_guard_test.py` (a phone without the code sends all of them, and answers, on the setup, the players' screens, Settings, every system app and launcher page, and nothing changes; in a quiz its answer does) | source, PC | host, walk | test |
| 101 | The code is new at each start, the administrator can make a new one, and every phone then types it again | README, PRIVACY, DATA-FLOWS, SECURITY | `phone_pairing_test.cpp` (a new code forgets every key) | source | host | test |
| 102 | Three wrong codes and no phone may try for 30 seconds | README, PRIVACY, DATA-FLOWS, SECURITY | `phone_pairing_test.cpp` | source | host | test |
| 103 | The code is never stored and never written to a log | README, About, PRIVACY, DATA-FLOWS, SECURITY | `check_privacy.py` (`check_pairing_code_kept_in_memory`) | source | plan | test |
| 104 | A paired phone presses only what a remote can, so the PIN still guards what it guards | PRIVACY, DATA-FLOWS | `walk_test.py`: the whole walk is a phone's remote, and it types the PIN at every gate; `check_phone_page.py`: the small remote under a group game is on a paired phone alone, and lets a held key go when the question changes | PC | walk | test |
| 105 | The page listens only once the phone button or the Group games tile is pressed and stops after ten minutes with no phone; a television console listens from start-up | README, site, PRIVACY, DATA-FLOWS | `phone_idle_test.cpp` holds the ten minutes, whatever is on the screen; none yet for what makes it listen, nor that `HostPhones` goes by that rule | — | — | open |
| 106 | A television console with no network makes its own, as it starts or when the one it was on goes, gives it up once on Wi-Fi, and a console without HDMI never makes one | README, PRIVACY, DATA-FLOWS | `hotspot_policy_test.cpp` (and when a station has lost its network), `own_network_join_test.cpp` (the files that share the radio, run over programs that pretend to be it), `phone_guard_test.py` (the network gone while the console is on, over such a radio: its own is made and the card comes up) | source, PC | host, walk | test |
| 107 | Its own network is WPA2, its name and password fresh at each start, shown on the television and kept nowhere; it forwards nothing and answers every name with the console | README, PRIVACY, DATA-FLOWS | `check_privacy.py` (the hotspot keeps its password; Linux images stay quiet), `hotspot_policy_test.cpp` | RG40XX V, Pi | plan, host | test |
| 108 | A name given to join a group game is held in memory only, and gone about a minute after its phone leaves the page, or ten after one that only fell asleep or went out of range; a page opened again before that has the same seat | README, site, PRIVACY, DATA-FLOWS | `party_room_test.cpp` (seats and names; a name that is none takes nobody's seat), `party_stage_test.cpp` (somebody new in a seat has none of its last player's points), `check_phone_page.py` (a page that was out of sight and heard nothing opens a new line and asks for its seat), `phone_guard_test.py` (a phone back on a new connection keeps its seat and the lead when the console finds the old one dead; a leading phone that goes silent hands the lead on within half a minute, and has its seat and the lead again when it is back) | source, PC | host, walk | test |
| 109 | Group games: up to eight players, the first phone leads, all on the television; their tile is the first on the home screen, says how to join and goes on to the games by itself | README, site | `party_room_test.cpp`, `party_rules_test.cpp`, `party_quiz_test.cpp`, `party_screen_test.cpp`, `party_stage_test.cpp` (with two players Draw and guess goes on in turns until it is ended, ending it by End or Back shows the scores with the drawer paid, and one player left alone waits for another; every other game asks two players all its questions; every game's instructions whole in every language; the clock covers nothing, and only it is painted again each second; a question is announced before it is asked; how to join, whole in every language, each step ticked as it happens), `setup_flow_test.cpp` (the tour shows the tile where there is one), `check_phone_page.py` (the phones show the same clock), `walk_test.py` (eight phones play every group game; `party_tile()`: the tile) | source, PC | host, walk | test |
| 110 | About's phones page appears only where phones can join, and its page about games from a card only where cards are taken; its Wi-Fi and time-zone lines say what this console's Wi-Fi is used for | README, About | `about_pages_test.cpp` (every answer), `about_fit_test.py` (the page counts of three kinds of console) | source, PC | host, walk-cards | test |
| 111 | The Raspberry Pi needs only a TV remote, a keyboard or a gamepad, and a phone with the console's code, which is on the television from the start until a phone has used it or something is pressed, with the console kept awake for it for up to half an hour | README, site, PRIVACY, DATA-FLOWS, SECURITY | `walk_test.py` (every screen reached by a remote's keys), `host_controls_test.cpp`, `party_screen_test.cpp` (how long each join card stays, and how long the one at start keeps the console awake), `phone_guard_test.py` (the one at start is still up, on a console still awake, once the idle time and the time to sleep have both passed; once a phone types the code it goes, and the console goes idle again; one asked for is worked with the console's own keys), `host_input_keys_test.cpp` (which of its keys are the card's) | source, PC | walk, host | test |

## Languages, themes and how it looks

| # | Promise | Said in | Proved by | Platforms | CI job | Status |
|---|---|---|---|---|---|---|
| 112 | Every system screen in English, Spanish, French, Hindi, Russian and Portuguese, every string translated | README, site | `check_lang.py` (each string there and within its width, and each page of the tour within its card), `tour_card_test.cpp` (a card that long is clear of what it points at), `tile_text_test.cpp` (a launcher tile's title and subtitle inside its frame, in each language's line heights, on every panel, landscape and upright), `lang_text_test.cpp` | source | plan, host | test |
| 113 | About keeps every line inside its panel and off its buttons, and cuts no sentence, in all six languages, on the small panel and the large | README | `about_fit_test.py`: every About screen at 320x240 and 480x320 in each language, to the last one, as a Linux console, an ESP32 board and a tablet that takes no cards, on the PC build with the boards' fonts, fails on a line on a control, under the outline or over other words, and on a line of words shortened to fit. The Attaky Core's page about its modules is in no PC build and is not turned | PC | walk-cards | test |
| 114 | The games are translated on the Linux consoles and Android, and stay English on the ESP32 boards except names and opening cards | README, site | `check_lang.py`, `party_lang_test.cpp`, `byte_format_test.cpp` (on Android 7 as well: every translated format comes out as glibc formats it, never empty) | source | plan, host | test |
| 115 | The launcher sorts by name in the console's language, and its rail and search follow | README, site | `letter_rail_test.cpp`, `game_search_test.cpp` | source | host | test |
| 116 | Changing the language takes effect at once, with no restart | README | none yet in CI: `walk_test.py --language` walks in a language set over the cable, and no job runs it | — | — | open |
| 117 | Every theme's colours meet the contrast floors, and every screen measures the ink of its coloured words and answer buttons | README | `check_contrast.py` (the palettes, and the source of every screen) | source | plan | test |
| 118 | Colour-safe differs in lightness as well as colour, checked through three kinds of colour vision | README | `check_contrast.py` | source | plan | test |
| 119 | Every screen follows the chosen theme; nothing keeps a colour of its own | README, site | By hand: `gen_screens.py --themes` and look at every sheet | source | — | hand |
| 120 | The selector can be seen on every control, in every theme | README | `ring_colour_test.cpp`, `ring_spans_test.cpp` | source | host | test |
| 121 | Cinnamon flashes under three times a second, and only the pad that changed | README | `cinnamon_course_test.cpp` | source | host | test |
| 122 | The volume is capped for hearing on each board | README | By hand: the loudest setting measured on each board with a sound meter | ESP32 | — | hand |

## Every control, every device

| # | Promise | Said in | Proved by | Platforms | CI job | Status |
|---|---|---|---|---|---|---|
| 123 | On a console with keys, or a phone's remote, every control on every screen can be reached and pressed | README | `walk_test.py`, `focus_math_test.cpp`, `mode_cards_test.cpp` (every card that asks how to play, whichever way was played last, and in Hindi no line of a card on another), `stops_test.cpp` (a board's squares follow their game's own rule at every panel width), `letter_rail_test.cpp` (every letter beside the launcher's tiles, for any number of them on any panel), `host_controls_test.cpp`, `host_frame_taps_test.cpp` and `host_input_keys_test.cpp` (in a slow frame, no arrow steps twice, and OK, Home and a page key are each one press in the order they were made, OK among the arrows too), `phone_press_test.cpp` (nor is a letter, a tap or an answer from a phone lost or joined to the next), `phone_guard_test.py` (a PIN, a name, quick taps and answers sent to a slow console all at once) | PC, source | walk, host | test |
| 124 | Swiping turns the launcher's pages on a touch screen, and never presses a game's own Prev or Next | README | `host_swipe_test.cpp`, `host_input_keys_test.cpp` | source | host | test |
| 125 | A game a console does not play well keeps a dimmed tile, in black, white and grey, that says why | README, site | `game_needs_test.cpp`, `compatibility_test.cpp`, `grey_tile_test.cpp`, `check_contrast.py`, `check_game_libs.py`; `walk_consoles_test.py` (Maze on the Raspberry Pi: no pixel of its tile has a colour, the selector leaves nothing on it, and the table, its two headings and the answers) | source | host, plan, walk, walk-cards | test |
| 126 | A notice covers no button on any screen, and leaves the screen as it was when it goes | README | `notice_place_test.cpp`: the home screen, each page of Profiles and the setup, on every panel size, both ways up. `walk_test.py` raises one on each screen with no top bar at 320x240 and compares the pictures before and after, and a player's Back works after one was left in a top bar. By hand, `notice "<words>"` over the cable in a game | source, PC | host, walk, walk-cards | test |
| 127 | Nothing becomes reachable only through the BOOT key | README, About | By hand: every screen on a board, by touch alone | ESP32 | — | hand |
| 128 | Asleep, the processor slows to 80 MHz and Wi-Fi rests after five minutes, and Bluetooth stays as it was | README | By hand: the E32R40T's current overnight, with the Power tab's ledger | ESP32 | — | hand |
| 129 | The watchdog restarts a console whose loop stalls past twelve seconds, and the breadcrumb says where it was | README, SECURITY | By hand: `pio run -e app` with a stall forced on the bench | ESP32 | — | hand |
| 130 | Every sound is made by the synthesiser; there is no audio file | README | none yet: a rule that no sound file is in the tree; `audio_synth_test.cpp` tests the synthesiser itself | — | — | open |
| 131 | The firmware allocates nothing at run time, but a card game's runtime while a game is open | SECURITY | `check_frame_rules.py` | source | plan | test |

## Boards, releases and the installer

| # | Promise | Said in | Proved by | Platforms | CI job | Status |
|---|---|---|---|---|---|---|
| 132 | A board Braino cannot support fails to build, naming what it lacks | README | `check_boards.py`, the `static_assert`s in `BoardConfig.h` | ESP32 | plan, build | test |
| 133 | Every supported board can be installed from the web installer | README, site | `check_boards.py`, `check_docs.py`; the site built by `gen_site.py` | ESP32 | plan, pages | test |
| 134 | Older releases can be installed, as the exact files published | README, site | `check_docs.py` (the workflow, the selector and the cache stay joined) | website | plan, pages | test |
| 135 | No console is ever offered an experimental build as an update | README, site | `envs.py` (an experimental image carries its flag), `check_release_gate.py` | ESP32 | plan | test |
| 136 | Nothing is published until every build and check has passed, none of them switched off, cards first and the site last | README | `check_release_gate.py`, `check_release_run.py` | CI | plan | test |
| 137 | The version says which device it is for after the `+`, and the update check uses the plain version | README | `check_docs.py` | source | plan | test |
| 138 | Code made for the Attaky Core is in no other image | README | `check_platforms.py --elf` | ESP32 | build | test |
| 139 | One `src/` for every platform, with an implementation of each interface per platform | README, site | `check_platforms.py`, `check_linux_images.py` | source | plan | test |
| 140 | The Pi image boots and Braino answers with that image's version | README, site | `pi_qemu_smoke.sh`; that a crash there is seen, `pi_crash_test.py` | Pi | pi-image | test |
| 141 | The RG40XX V card starts straight into Braino and is nothing but Braino; the original card restores the handheld | README, site | By hand: boot the card, then the handheld's own card | RG40XX V | card-image | hand |
| 142 | On Android, Home and Back lead to Braino and sleep is the tablet's | site | By hand: on the Tab A and the Portal+ | Android | android | hand |
| 143 | Android compiles for both processors, from the same `src/` | README, site | `android.yml` | Android | android | test |
| 144 | Installing over a board keeps its players unless Erase device is ticked | README, site | By hand: install over a board with players, with and without Erase | ESP32 | — | hand |
| 145 | Reset device erases every player, score and setting and restarts | README, PRIVACY, DATA-FLOWS | `walk_test.py`: Reset device pressed twice; the program starts again at the first-time setup, with no player, no player's file or setting, and the settings changed before it back as new. `internet_requests_test.cpp`: on a board the flash they were in is erased, all but the crash record. `erased_on_card_test.cpp`: in a data folder every copy of the settings and of a practice file that was replaced or deleted is zeros on the card, after every change, and a power cut at any step leaves the old file or the new one; `phone_guard_test.py` reads the old files after Forget and after Reset device | PC, source | walk, walk-cards, host | test |
| 146 | About's version, game count, board and radio state come from the firmware, and the README's counts and figures are the build's | README, CLAUDE.md | `check_docs.py`, `check_catalog.py`, `check_about.py` | source | plan | test |
| 147 | Every game states its own version, which its opening card and About's list show, and docs/GAME-VERSIONS.md says what each version changed; a game from a card states one in its `game.txt` or none | CLAUDE.md, docs/GAME-VERSIONS.md | `check_catalog.py` (a listing with no version, or one the table has no row for, fails); `card_game_test.cpp` (`version = N` read, 0 and 256 refused) | source | plan, host | test |
| 148 | The credits name every library the images carry, and what the ESP32's platform brings into each image; the licence files that go with them hold every text kept for it in full | README, NOTICE.md | `check_credits.py`, and `check_credits.py --map` on each image | source, ESP32 | plan, build | test |
| 149 | A new game or app is not released without its automated tests: a host test that names it and a play of it by keys and by touch; the ones from before the rule are a list that may only shrink | CLAUDE.md, AGENTS.md | `check_game_tests.py`, `check_release_gate.py` (the release's checks run it) | source | plan | test |

## Group games and the idle time

| # | Promise | Said in | Proved by | Platforms | CI job | Status |
|---|---|---|---|---|---|---|
| 150 | Answering in a group game, a paired phone's keys and any press of the console's own, an arrow or a push of a stick too, keep the console awake; a phone that only opens the page, joins or types a code does not | README | `phone_activity_test.cpp` (which messages count), `idle_clock_test.cpp` (what the idle time is counted from), `host_input_keys_test.cpp` (a stick pushed over counts, one that drifts does not), `phone_guard_test.py`: for longer than the idle time a room plays, and then only the console's arrows are pressed, and no saver, sleep or lock screen comes | source, PC | host, walk | test |

## Game cards in real slots

What only a real card in a real console shows. The rules behind each are
tested under "Games from a card".

| # | Promise | Said in | Proved by | Platforms | CI job | Status |
|---|---|---|---|---|---|---|
| 151 | On an Android tablet a card game's saves go to Braino's own folder on that same card | README, site, PRIVACY, DATA-FLOWS | By hand: on the Tab A, play a game from a card, start Braino again and find its best in Scores | Android | — | hand |
| 152 | What a game stored is on the card when the card is pulled, or a Pi is unplugged, a moment later | README | By hand: beat a best, pull the RG40XX V's second card or the Pi's power at once, and read the card in another console. `card_writes_test.cpp` holds the order of the writes | RG40XX V, Pi | — | hand |
| 153 | A Raspberry Pi reads a FAT32 or exFAT card in a USB reader, or a stick, as it starts | README, site | By hand: start a Pi with the card in a reader, and with a stick. QEMU's Pi has no USB storage in `pi_qemu_smoke.sh` | Pi | — | hand |
| 154 | On an ESP32 board Wi-Fi is off while a game from a card is open, and on again once it closes, whatever covered the game meanwhile | README, About | `wifi_rest_test.cpp`: every order of screen saver, sleep and a game that failed, up to six | source | host | test |
| 155 | The card updater people double-click in Windows leaves a Raspberry Pi card's players' partition as it was, byte for byte, and refuses a wrong checksum, the other board's update, a card that is not Braino's and a card laid out another way, writing nothing; the card written is the one chosen from the list by its number, only a Braino card has a number (a card with another Linux for the RG40XX V has none), and nothing is written without a yes, asked after the version is named; the PC's own disks are never listed and are refused when named, and without administrator rights no Raspberry Pi card is written | README | `pi_update_test.py` (made-up card images; not a card in a reader) | Pi | card-update | test |

## Finishing a release

`check_release_run.py` runs `publish`'s own steps against a stand-in for
GitHub. GitHub itself, and its runners, are tried by a release alone.

| # | Promise | Said in | Proved by | Platforms | CI job | Status |
|---|---|---|---|---|---|---|
| 156 | A release that stopped part-way is finished whole by starting it again by hand, a draft of it included; a file that does not match its checksum stops it before anything is public | CLAUDE.md, CONTRIBUTING.md | `check_release_run.py`, `check_release_gate.py` | CI | plan | test |
| 157 | A release carries the game maker's installers when the one switch says so, and otherwise no file, checksum or word of them, and the website no page, link or word | README, CLAUDE.md | `check_release_run.py` and `check_docs.py` (both ways), `check_release_gate.py` | CI | plan | test |
| 158 | The licences of the libraries in the images are beside the images, in a release and on the site | README, NOTICE.md | `check_release_gate.py` (the release), `check_docs.py` (the site) | CI | plan | test |

## Emulators and test builds

| # | Promise | Said in | Proved by | Platforms | CI job | Status |
|---|---|---|---|---|---|---|
| 159 | Every ESP32 image is started in an emulator before a release, and every game and system app is opened there on an emulated panel | README | `esp32_qemu.py`: each image as far as its app's first line, then `env:qemu` until Braino answers `identify`, and every tile opened and photographed. Not the panel's own timing, resistive touch, sound, the radios, the card or the battery; `check_release_gate.py` (no release without it) | ESP32 | esp32-qemu, plan | test |
| 160 | No console can be given a fixed pairing code: the variable that fixes it is read only in a test build, which no image is | SECURITY | `check_privacy.py` (`check_test_variables_need_a_test_build`) | source | plan | test |

## Questions that do not need colour

| # | Promise | Said in | Proved by | Platforms | CI job | Status |
|---|---|---|---|---|---|---|
| 161 | Every level of Odd One can be answered without colour: an odd card that differs only by colour has a hole in it too, on a screen without colour and in the Colour-safe theme | README | `odd_one_course_test.cpp` (every card dealt, seen as each screen and theme draws it) | source | host | test |

## Word Search

| # | Promise | Said in | Proved by | Platforms | CI job | Status |
|---|---|---|---|---|---|---|
| 162 | Word Search, two players: a word marked exactly is its finder's point, one with extra letters goes to the other player, a line with no word scores nobody, two each is a draw, and four words fit at every level | README | `word_search_turns_test.cpp` | source | host | test |
| 163 | Word Search scratches a picture of its own free in each box of a found word: all 159 are drawn, no two alike in the smallest box, each pixel is uncovered once, nothing else of the grid is painted over, a frame never costs more than one stroke, and a press on another letter brings the letters back and marks that letter | README | `word_search_pictures_test.cpp`, `walk_test.py` | source, PC | host, walk, walk-cards | test |
| 164 | Word Search with no list counts any real word of three letters or more a player marks, whichever way it reads, and each only once, and shows from the start how many are hidden: an empty line for each, which a found one fills and a word nobody hid does not | README | `word_search_no_list_test.cpp`, `walk_test.py` | source, PC | host, walk, walk-cards | test |
| 165 | With a remote, each screen comes up with the selector on the button that goes on, and the setup takes no more than a few presses over what it took when this was written | README | `host_input_keys_test.cpp` (after a key the ring is on the control a screen names as it comes up, OK held is not carried into the next screen, an arrow pressed as the control is named is kept, and after a finger nothing comes up by itself), `walk_consoles_test.py` (the setup, gone through by its own button on each start, within `SETUP_PRESSES`), `walk_test.py` (`check_named_tile()`: after a game opened from the search, OK on the launcher's Next turns page after page and never opens that game) | source, PC | host, walk | test |
| 166 | A search that finds one game opens it by the remote's keys, and one that finds nothing leaves only the keypad | README | `walk_test.py` (`check_search_by_keys()`: Vepoly typed and opened by keys, then QXZ, with no stop beside the keypad) | PC | walk | test |
| 167 | With a remote, a game comes up with the ring on what plays it, never on a control that changes what is kept: an OK too many after the splash leaves a quiz's level as it was | README | `walk_test.py` (`check_ring_on_answers()`: Flags, State Flags, State Maps, US States, Calendar, Tic-Tac-Toe, Mancala and Cursive opened by keys) | PC | walk | test |
| 168 | With a remote, OK on a game's opening card starts the game, and does not press the game as well | README | `walk_test.py` (`check_splash_by_keys()`: every game opened by keys, OK on its card; Tic-Tac-Toe has no square played) | PC | walk | test |
| 169 | With a remote, the ring stays on the board while the computer plays, and an OK there does nothing | README | `walk_test.py` (`check_ring_while_computer_plays()`: Mancala by keys, OK while the computer sows) | PC | walk | test |

## The Android window

| # | Promise | Said in | Proved by | Platforms | CI job | Status |
|---|---|---|---|---|---|---|
| 170 | On Android the picture is never wrapped round or stretched, whichever way the tablet was held as Braino started: the window is measured again when it changes, and a panel that does not fit it is shown smaller and whole | CLAUDE.md | `android_window_fit_test.cpp`: the Tab A turned and started upright, the Portal+, phones with on-screen buttons and a camera cutout, every window from 16 to 4000 pixels a side, and a touch mapped back to the panel; on the device, by starting the Tab A upright | source, Android | host | test |
| 171 | On Android the layout comes down until its short side is 320 where the screen allows, 512x384 on the Galaxy Tab A and 640x360 on the Portal+, so the launcher held upright is three tiles across | CLAUDE.md, `host/android/CLAUDE.md` | `android_window_fit_test.cpp`: both devices with the step down and without it, and the step on a 4K window, 1280x720, 800x480 and one shorter than 320; on the device, by looking at the launcher upright | source, Android | host | test |
| 172 | On an Android tablet a game's help, question and answers are one family of sizes: on a canvas stretched by a fraction the larger sizes grow less with it, never under their whole size and no size more than the canvas, and grown words are centred in their buttons; on every other platform text grows and sits exactly as before | `src/ui/CLAUDE.md`, `host/android/CLAUDE.md` | `type_zoom_test.cpp`: every role at the fill's zoom where each share is all of it, the tablets' shares on the Tab A, no share above all of the growth (so a line is never drawn wider than it was measured), a fill a little over 1x, a panel of bitmap fonts, and the PC build's own answer; on the device, by looking at the quizzes on the Tab A | source, Android | host | test |

## A console that is looked for

| # | Promise | Said in | Proved by | Platforms | CI job | Status |
|---|---|---|---|---|---|---|
| 173 | A sleeping console that another one looks for lights its screen once, keeps it lit for the twenty seconds it rings and goes back to sleep if nobody picks it up; muted, it rings all the same and is muted again | README | `walk_test.py`: a second console is looked for with Find, with the lock screen and without it, and every time its panel goes on or off is counted | PC | walk, walk-cards | test |

## The home screen's header

| # | Promise | Said in | Proved by | Platforms | CI job | Status |
|---|---|---|---|---|---|---|
| 174 | The player's name in the home screen's header is a button for the list of players, and the whole name is always in it, on every panel | README | `launcher_header_test.cpp`: the button for names of one to nine letters, narrow and wide, at every one of those widths and with every set of controls, each in the button's middle; that a press opens the players' screen, `walk_test.py`, which changes player by it with the keys | source, PC | host, walk, walk-cards | test |
| 175 | While the beacon is on, every player sees this console's own tag in the home screen's header, on every panel, and it covers nothing there | README | `header_layout_test.cpp`: the ID beside the name from 480 wide and above it below, covering nothing, for every set of signs; `launcher_header_test.cpp`: the header laid out at every width from 240 to 640, both ways up, for the administrator and a player, with and without a battery, phones, a rotation lock and a card slot, the brand clear and each press, the d-pad selector's too, going to the control it is inside; `launcher_header_silent_test.cpp`: the same with no sound | source | host | test |

## Leaving and joining Wi-Fi

| # | Promise | Said in | Proved by | Platforms | CI job | Status |
|---|---|---|---|---|---|---|
| 176 | Forget and Reset device take a console off its Wi-Fi network at once, and what joined it for the console keeps nothing of it; a computer's own network is left alone | README, PRIVACY, DATA-FLOWS | `own_network_join_test.cpp` (the card images), `internet_requests_test.cpp` (a board, with the copy an old release left in the chip's own storage), `phone_guard_test.py` | source, PC | host, walk | test |
| 177 | The setup's Wi-Fi step says whether the console is connected, and a network chosen there is joined and saved though its screen is left first | README | `internet_requests_test.cpp`, `phone_guard_test.py` | source, PC | host, walk | test |

## A new console's sound and brightness

| # | Promise | Said in | Proved by | Platforms | CI job | Status |
|---|---|---|---|---|---|---|
| 178 | A new console starts at medium sound and medium brightness, and stays there when the two questions are passed by or the setup is left; one that is in use and updated, or set up again, keeps the levels it has; under a television the brightness is whole | README | `start_levels_test.cpp` (which console is new, and the middle of every board's slider), `android_volume_test.cpp` (the medium reaches the tablet's own volume), `walk_test.py` (as it starts, after Next, after Skip and Leave setup, in Set up again and after Reset device), `walk_consoles_test.py` (a Raspberry Pi, and a console in use) | source, PC | host, walk, walk-cards | test |

## The signs in every header

| # | Promise | Said in | Proved by | Platforms | CI job | Status |
|---|---|---|---|---|---|---|
| 179 | The signs in a header are one height, one line and the theme's own ink, and each says its state by its shape; the one colour is a low battery's red, and a low battery has a shape of its own as well | README | `header_signs_test.cpp`: the drawn pixels of every sign in every state; `check_contrast.py`: the ink, what is not lit and the low battery on every ground a header has, in every theme | source | host, plan | test |

## The way to the next level

| # | Promise | Said in | Proved by | Platforms | CI job | Status |
|---|---|---|---|---|---|---|
| 180 | Every game with levels shows how far the next one is: a dot for each step in hand, all six on a step up, and neither the row nor its words cut short | README | `level_goal_test.cpp` (how many are full, how many more it says, and what is drawn in a room of every width), `check_game_libs.py` (no game with a level forgets it) | source | host, checks | test |

## Choose your profile

| # | Promise | Said in | Proved by | Platforms | CI job | Status |
|---|---|---|---|---|---|---|
| 181 | The first time Guest is chosen after a start, the console says that Guest's scores are not saved, and only then | README | `walk_test.py`: the note is up the first time Guest is chosen, and never after another player or a second time | PC | walk, walk-cards | test |
| 182 | Choose your profile shows each player as a bubble with their first letter and their name below, told apart by the letter and the name as well as by colour, and seen in every theme; the mark leads, and the players stand centred under it as a group | README | `player_bubbles_test.cpp`: on every panel, both ways up, for every count of places and in a player's look and the administrator's, no bubble, name, pencil or administrator's sign touches another or the panel's edge, the mark is wider than two bubbles and clear of the signs, the rows are the ones chosen, the group is centred across and stands in the middle lying and two fifths down upright, a pencil is plainly nearer its own bubble than the next, and the copyright is clear of the battery and Done; in every theme a bubble is 3:1 on the ground and its letter 4.5:1 on it. `header_signs_test.cpp`: the administrator's sign is not the padlock that turns the screen off, and the pencil shows a point, a body and a rubber at every size | source | host | test |

## Settings' sliders on a tablet

| # | Promise | Said in | Proved by | Platforms | CI job | Status |
|---|---|---|---|---|---|---|
| 183 | On Android the volume slider is the tablet's media volume in both directions: every step of the tablet's own is reached from the slider, a level set on the tablet comes back as the slider shows it, and the slider's ends are the tablet's ends | `host/android/CLAUDE.md` | `system_levels_test.cpp`: the Tab A's 15 steps and others, from 1 to 100, every round trip both ways, and the ends | source, Android | host | test |
| 184 | On Android, where the tablet keeps its own brightness or volume beside Braino's, Settings says so in words where the slider's caption is, and what would make the slider the tablet's | `host/android/CLAUDE.md` | By hand: on a tablet without Modify system settings, open Settings' Device tab and read the brightness caption; give the permission and read it again | Android | — | hand |
| 185 | The brightness and the volume, in Settings and the first-time setup, are set by a minus and a plus whose every press is one step of 10, ending exactly at each end, which held down goes on a step at a time; each step is applied at once and the level is stored once: a second after the presses stop, when a held button is let go, and when the screen is left, the console goes idle or locks, or the program ends; the keys and the serial console store at once, and Reset device stores nothing a press owed | `src/hal/LevelSlide.h` | `level_slide_test.cpp`: the steps over every range, quick presses, a hold and its repeat, a hold to the end, every way out, a level set between presses, an erase, the clock going round; `walk_test.py`: the minus and the plus step a level, and one arrow leads from one to the other and back, on both Settings tabs and both setup steps, lying and upright | source, Linux | host, walk | test |

## Keeping a tablet on Braino

| # | Promise | Said in | Proved by | Platforms | CI job | Status |
|---|---|---|---|---|---|---|
| 186 | Keeping the tablet on Braino is asked only where the platform can pin the screen, after Nearby, and can be skipped | docs/ANDROID-KIOSK.md | `setup_flow_test.cpp` (testKiosk: asked only with the platform's yes, in its place, resumed while it still applies) | source | host | test |
| 187 | On an Android tablet a Yes pins Braino at every start with Android's own question, Settings turns it off, and as the device owner Braino locks the screen with no question and gives the tablet back from Settings | docs/ANDROID-KIOSK.md | By hand: a tablet pinned from the setup, restarted, unpinned from Settings; a reset tablet made device owner over `adb`, then given back | Android | — | hand |

## Answers in their buttons

| # | Promise | Said in | Proved by | Platforms | CI job | Status |
|---|---|---|---|---|---|---|
| 188 | An answer is never cut short in its button, in any language: too long for a line, it goes onto two, and only then into the smaller letters | README | `answers_whole_test.cpp`: every answer each quiz's course can deal, and its translations, laid into that game's own button with the boards' glyph widths by the one rule `Ui::drawButton()` follows (`src/ui/ButtonText.h`) | source | host | test |
| 189 | Only the administrator changes a player: for a player or Guest the picker has no pencil and no Add Player, and nothing opens where they stand; the administrator's PIN is good for one visit, and every rename, new player, game's tick, removal and theme asks for it again | README | `picker_edit_test.cpp` (the rule, and that each of those doors asks it), `walk_test.py` (no pencil or Add Player for Ann or Guest, by keys and by touch; the PIN once a visit), `phone_guard_test.py` (editing: a paired phone's keys and touch reach the PIN pad or nothing) | source, PC | host, walk | test |

## The launcher's writing

| 190 | A game's name on the launcher is always a step of the type scale above its subtitle -- 26px over 16px or 16px over 8px, never one size -- on every panel, both ways up, in every language | CHANGELOG (issue 193), `CLAUDE.md` | `tile_text_test.cpp` (every pair a step apart; `choosePair()` gives the largest that fits for every pattern of fits, and on every panel, way up and language never two alike) | source | host | test |

## Elements' chart

| # | Promise | Said in | Proved by | Platforms | CI job | Status |
|---|---|---|---|---|---|---|
| 191 | On Elements' Explore a line goes round each family's area, every gas has a folded corner and every liquid waves along its foot, told apart by shape and not by colour, seen in every theme, lit and dimmed | README | `element_atom_test.cpp` (the line on every side where another family or nobody is, on no other, and closed at every corner; eleven gases and two liquids; both marks on every size of square, clear of the symbol), `check_contrast.py` (the line beside every family dimmed, the marks on each family's tint, lit and dimmed), `walk_test.py` (a square picked and left is as it was, its mark and its family's line with it) | source, PC | host, plan, walk, walk-cards | test |
| 192 | Settings' Set up again asks the administrator's PIN as it opens, 0000 as well, and its Close goes back to Settings; Change admin PIN asks the present PIN before the new one; Reset device's Tap to ERASE asks it before anything is erased | README, PRIVACY | `setup_flow_test.cpp` (Set up again always asks), `walk_test.py` (admin_doors: the pad as it opens, a wrong PIN refused, Close back to Settings, and two wrong present PINs change nothing, by keys and by touch; reset_device: a wrong PIN after Tap to ERASE erases nothing), `phone_guard_test.py` (editing: neither opens past its PIN from a phone) | source, PC | host, walk | test |
| 193 | The home screen's signs stand in straight columns from the right edge, two rows that differ by one at most, one gap between every two, the time over the battery second from the right (with no battery: the time beside the check, the rows split nearest in width, the narrower spread to the same ends), a thin line between them and the name, and nothing missing leaves a hole | README | `header_layout_test.cpp`: every set of signs, both ways up, panels 240 to 640 wide, times 28 to 39 wide, with and without a battery and the ID, names of one to nine letters: the rows, the columns, the one gap from 9 down to 6, nothing overlapping, the line free on both sides, the name whole wherever a console has the room, and every press area meeting its neighbours half way | source | host | test |

## The launcher's letters switched off

| # | Promise | Said in | Proved by | Platforms | CI job | Status |
|---|---|---|---|---|---|---|
| 194 | Settings' Letters switch takes the A to Z letters off the home screen: the tiles take their width, the search is the first control of the header, the same size as the padlock, every player's whole name still fits beside it, and the d-pad reaches it; switched on again, all is as it was | README, CHANGELOG (issue 207) | `launcher_header_test.cpp` (the header with and without the letters at every width and set of controls; no rail and tiles to the edge on every panel); `setup_flow_test.cpp` (the tour's letters page only with them on); `walk_test.py` `check_letters_off()` (switched off from the cable, a page by keys and by touch, the search from the header by both, switched on again) | source, PC | host, walk, walk-cards | test |
| 195 | A game that a remote can play can be answered with one, pictures included: Fractions' pies, every pad of Cinnamon while one is lit, and Mirabble's Level and Show tiles | README, CHANGELOG (issue 322) | `walk_test.py` `check_answers_with_a_remote()`: ten Fractions questions answered with arrows and OK, at least two of them pies | PC | walk, walk-cards | test |
| 196 | Settings' Nearby tab holds everything about other consoles, each control reached with a remote: Beacon, Nearby play, Find alert and Who is here, which opens Nearby; with the beacon off the switches that ride on it refuse a press; the Sound tab has no Find alert and the Device tab no Beacon | README, CHANGELOG (issue 325) | `walk_test.py` `check_nearby_tab()` (each switch pressed by keys and read back over the cable, with the beacon on and off); `check_lang.py` (the five tabs and every label whole at 320 wide in six languages) | PC | walk, walk-cards, plan | test |
| 197 | Another console is told as nearby once, and again only after an hour away; one that drops out and comes back raises nothing; what others play and score comes in one notice at most every fifteen minutes, only if it is still so, and never with Who is playing what off | README, CHANGELOG (issue 324) | `nearby_news_test.cpp`: the first message, forty drop-outs, an hour less a second and an hour, news inside and after fifteen minutes, a change taken back, a beaten score once, the switch off and on again, the clock wrapping; `walk_test.py` `check_nearby_tab()` (the switch, by keys) | source, PC | host, walk, walk-cards | test |
| 198 | The letters beside the games are switched by a button named Letter search, whole at 320 wide in six languages; a new Attaky Core starts with them off, any other new console with them on, and a console in use or with a choice keeps what it has | README, CHANGELOG (issue 293) | `start_levels_test.cpp` (each of the four cases); `check_lang.py` (the button's width) | source | host, plan | test |
| 199 | With a remote or keys the selector stands on what goes on after every change of screen: the first setting of each tab, the button that opened the screen just left, a PIN pad's first key and then OK, Carry on; and after the saver and the lock screen it is where it was, on every console | CHANGELOG (issue 302) | `stop_placement_test.cpp` (when it is placed, and on which control where a screen names none, for the boards' selector and the Linux one); `walk_test.py` `check_ring_after_changes()` (Settings and its tabs, the PIN pad, Wi-Fi and back, Carry on?, the saver and the lock screen, the padlock) | source, PC | host, walk, walk-cards | test |
| 200 | A console nearby is named with a remote in one press, from twelve ready-made names, or typed on a keyboard whose arrows go round its edges, with every letter and digit in reach; a name another console has cannot be picked; nothing on either page is off the panel or on another control | README, CHANGELOG (issue 283) | `name_pad_test.cpp` (both pages on nine panels, every key reached from every other, the presses three names take); `walk_test.py` `setup_names()` (a second console named by keys from the list, then renamed on the keyboard with a letter and a digit) | source, PC | host, walk, walk-cards | test |

## The check mark beside the clock

| # | Promise | Said in | Proved by | Platforms | CI job | Status |
|---|---|---|---|---|---|---|
| 201 | The check mark beside the clock means a time server has answered since the console was started: a console that kept its time through a restart, or that nobody answered, shows the exclamation mark | README | `internet_requests_test.cpp` (`markWaitsForAnAnswer`): the firmware's own network code with a date already set, asked for two days with no answer, then answered | source | host | test |

## Which tests a change runs

| # | Promise | Said in | Proved by | Platforms | CI job | Status |
|---|---|---|---|---|---|---|
| 202 | A change leaves out only the tests it cannot reach, the run says which and why, and a release leaves out none | README, CONTRIBUTING | `check_choose_tests.py`, `check_release_gate.py` | CI | plan | test |

## What a build is made of

| # | Promise | Said in | Proved by | Platforms | CI job | Status |
|---|---|---|---|---|---|---|
| 203 | A changed board header builds every source file again, on a developer's machine and from the objects CI keeps | PORTING | `check_boards.py` (the hash moves for the boards that read the header and no other) | ESP32 | plan | test |

## The sets of sounds

| # | Promise | Said in | Proved by | Platforms | CI job | Status |
|---|---|---|---|---|---|---|
| 204 | On a Raspberry Pi, the RG40XX V, a PC and an Android tablet there are eight sets of sounds, and "As the theme" plays the one that fits the theme that is on; a sound means the same in every set and is about as long and as loud, the console's own set is as it always was, and the ESP32 boards have that one alone | README | `sound_sets_test.cpp`: a print of every sound of the console's own set, made before there were others; and each other set, sound by sound: it is there, it rises or falls as its meaning does, the piano's and Cinnamon's pitches are kept, and its length and its loudness to the ear are near the default's, with nothing clipped; right ends at least an octave above wrong in each; every theme has a set and plays it, and a set that has gone leaves the default. `walk_test.py`: the Sound tab's arrows go round the sets and back, the name plays a sample and changes nothing, a finger on the edge of the volume's buttons or of the arrows under them works that one alone, and the cable sets one and refuses one that is not there. `check_platforms.py`: no board is given the sets, and with `--elf` no board's image has a symbol of them | source, PC, ESP32 | host, plan, build, walk, walk-cards | test |

## Trace and Cursive

| # | Promise | Said in | Proved by | Platforms | CI job | Status |
|---|---|---|---|---|---|---|
| 205 | Every printed letter and digit in Trace begins where school handwriting guides begin it, with its strokes in their order, and so does every word made of them | README | `trace_order_test.cpp` (all 62, against the list written from the guides; every word's strokes fit) | source | host | test |
| 206 | In Trace and Cursive a copy of the letter stands where the hand is not and every button where it is; the buttons do not answer while somebody traces nor for half a second after; a player says once which hand, for both games, and Guest is asked each time; changing it keeps what was traced | README | `tracing_hand_test.cpp` (each hand and both ways up: nothing overlaps or leaves the canvas, the copy never on the hand's side; the sleep; the stored answer), `tracing_press_test.cpp` (the real screen pressed and drawn: the finger that answers traces and presses nothing until it is off, a resistive panel's gaps included; the copy painted piece by piece is the copy painted whole, for every letter, and no button or copy is touched by the letter's own drawing), `walk_test.py` (`trace_by_keys()`, `trace_by_touch()`, `cursive_by_keys()`, `cursive_by_touch()`: both hands, a letter to its end, the hand changed in the middle of it; `check_hand_is_kept()` as Guest and as a player) | source, PC | host, walk | test |

## Mix Bag

| # | Promise | Said in | Proved by | Platforms | CI job | Status |
|---|---|---|---|---|---|---|
| 207 | Mix Bag asks every quiz a player has and never one hidden from them; its subjects take turns, no quiz comes twice running, a missed question comes back, and every question has one right answer among four; a quiz added later is asked with no change to Mix Bag, and one left out fails a check | README | `mix_bag_test.cpp`, `check_catalog.py` | source | host, checks | test |
| 208 | Mix Bag ends at the fifth wrong answer in either mode, its two minutes leave out time away and the look at an answer, its score is the right answers, and its chart counts what was asked | README, CHANGELOG (issue 288) | `mix_bag_test.cpp`, `walk_test.py` (a game of each to its end by keys and by touch, and again on a small console held upright) | source, PC | host, walk | test |
| 209 | Mix Bag has ten levels of its own, each asking every quiz one level harder, and changes no quiz's level; its answers are whole in their buttons in six languages | README, CHANGELOG (issue 288) | `mix_bag_test.cpp`, `answers_whole_test.cpp` | source | host | test |
| 210 | Mix Bag says why an answer is right in full: every quiz's explanation whole and clear of the question, in six languages, lying down and upright; the best score is stored with the answer that makes it; and a press meant to go on, as Timed goes on by itself, answers nothing | CHANGELOG (issue 288) | `mix_bag_play_test.cpp` | source | host | test |

## How a player is getting on

| # | Promise | Said in | Proved by | Platforms | CI job | Status |
|---|---|---|---|---|---|---|
| 211 | Progress is only for the administrator: no player has its tile, finds it in the search, can open it or can be given it, whatever is stored, and it is not there again after the saver, sleep or a lock. Scores stays the administrator's to give | README, PRIVACY, DATA-FLOWS, Progress | `phone_guard_test.py` (progress): as a player given Scores with a tick for Progress written into the storage, as one given neither, and as Guest; `walk_test.py`; `check_privacy.py` | source, PC | checks, walk, walk-cards | test |
| 212 | The numbers Progress shows are the sums of what was played, a game a week, for eight weeks, and Guest's play is not kept | README, PRIVACY | `play_record_test.cpp`: 40 records of 75 made-up days against a plain list; `phone_guard_test.py` (progress): answers given are the answers shown | source, PC | host, walk | test |
| 213 | Every suggestion in Progress is a rule that is written down, over a table that has every level of every course once, names only games this console plays, and never tells a player who does as well as before that it got harder | README, CHANGELOG | `play_insight_test.cpp` | source | host | test |
| 214 | Progress never leaves the console: a phone that is its remote is told no name, number or word of it, and the cable and the log say nothing of it | README, PRIVACY, DATA-FLOWS, Progress | `phone_guard_test.py` (progress) reads every message to the phone and every reply; `check_privacy.py` (`check_play_record_stays_put`) | source, PC | checks, walk | test |

## Flags and state maps on a large screen

| # | Promise | Said in | Proved by | Platforms | CI job | Status |
|---|---|---|---|---|---|---|
| 215 | On Linux and Android every flag and every state's outline the games ask for is drawn from the original drawing at the panel's own resolution, its shape kept, each under its own name; Minnesota's and Utah's are the flags they have had since 2024, at every size | CHANGELOG (issues 216, 434), `host/CLAUDE.md` | `sharp_art_test.cpp`: every country and state the games hold has its picture, which unpacks to its size, fits its box and reaches its sides; of every two flags, each fits map-n-flag's small one of its own name better than the other's, so two swapped fail, and Honduras, Minnesota and Utah have their own colours; each outline is filled where asking every point by itself says it is inside; plain colours stay themselves at every size; the picture kept is given for itself alone; a file cut short is refused, and one with any byte of its header, its index or a packed stream changed is never read or written outside its bytes. `fine_row_test.cpp`: a row of real pixels lands where the panel puts every other pixel, all four ways up, inside the viewport and the notice's clip | source | host | test |

## Changing the console's network with phones on it

| # | Promise | Said in | Proved by | Platforms | CI job | Status |
|---|---|---|---|---|---|---|
| 216 | The Wi-Fi screen asks before it takes a network from the phones on it, there and on a phone that typed the code, and on no other; Not now changes nothing; every phone is told what to do before the network goes, the serial console's `wifi` included, with the name of the one to join and never its password; the card on the television has the way back until the phones are back; a join that fails says whether the network was not found | README, PRIVACY, DATA-FLOWS | `phone_guard_test.py` (`asked`: a join refused, one that fails for its password and one for its network, one that works while the phones' dead connections stay open and silent, another from the cable, and Forget, answered on the screen and on the remote; `forgotten`: Forget with a phone on the network), `own_network_join_test.cpp` (only a join somebody said yes to takes the phones' network, and it stays until they have had time to read; a network that never answers is not found, and one that answered is not called missing), `phone_guard_test.cpp` (whose the answer is), `check_phone_page.py` (the question and the steps on the page) | source, PC | host, plan, walk | test |
| 217 | No group game opens while the console asks that or while phones are being told, from a phone or from its tile, and no join card covers the question; and no network changes under one: the serial console refuses `wifi` while a group game is up | README | `phone_guard_test.py` (`asked`: a phone picks a game and asks for the card with the question up, the tile is pressed while phones are being told, and the cable changes the network with a game up) | source, PC | walk | test |

## Words in a quiz

| # | Promise | Said in | Proved by | Platforms | CI job | Status |
|---|---|---|---|---|---|---|
| 218 | On a tablet nothing is drawn over a line of words in a quiz: its prompt, its question or what it says of an answer | CHANGELOG (issue 436) | `quiz_fit_test.py`: every game that keeps a level, opened with a tablet's text on a 1024x768 panel lying down, on the PC build, in Hindi, whose letters are the tallest, at levels 1, 3, 5 and 9 and in each of the other five languages at one of those levels, and pressed three times; it fails when a box, a button, a picture or another line's ground, drawn after a line of words, still covers more than two of the panel's rows of it when the frame is over, Hindi's marks counted. A cover is said for each game by itself, and again when it grows (`fit_log_test.cpp`). One thing is allowed: six rows of a Spanish word that has a marked letter, because that game draws the mark itself. It does not see words drawn over something already there, words cut short or past the edge, a panel held upright, or a question that did not come up; `--every-level` and `--panel` try the other levels and sizes by hand | PC | walk-cards | test |

## Body Systems

| # | Promise | Said in | Proved by | Platforms | CI job | Status |
|---|---|---|---|---|---|---|
| 219 | Every question of Body Systems' twelve levels has its right answers and no second one, names the part or the system it is about, its text fits where it is drawn, and its places are on the body and never under one another's letters | README, CHANGELOG (issue 286) | `body_systems_course_test.cpp` (every question of every level, many shuffles of each) | source | host | test |
| 220 | Body Systems is played with a remote's keys and with a finger: each answer is reached, the first tap on a question shows on the answer or in the words at the foot and the question goes on, nothing travels on the body while its way is being put in order, and once it is answered the ring is on Next | README, CHANGELOG (issue 286) | `walk_test.py` (levels 5 and 12, both kinds of question) | PC | walk | test |
| 221 | The name on every part's button in Circuits is short enough for it, in every language | CHANGELOG (issue 436) | `circuits_course_test.cpp`: every part a puzzle puts on the tray, the width of its name in all five languages in the typeface it is drawn in, at every size from 320x240 to eight times that | source | host | test |

## Likho

| # | Promise | Said in | Proved by | Platforms | CI job | Status |
|---|---|---|---|---|---|---|
| 222 | Likho has every letter of Hindi's two sets to trace, in the order they are recited in, each ending with the line on top but for the dot of two of them, and a curve is one stroke | README | `likho_glyphs_test.cpp` (no letter missing, every stroke in its box, no more strokes or dots than the tracer holds, the line last, straight and at one height, and touching its letter; shra's loop and ri's tail the way the teacher writes them; ka's and pha's curve through the upright in one stroke, no line cut in two, in letters, syllables and words, and each letter's strokes in their order, each the way it runs), `walk_test.py` (letters traced by keys and by touch) | source, PC | host, walk | test |
| 223 | Likho teaches each of the thirteen vowel signs in steps -- the vowel, the sign beside a letter already there, the whole syllable, then other letters -- every sign written after its letter, the short i in one stroke, and no two letters are read alike | README | `likho_glyphs_test.cpp` (every whole syllable begins with its letter's own strokes), `tracing_press_test.cpp` (every stroke of a matra has its number, inside the letter's own strip) | source | host | test |
| 224 | Likho's words are written a syllable at a time with the line over the whole word last but for a dot below, the words with no matra first, each with how it is read and what it means | README | `likho_glyphs_test.cpp` (each letter whole, then its matra, through the word), `tracing_press_test.cpp` (every caption fits its place) | source | host | test |
| 225 | Likho's barakhadi has a row for every letter but nga and nya, each with every matra Hindi writes on it; a row is done once every sign of it is written, and a player who leaves in the middle comes back to that sign | README | `likho_glyphs_test.cpp` (every row, its order, each sign beginning with its letter's strokes, its line last and at one height, and no two signs with one translation), `likho_rows_test.cpp` (the rules, what is stored, every box on both ways up), `tracing_press_test.cpp` (a row picked, left, taken up and finished on the real screen) | source | host | test |

## What a card game keeps on a small board

| # | Promise | Said in | Proved by | Platforms | CI job | Status |
|---|---|---|---|---|---|---|
| 226 | A card game's best score is kept on a small board whose memory the game fills: held while it is open and written as it closes, never over a better one; and no file of a game's that could not be read is written over | README | `card_best_score_test.cpp` | source | host | test |

## A full storage on an ESP32 board

| # | Promise | Said in | Proved by | Platforms | CI job | Status |
|---|---|---|---|---|---|---|
| 227 | On an ESP32 board a full storage never restarts the console: the record written longest ago makes room for the new one, a kept one is written again, and one that would have no room even so is refused with nothing lost; five players' records fit whole | README, CHANGELOG | `data_room_test.cpp`: what goes, what is refused, a year of five players; `esp32_qemu.py storage`: the ESP32's own code, its storage filled to the last block and written to again, and a record whose last bytes the flash refuses never takes the place of the whole one | source, ESP32 | host, esp32-qemu | test |

## A tablet that may not listen

| # | Promise | Said in | Proved by | Platforms | CI job | Status |
|---|---|---|---|---|---|---|
| 228 | Where Android will not let Braino hear other consoles -- no permission, location off, or on to a kind the device lacks -- Nearby, Settings and the setup say so and why, with one button to Android's question or page, the administrator's alone; the permission is asked only as Nearby is switched on, and listening starts again by itself | README, PRIVACY, CHANGELOG (issue 437) | `hear_nearby_test.cpp` (every case, and a stand-in for Android 9's Bluetooth service: location, permission and screen off, a restart under each, a stop that fails); `walk_consoles_test.py` (the three screens, the button and the way back, by a stand-in for Android) | source, PC | host, walk, walk-cards | test |

## A heading beside its Back button

| # | Promise | Said in | Proved by | Platforms | CI job | Status |
|---|---|---|---|---|---|---|
| 229 | The heading of the PIN pad stands clear of its Back button on a small console held upright, in every language | source | `check_lang.py`: the heading's width in each language against the room beside the button (`tools/lang_fit.py`) | source | plan | test |

## Four different answers

| # | Promise | Said in | Proved by | Platforms | CI job | Status |
|---|---|---|---|---|---|---|
| 230 | No quiz offers the same word on two of its four answers in any language, and a baby animal is asked about only in a language that has a name for it | source | `answers_whole_test.cpp`: every question of Animals, Botany, Space and Human Body in six languages, its four answers compared; `mix_bag_test.cpp`: questions of every other quiz at every level, compared the same way | source | host | test |

## The game maker

| # | Promise | Said in | Proved by | Platforms | CI job | Status |
|---|---|---|---|---|---|---|
| 231 | A game made with the game maker is opened and pressed on every shape of console before it is called ready, on a computer with no console program too: an empty screen, a dead button, one past the edge or out of the arrows' reach, a loop and a crash are each said in words | `tools/game_maker/README.md` | `tools/game_maker/test_player.py`: a game with each fault, and the four examples with none | PC | cardgames | test |
| 232 | The game maker opens and plays a game in the console's own program as a player it was given to, on every shape | `tools/game_maker/README.md` | `tools/game_maker/test_host.py` on a stand-in; `tools/game_maker/cli.py` with Tap Square on the real one | PC | cardgames, walk-cards | test |
| 233 | Every version of a game made there is kept, one press goes back to any of them, and a change that fails, a Stop or a full disk leaves the game as it was: on the page, on a card and in a shared file; no new game takes over or deletes the versions of an earlier one | `tools/game_maker/README.md` | `tools/game_maker/test_making.py`: every file of the game before and after each of them, and what is saved while a change is being made; a change that fails, one that is kept and a going back, each ended before every single write and started again, and with a file open in another program; a second game of a name whose versions are kept, refused, and stopped half way with the question left out | PC | cardgames, gamemaker | test |
| 234 | A check kept with a game is pressed again after every change, and says in words when it no longer holds | `tools/game_maker/README.md` | `tools/game_maker/test_player.py`: the same presses on the game before and after a change | PC | cardgames | test |
| 235 | A game goes to somebody else as one file that what was typed to have it made is not put into, and a file from somebody else can do no more than a game from a card: opening it compiles nothing, and when its source is compiled, for the checks, an offer or a change, it can show the compiler no other file, tell nothing of this computer and use up no more than a build may | `tools/game_maker/README.md`, site | `tools/game_maker/test_making.py`: every member unpacked and searched, of a game whose words nobody wrote too, and files that are damaged, too big or name another file refused with nothing left behind; `tools/game_maker/test_card.py`: small files made to be slow to read, each answered within two seconds; `tools/game_maker/test_walls.py`: each way to another file that was tried, against each wall by itself; the worst text; builds that grow; with Ubuntu's clang, and with the one the maker installs | PC | cardgames, gamemaker | test |
| 236 | The game maker's page asks nothing of any other place and answers only this computer's browser, and it writes a card's one game folder and nothing else | `tools/game_maker/README.md` | `tools/game_maker/test_making.py`: every file it serves and its policy; a made-up card with other files and saves on it | PC | cardgames, gamemaker | test |
| 237 | The game maker's page works from the keyboard alone and with a screen reader, light and dark, and at 200% zoom | `tools/game_maker/README.md` | By hand: with no mouse, open an example, change it, go back a version, keep a check and get to the card's page; then the same with Narrator reading | PC | - | hand |
| 238 | The talking page answers nothing until both questions of its first screen have been answered yes, and answers only this computer's own page | `tools/game_maker/README.md` | `tools/game_maker/test_talk_server.py`: every address before that, after nobody has touched the page for its time, and asked from another site; `tools/game_maker/installer/ask_page.py` on each installed copy, on Windows, in Debian and through npx | PC | cardgames, gamemaker | test |
| 239 | The talk works with no model, and what the lists of attempts say does not lead it away from making a game | `tools/game_maker/README.md` | `tools/game_maker/test_talk.py`: whole games from the first word with none; `tools/game_maker/test_away.py`: each line that tries, before a game, in a question and when it is whole, with no model, a good one and the worst, and with the first screen's question asked as the page asks it. Every list there has been read since, and the words the talk knows have grown by it: this shows that nothing was lost, not how it does on a line nobody has tried | PC | cardgames | test |
| 240 | The sound of what is said to the talking page is wiped once heard, and neither it nor the words that were heard go into a file or a log on the way to the talk | `tools/game_maker/README.md` | `tools/game_maker/test_voice.py`: every sound after it was heard, and every file and line written | PC | cardgames | test |
| 241 | A described game that breaks a rule is mended and said, or refused, and never becomes a game that does not play | `tools/game_maker/README.md` | `tools/game_maker/test_describe.py`: a game for every rule; `tools/game_maker/test_careless.py`: games as a careless model writes them; `tools/game_maker/engine/test_engine.py`: the examples to their ends | PC | cardgames, game-engine | test |
| 242 | An installer of the game maker brings the engine and the console, as they were built | `tools/game_maker/README.md` | `game-maker-installer.yml`: each file of both beside the one built, in the installed copy on Windows; there and not empty in Debian; `tools/game_maker/installer/made.py` refuses to build an installer with one missing or changed | PC | gamemaker | test |
| 243 | An installed game maker opens the talking page and no other | `tools/game_maker/README.md` | Every launcher named in `tools/game_maker/test_talk_server.py`; `game-maker-installer.yml`: the installed copy on Windows and in Debian asked before its first screen is answered, and its older page refused | PC | cardgames, gamemaker | test |
| 244 | No website open in the same browser can use the game maker's writing model or what it hears with | `tools/game_maker/README.md` | `tools/game_maker/test_talk_server.py`: another port and another key at each start, and the key on no command line; `tools/game_maker/test_voice.py`: the ear answers its own address only | PC | cardgames | test |
| 245 | The talking page is whole on a laptop and a phone, light and dark, with no AI and with one, and asks nothing of any other place | `tools/game_maker/README.md` | `tools/game_maker/walk_page.js`, three times in Chrome: the storyboard's talks, the real one with no AI, and the real one to a card with Braino in the page | PC | gamemaker | test |
| 246 | A plain sentence that somebody is hurt, afraid or in danger stops the game making and brings the fixed words; one that is not understood and may be about somebody gets no question and no picture, and the words stand beside it for whoever sits with the player | `tools/game_maker/talk/SAFETY.md` | `tools/game_maker/test_talk.py`: every sentence of `talk/bench/harm_heard.json`, which the list has learned from, so it proves that these are heard and not how many others are; SAFETY.md has the counts from sentences it had not seen | PC | cardgames | test |
| 247 | A tick for having read what the AI wrote belongs to the words: a line of the AI's that is changed, joined or put where a read one stood is unread, in every version, and no game goes on a card with one | `tools/game_maker/README.md` | `tools/game_maker/test_talk.py`, `tools/game_maker/test_describe.py`: lines taken out, moved, changed and read in one version | PC | cardgames | test |
| 248 | What a person made in a game is not emptied when the AI's lines come, in any version, and what is on the screen, ticks included, is what is kept on the disk | `tools/game_maker/README.md` | `tools/game_maker/test_talk.py`: a question changed by hand before the lines come; `tools/game_maker/test_talk_live.py`: the kept file after them and after each tick | PC | cardgames | test |
| 249 | When somebody is hurt or afraid, the talking page shows its fixed words and who to call in every country it knows, and what there is where a number is missing | `tools/game_maker/README.md` | `tools/game_maker/walk_page.js`, `care`: every country of `talk/care.json` chosen on the page, and three made up with something missing | PC | game-engine | test |
| 250 | A game put on a card by the talking page never takes the place of another game, and one that is there already is replaced only after the page has asked, its saves kept | `tools/game_maker/README.md` | `tools/game_maker/test_talk_live.py`: two games of one name, one of another computer's, one made again; `tools/game_maker/walk_page.js`, `again` | PC | game-engine | test |
| 251 | A game made in the talking page is found again on its first page and opened with its versions, as it was left | `tools/game_maker/README.md` | `tools/game_maker/test_talk_live.py`, `tools/game_maker/walk_page.js`, `again` | PC | game-engine, cardgames | test |

## Checks and tests that guard how it works

These hold no promise of their own; they keep the pieces above from going
wrong underneath. Named here so this page lists every one.

- `check_docs.py` keeps the documents, this page included, true to the tree.
- `dirty_rows_test.cpp` and `screen_arena_test.cpp`: what the PC panel
  redraws, and the system screens' memory.
- `launcher_icons_test.cpp`, `letter_rail_test.cpp`, `tile_text_test.cpp`: the
  launcher's tiles, that their words stand inside them in every language, and
  that no icon draws another over itself; `check_catalog.py` keeps one icon to
  one tile.
- `filled_picture_test.cpp`: a picture drawn a row or a column at a time
  (Human Body's figure, Coin Flip's coin) has no gaps on any panel, and a
  pie's wedges and spokes end on its rim; a shape Shape Arith takes away
  leaves nothing behind.
- `wide_line_test.cpp`: a line two pixels wide (Trace's and Cursive's
  stroke and arrows) is the lines it replaced at 1:1 and one solid band
  on a stretched canvas, meeting itself at every joint and no dearer.
- `paint_clip_test.cpp`: what a clip and a screen's own viewport come to
  together, for a notice shown as a strip.
- `qr_test.cpp`: the phones' join codes read on a phone.
- `test_switches_test.py`: the variables a test sets -- one makes the program
  log the words on the screen, players' names among them -- do nothing in a
  product build and work in a test build; `check_privacy.py` holds the source
  to it, and `braino_slots_test.cpp` that the RG40XX V's start script passes
  none on.
- `phone_mark_test.cpp`: the wordmark on the phones' page is the badge cut to
  its letters.
- `party_map_svg_test.cpp`: the world map the phones tap in Pin drop is a whole
  picture a browser draws.
- `pin_labels_test.cpp`: Pin drop's names and distances on the television
  never overlap, however close the pins land.
- `tv_mode_test.cpp`: the RG40XX V's television mode.
- `host_i2s_exit_test.cpp`: the program's exit closes the sound device once,
  so it cannot hang there.
- `power_ledger_test.cpp`: where the battery went.
- `pixel_code_test.cpp`: what the FNK0104B's one-pixel status light is sent,
  green first and never two colours too close together. That it lights in the
  colour asked for is for somebody with the board to see: `lights` over the
  cable names each colour as it shows it.
- `app_image_test.cpp`: System Info's app size, read from the image's
  headers rather than by hashing the whole image; `check_frame_rules.py`
  refuses the calls that hash it.
- `touch_swallow_test.cpp`: the press that brought a screen up never presses
  anything on it, resistive dropouts included, and a press made while the
  screen was still drawing is not lost.
- `micropoly_deal_test.cpp`: pieces of single games.
- `check_animations.py`: no animation on the site shows the number 13, the
  maintainer's rule.
- `check_type.py`: one type scale on every screen.
- `live_site.py`, after every deploy of the website: the live site gives the
  version just released, and counts it under that version.
- `check_emulator_walk.py`: the walk of every screen in QEMU counts the dimmed
  tiles as they are, tried on a stand-in for the console with its clock's
  minute turning at any moment; it fails on a stall or a panic whenever one is
  said, and says where each core was. The stand-in's answers are the
  firmware's own printf lines, so the two cannot be wrong together.
- `check_on_chip_send.py`: a game sent to the ESP32 in QEMU arrives whole though
  the serial port loses a line or a reply, nothing but a piece of a file is ever
  sent twice, and a port that loses more than twelve pieces fails the run. The
  games too big to start are what they are for with 90 to 130 KB free, in one
  piece or two, so a change of a few KB does not break the trial.
- `check_scripts.py` and `check_card_inputs.py`: every script a card image or
  a workflow runs can run; a card image is rebuilt when its inputs move, by a
  pull request only when it changes the platform, and then whatever is left
  out there is built by another job of it; one that breaks on `dev` or `main`
  is told in an issue (`image_news.py`); it is
  built only on a system this repository's own `dev` or `main` stored; and its
  source bundle is not packed until `source_bundle.py` has found every licence
  text of Braino's in it, this commit's, and the manifest saying the same.
- `check_ci_inputs.py`: a change to what a job runs -- a script, what it uses,
  the platform's driver, the workflow itself -- starts that job, so no check is skipped over a change
  to itself; every action the workflows use runs on Node.js 24; and only a push
  to `main` or `dev` saves the toolchains or the compiled objects.
- `check_choose_tests.py`: shared code and any unknown file walk everything, each
  game's own files walk that game, documents walk nothing; a test left out that
  plays the changed game is found; a pull request into another branch than
  `dev` and a bundle run everything; a night that finds a fault ends red; a walk
  that ran nothing of what it was asked for fails; a result counts a
  second time only from a pull request of this repository that passed with
  exactly the same files.
- `check_walk_parts.py`: every part of the walk names the game, app or shared
  screen it covers and what it needs, and is run by the runner that leaves a
  part out, with the reason, where a platform cannot do it; every driver does
  all a test may ask, or says why not. A platform that builds an image and
  has neither a driver nor a stated reason fails it. No emulator is started.
- `list_chips_test.cpp`: a chip that the edge of its list cuts takes a press on
  the part that shows, so what the selector rings is never dead.
- `engine_play_test.cpp`: the game maker's engine (`wasm/engine/`) plays a quiz,
  a story and a board from packs written byte by byte from `pack.h`, so the
  engine and that header agree with no packer between them. The example games
  are played to their ends by `tools/game_maker/engine/test_engine.py`, and in
  Braino itself by `tools/game_maker/engine/play.py`, both in `game-engine.yml`.
- `check_screen_art.py`: a run of the mock-up generator on an unchanged tree
  changes no picture: the same pixels are not written again, and artwork or a
  font that is not the right one is refused.

## New games and apps

`tools/check_game_tests.py` leans on this page: a host test that names a
game or app on its `// Covers:` line counts for it only if a row here whose
status is **test** names that test, so a **hand** or **open** row proves
nothing. The tests listed under "Checks and tests that guard how it works"
count for no app. The open rows above are the list to work down, privacy
first.

<!-- SPDX-License-Identifier: GPL-3.0-or-later -->
<!-- SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit -->

---

*Part of [Braino!](https://github.com/iamankushpandit/Gume) by [iamankushpandit](https://github.com/iamankushpandit). Copyright © 2026 iamankushpandit, licensed [GPL-3.0-or-later](https://github.com/iamankushpandit/Gume/blob/main/LICENSE) alongside the code — reuse of this document, in whole or in part, must keep this attribution and stay under the same licence. See [NOTICE.md](https://github.com/iamankushpandit/Gume/blob/main/NOTICE.md).*
