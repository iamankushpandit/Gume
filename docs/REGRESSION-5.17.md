# What 5.17's change of platform can break, and what would catch it

5.17 changes what is under every game. Wi-Fi and Bluetooth are really put
away when they are not needed, and brought back. A game from a card is a
`game.rv`, run by a small RISC-V runner that reads the program from the card
in pieces, in place of WebAssembly. A fault there can show anywhere: in a
game nobody touched, on one board of six, or after a night.

This page lists what can break and the test that would notice. One of five words
stands in the last column:

- **CI**: a test on every pull request that reaches the code.
- **branch**: the test is written, on the branch that brings the change, and
  counts once that is merged.
- **board**: only a real board can show it; `tools/board_regression.py` does.
- **hand**: only a person can.
- **GAP**: nothing would notice today.

[TESTS.md](TESTS.md) stays the list of what is promised. This page goes once
5.17 is out and its gaps have become tests there.

## The radios, put away and brought back

| What can break | What would notice | |
|---|---|---|
| The rest of 100 ms before Wi-Fi or Bluetooth is taken down is dropped, and a board crashes | `radio_rest_test.cpp`: the order and the waiting. That a board does not crash: `board_regression.py`, `bluetooth` and `wifi` | branch, board |
| A refused join is not asked again, and the console is off its network for hours | `join_again_test.cpp`, `internet_requests_test.cpp`; on the air, `board_regression.py`, `wifi`: back within a minute | branch, board |
| Wi-Fi comes back under a game still open, or never, after sleep, the saver or a game that failed | `wifi_away_test.cpp`: every order of reasons; `wifi_rest_test.cpp` until it is merged | branch |
| Memory lost each time a radio comes back | `board_regression.py`, `bluetooth` and `fifty`. No emulator has a radio | board |
| Sleep: Wi-Fi not put away after five minutes, or not back | `board_regression.py`, `long-sleep` | board |
| A request the console did not make before, or one with no network set up | `internet_requests_test.cpp`, `check_privacy.py` | CI |
| The beacon's bytes change | `beacon_payload_test.cpp`, `check_privacy.py` | CI |
| Consoles no longer hear each other once a radio has been away | By hand: two boards, a poke each way after a card game and after a sleep | hand |
| Phones lose a Raspberry Pi's or an RG40XX V's network over a card game | `phone_guard_test.py` and `own_network_join_test.cpp` hold the network; none opens a card game meanwhile | GAP |

## The runner

| What can break | What would notice | |
|---|---|---|
| An instruction computes something else than the processor's own rules say | `vm_rv32_test.cpp`: every instruction, against a second machine | branch |
| The same, on a 32-bit ARM or an ESP32 only | The Raspberry Pi Zero W's image starts in QEMU, but no game is run there. The runner's own test built for those processors | GAP |
| A piece is thrown out while it is in use, or the wrong one read | `vm_rv32_test.cpp`: random reads through every size of window | branch |
| A damaged piece is taken for a good one | `vm_rv32_test.cpp` | branch |
| The window is chosen larger than the memory allows | `vm_window_test.cpp`; on a board, `board_regression.py`: the least free memory | branch, board |
| A game reaches outside its own memory | `vm_rv32_test.cpp` for the runner. The calls it makes: today's are held by `wasm_sandbox_test.cpp` and `wasm/sandbox/check.py`, for WebAssembly | GAP |
| A game that never returns keeps the console | `vm_rv32_test.cpp`: the runner stops it at three seconds. In the console, `wasm/stuck/check.py` and `wasm/stuck/on_chip.py` for WebAssembly; the same games as `game.rv` | branch, GAP |
| A call is missing from the one table, or means something else on one console | `check_privacy.py` reads WebAssembly's links. It has to read the new table | GAP |
| A game gives another sum on one console than on the others | One game with a sum in its log, played by the PC build, `env:qemu_cards`, Android's emulator and the Pi's image | GAP |
| Memory is lost at each opening | `wasm/sandbox/fifty.py` on the PC, `wasm/stuck/on_chip.py` on the ESP32's own code: fifty openings; `board_regression.py`, `fifty` | CI, board |

## The card

| What can break | What would notice | |
|---|---|---|
| An old card, with `game.wasm`, is neither played nor refused in words | Nothing yet: the words are not written | GAP |
| A file cut short, changed, or gone in the middle | `wasm/sandbox/check.py` and `two_folders.py`, for today's files; the same for a `game.rv` | GAP |
| A card taken out while a piece is needed | `vm_rv32_test.cpp`: the runner ends the game. The console around it, on the PC with a folder taken away: nothing yet; on a board, by hand | branch, GAP, hand |
| A file nobody approved is played | `card_grant_test.cpp`, `wasm/sandbox/check.py`: they hold `game.wasm`'s sum, and have to hold `game.rv`'s | GAP |
| A save is lost, or written over by nothing | `card_writes_test.cpp`, `card_best_score_test.cpp`, `card_saves_test.cpp` | CI |
| What the packer makes, no console plays | The walk with card games opens what `tools/pack_card_games.py` packed, the tool a release uses | CI |
| A new card in an older console | By hand, with 5.16.0 on one board | hand |

## Everything else

| What can break | What would notice | |
|---|---|---|
| A built-in game or a screen, from less memory or changed drawing | Both walks, `env:qemu`'s walk of every screen, `check_frame_rules.py` | CI |
| The program no longer fits, or an update moves a player's settings | The builds; `check_docs.py`. An update over 5.16.0 with players on it: by hand | CI, hand |
| WebAssembly left behind in an image, a licence or a sentence | `check_credits.py --map` for the libraries. The sentences only by reading | CI, hand |
| Speed: a dot traced from a card, a frame, the sound during a read | `board_regression.py` measures only how long a game takes to open | GAP, hand |
| A board that loses a little every hour | `board_regression.py` for minutes. A night: by hand | hand |
| The game maker makes a file no console plays | Its own tests, on its branch | branch |

## A skipped job looks like a passed one

`verify` takes a job that was left out for one that passed. So a change to the
runner, the radios, the calls or the packers has to start every job, and
`tools/check_ci_inputs.py` holds that: its table `PLATFORM` names the folders,
`src/vm/` among them before it exists, and fails when a change to one would
leave out a board, the walks, the emulator, Android or a card image. With the
lists as they were before, it found 41 such holes: a change to the runner
built one board and no card image.

## Broken on purpose

A test nobody has seen fail proves little. On 31 December 2026 each of these
was broken, its test was red, and it was put back:

| Broken | Red |
|---|---|
| The lists of what a change starts, as they were | `check_ci_inputs.py`, 41 problems |
| No rest before a radio is taken down | `radio_rest_test.cpp` |
| A refused join not asked again | `join_again_test.cpp` |
| Waking brings Wi-Fi back under an open game | `wifi_away_test.cpp` |
| Nothing kept free beside a game | `vm_window_test.cpp` |
| A damaged piece taken for a good one | `vm_rv32_test.cpp` |
| 16 bytes lost at each opening | `check_on_chip_send.py`, over a stand-in for the chip |
| The board run told to overlook lost memory | `check_board_regression.py` |

Not seen red yet: `wasm/sandbox/fifty.py` on a program that really leaks.

## The run on real boards

```bash
python tools/board_regression.py --ports COM8,COM9 --run <CI run>
```

It puts that run's build on each board, does the same list on all of them
side by side over the cable, and says beside the last version what is the
same, better, worse or broken. **It is run before every tag, and after a
change to the platform.** A step it could not try -- no card in the slot, no
network -- is "not tried", never passed, and what no cable can do is listed
at its end for a person. The first run is kept with `--keep`, on the version
that is out, so that 5.17 has something to stand beside. It has not been run
on a board yet.

<!-- SPDX-License-Identifier: GPL-3.0-or-later -->
<!-- SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit -->

---

*Part of [Braino!](https://github.com/iamankushpandit/Gume) by [iamankushpandit](https://github.com/iamankushpandit). Copyright © 2026 iamankushpandit, licensed [GPL-3.0-or-later](https://github.com/iamankushpandit/Gume/blob/main/LICENSE) alongside the code — reuse of this document, in whole or in part, must keep this attribution and stay under the same licence. See [NOTICE.md](https://github.com/iamankushpandit/Gume/blob/main/NOTICE.md).*
