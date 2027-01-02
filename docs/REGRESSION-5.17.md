# What 5.17's change of platform can break, and what would catch it

5.17 changes what is under every game: Wi-Fi and Bluetooth are really put
away when they are not needed, and brought back. A fault there can show
anywhere: in a game nobody touched, on one board of six, or after a night.

**A game from a card is a `game.wasm`, run by WebAssembly, as in 5.16.** A
runner of Braino's own, which would read a game's program from the card in
pieces, is written on a branch and on hold. It is not in Braino, and nothing
here says when it will be. What it could break is listed all the same, each
time as *on hold*, so that it is not worked out a second time.

This page lists what can break and the test that would notice. One of five words
stands in the last column:

- **CI**: a test on every pull request that reaches the code.
- **on hold**: the test is written, on the branch of the new runner, and counts
  once that is merged.
- **board**: only a real board can show it; `tools/board_regression.py` does.
- **hand**: only a person can.
- **GAP**: nothing would notice today.

[TESTS.md](TESTS.md) stays the list of what is promised. This page goes once
5.17 is out and its gaps have become tests there.

## The radios, put away and brought back

| What can break | What would notice | |
|---|---|---|
| The rest of 100 ms before Wi-Fi or Bluetooth is taken down is dropped, and a board crashes | `radio_rest_test.cpp`: the order and the waiting. That a board does not crash: `board_regression.py`, `bluetooth` and `wifi` | CI, board |
| A refused join is not asked again, and the console is off its network for hours | `join_again_test.cpp`, `internet_requests_test.cpp`; on the air, `board_regression.py`, `wifi`: back within a minute, or, on a board with extra memory, never off it for a game | CI, board |
| Wi-Fi comes back under a game still open, or never, after sleep, the saver or a game that failed | `wifi_away_test.cpp`: every order of reasons | CI |
| Memory lost each time a radio comes back | `board_regression.py`, `bluetooth` and `fifty`. No emulator has a radio | board |
| Sleep: Wi-Fi not put away after five minutes, or not back | `board_regression.py`, `long-sleep` | board |
| A request the console did not make before, or one with no network set up | `internet_requests_test.cpp`, `check_privacy.py` | CI |
| The beacon's bytes change | `beacon_payload_test.cpp`, `check_privacy.py` | CI |
| Consoles no longer hear each other once a radio has been away | By hand: two boards, a poke each way after a card game and after a sleep | hand |
| Phones lose a Raspberry Pi's or an RG40XX V's network over a card game | `phone_guard_test.py` and `own_network_join_test.cpp` hold the network; none opens a card game meanwhile | GAP |

## The new runner, on hold

None of this is in Braino, but for the last line.

| What can break | What would notice | |
|---|---|---|
| An instruction computes something else than the processor's own rules say | `vm_rv32_test.cpp`: every instruction, against a second machine | on hold |
| The same, on a 32-bit ARM or an ESP32 only | The Raspberry Pi Zero W's image starts in QEMU, but no game is run there. The runner's own test built for those processors | GAP |
| A piece is thrown out while it is in use, or the wrong one read | `vm_rv32_test.cpp`: random reads through every size of window | on hold |
| A damaged piece is taken for a good one | `vm_rv32_test.cpp` | on hold |
| The window is chosen larger than the memory allows | `vm_window_test.cpp`; on a board, `board_regression.py`: the least free memory | on hold, board |
| A game reaches outside its own memory, or has the console write into its program | `vm_rv32_test.cpp`; in the console `wasm/rv/check.py`, games `rvoutside`, `rvpointer` and `rvcalls` | on hold |
| A game that never returns, or calls itself for ever, keeps the console | `vm_rv32_test.cpp`; in the console `wasm/rv/check.py`, `rvnever` and `rvdeep`. On the ESP32's own code `wasm/stuck/on_chip.py` has such games for WebAssembly, which is what plays a card's games now | on hold, GAP |
| A call is missing from the one table, or stands at another number than the game maker's header says | `check_privacy.py`, as that branch has it: the same calls, in the same order | on hold |
| A game gives another sum on one console than on the others | `wasm/rv/check.py`'s `rvsums` works its sums out and says "all well", on the PC. The same game played by the emulated ESP32, Android's emulator and the Pi's image: nothing yet | on hold, GAP |
| Memory is lost at each opening | `wasm/sandbox/fifty.py` on the PC, `wasm/stuck/on_chip.py` on the ESP32's own code: fifty openings, of a `game.wasm`; `board_regression.py`, `fifty` | CI, board |

## The card

| What can break | What would notice | |
|---|---|---|
| A card from 5.16, with its `game.wasm`, no longer plays | The walk with card games opens one; `fifty.py` and `on_chip.py` open it fifty times | CI |
| A file cut short, changed, replaced, or from a later Braino | `vm_game_file_test.cpp` for the reader; `wasm/rv/check.py`: none of them is played | on hold |
| A card that is not FAT32 is taken for an empty slot, or mounted again and again | `card_format_test.cpp`: telling the two apart. The mount itself: by hand, with such a card | CI, hand |
| A card taken out while a piece is needed | `vm_rv32_test.cpp`: the runner stops the game where it stood and goes on from there once the card is back, with no call made twice and none left out. The console around it: to be added to `wasm/rv/check.py`. On a board, "Put the card back in": by hand | on hold, GAP, hand |
| A damaged picture is shown, or ends the game | `card_picture_test.cpp`, `wasm/rv/check.py`'s `rvshows`: "Picture not found" in its place, and the game goes on | on hold |
| Two cards hold a game of one name, and it reads from the wrong one | `wasm/sandbox/two_folders.py` | CI |
| A file nobody approved is played | `card_grant_test.cpp` for the rule; `wasm/rv/check.py`: another game under an approved one's name is not played | CI, on hold |
| A save is lost, or written over by nothing | `card_writes_test.cpp`, `card_best_score_test.cpp`, `card_saves_test.cpp` | CI |
| What the packer makes, no console plays | The walk with card games opens what `tools/pack_card_games.py` packed, the tool a release uses | CI |
| A card made for the new runner in an older console | By hand, with 5.16.0 on one board | on hold, hand |

## Everything else

| What can break | What would notice | |
|---|---|---|
| A built-in game or a screen, from less memory or changed drawing | Both walks, `env:qemu`'s walk of every screen, `check_frame_rules.py` | CI |
| The program no longer fits, or an update moves a player's settings | The builds; `check_docs.py`. An update over 5.16.0 with players on it: by hand | CI, hand |
| Speed: a dot traced from a card, a frame, the sound during a read | `board_regression.py` measures only how long a game takes to open | GAP, hand |
| A board that loses a little every hour | `board_regression.py` for minutes. A night: by hand | hand |
| The game maker makes a file no console plays | Its own tests, on the new runner's branch | on hold |

## A skipped job looks like a passed one

`verify` takes a job that was left out for one that passed. So a change to the
runner, the radios, the calls or the packers has to start every job, and
`tools/check_ci_inputs.py` holds that: its table `PLATFORM` names the folders,
the new runner's `src/vm/` among them, and fails when a change to one would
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
| The board run cannot start: one name for two things, which stopped it on a real board while the check was green | `check_board_regression.py`, which now runs it as it is typed |
| The board run calls a good board broken: one with Nearby chosen and its beacon off, or one whose saver or lock screen is up; or it leaves a setting changed and does not say so, when the cable is lost, on Ctrl+C or when its window is closed | `check_board_regression.py` |
| A board that keeps Wi-Fi on for a game and loses its network there, or stops Wi-Fi after all, or is not back after sleep | `check_board_regression.py` |
| A quiet port not asked again, or asked with an empty line; a console in its saver, or asleep at once, called broken; a refused PIN sent again; one lock for every board; a console that was not woken called fine | `check_board_regression.py` |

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
at its end for a person.

It ran on boards for the first time on 31 December 2026, on three of them with
a build of the radios' branch: start, settings and idle on the Freenove
FNK0104B, and then the whole list on the Attaky Core and the E32R40T, where
start, settings, idle and bluetooth were fine. There was no card in any of
them, so nothing that opens a game has been tried yet. What came of it:

- **The ESP32-S3's own USB port now and then holds a line back** until the
  board writes its next one: one reply in 120, by 20 seconds. The run called
  the board broken for it. It now asks again and says so in the report.
- **A console asleep is woken over the cable only by a game from a card.**
  Without one the run still sees it go to sleep and put Wi-Fi away; the waking
  is then for a person.
- **A board may be in its screen saver when the run comes to sleep**, and one
  that is up follows only *saver, then sleep*. The run told it to sleep without
  the saver, and called an E32R40T broken for staying awake. It goes through
  the saver now.
- **A console may sleep the moment it is told to**, among the answers to the
  settings. The run listened only after them, and called an Attaky Core broken
  that was asleep. It now looks from before the first.
- **The slowest frame was about 1.36 seconds on both, and the run made it.**
  Asked over the cable what is on the card, with no card in the slot, the
  console tries twice to start one, inside one frame. It is not the radios. The
  report has a line for the slowest frame now, because the console itself says
  nothing under three seconds, and says so where there was no card. The figure
  counts from the board's last start.
- **Reading a board takes a lock for its port alone**, so a build elsewhere
  does not hold it up. The PINs can come from a file outside the repository,
  `--pin-file`, because boards have different ones.

**A board with extra memory keeps Wi-Fi on while a card game is open** (the
Freenove FNK0104B and the Attaky Core), from 5.17 on. There is no
return to time there: the run opens the game six times, the console says at
each whether it is on its network, and once it is not, the board is broken. A
network lost and found again between two openings is not seen. This part has run
on a made-up board only.

**Nothing is left changed unsaid.** A lost cable is tried again for a quarter
of a minute, and Ctrl+C puts every board back before the run ends. Where that
cannot be done the report names each setting and what it was. The same is
written to `build/board-regression/left-<board>.json` before the first change,
because a closed window gives no chance to do anything: the next run on that
board stops and asks for `--put-back` first.

**Who plays:** a player the game was given to. The administrator is made Guest
when the console goes idle or starts again, and Guest is given no game. A board
that stays in its boot loop after a build is written, as the E32R40T can, is
brought back as the flashing tool does it; where that fails the report says so
and what to do.

None of this has run on a real board yet. The figures are two more: the memory
a game has once Wi-Fi is away for it, which 5.16 does not say.

No figures are kept in the repository yet: those would be 5.16.0's, the version
that is out, and it has not been run. Two runs are compared with `--compare`
and `--beside`.

<!-- SPDX-License-Identifier: GPL-3.0-or-later -->
<!-- SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit -->

---

*Part of [Braino!](https://github.com/iamankushpandit/Gume) by [iamankushpandit](https://github.com/iamankushpandit). Copyright © 2026 iamankushpandit, licensed [GPL-3.0-or-later](https://github.com/iamankushpandit/Gume/blob/main/LICENSE) alongside the code — reuse of this document, in whole or in part, must keep this attribution and stay under the same licence. See [NOTICE.md](https://github.com/iamankushpandit/Gume/blob/main/NOTICE.md).*
