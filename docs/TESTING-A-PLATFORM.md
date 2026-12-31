# The same tests on every platform

A test of Braino is written once: open Word Search, find the words, expect the
end card. What presses and what reads the screen is a **driver**, one for each
platform's emulator. A new platform brings its driver and is given the tests
there are.

| Layer | File | What it knows |
|---|---|---|
| The test | `tools/walk_test.py` | Braino: games, screens, players, the PIN |
| The words between | `tools/driver.py` | press, touch, what is on the screen, a picture, the console's cable |
| The driver | `tools/driver_<platform>.py` | how this emulator is started, pressed and read |

| Driver | What it plays | How |
|---|---|---|
| `driver_pc.py` | the PC build | the phones' remote page |
| `driver_esp32.py` | `env:qemu`, in Espressif's QEMU | the emulator's second serial port: keys, taps, and the screen in words |
| `driver_android.py` | an app built for Google's Android emulator (`tools/android_emulator.sh`) | `adb`: the page's port, Android's own touch and screenshot |
| `driver_pi.py` | the Raspberry Pi card itself, in QEMU (`tools/pi_qemu_smoke.sh`) | the serial console, so only the tests that need no more |

`python tools/walk_test.py <program> --on esp32` (or `android`, `pi`) walks
another platform than the PC; `--play wordsearch` plays one game there, `--only guest` or `--only
admin` that part of the walk.

## Writing a test

Put `@part` above it and give it to the walk's runner:

```python
@part(covers="app:settings", needs="keys controls")
def check_something(walk: "Walk"):
    walk.c.press("ok")
    ...

do(check_something, walk)
```

- **`covers`** is what a fault found here would be a fault of: `game:<id>`,
  `app:<id>`, `games`, `party`, or a word of `SHARED` in `tools/walk_parts.py`
  (`setup`, `launcher`, `players`, `idle` ...). It is what will let a change
  start only the tests it reaches.
- **`needs`** is what the platform must be able to do, by the names in
  `ABILITIES` in `tools/driver.py`: `keys`, `touch`, `controls`, `picture`,
  `cable`, `restart`, `stored`, `phones`, `theme`, `panels`, `second`, `radios`,
  `sound`, `unlock`. `tools/check_walk_parts.py` reads what the test calls
  and fails when one is missing. Every platform has the cable: `turn()` and
  `settle()` wait by it.
- A game's own play has `@plays("<id>", "keys")` alone on the line above its
  `@part`, and the walk runs it when it opens the game.

Never wait for a time: `settle()` and `turn()` wait for the program. Never
reach past the driver for a socket, a process or a file of the platform's; if
a test needs something the driver cannot be asked, that is a new method or a
new ability in `tools/driver.py`, answered by every driver.

## Writing a driver

1. **Find what the platform can be told and asked** in an emulator that runs
   on GitHub: a way to press, a way to read which controls are on the screen
   (the `[walk]` line, one JSON object a change, whose shape is at the top of
   `tools/driver.py`), a picture of the screen, and Braino's serial console.
   Whatever the firmware needs for this goes in a test build alone. No image
   a person installs may carry it.
2. **Write `tools/driver_<platform>.py`**: a class made from `Driver`, with
   `platform` (its name in the log), a constructor that returns once Braino can be pressed,
   and the methods under "what each platform does" in `tools/driver.py`. Give
   every line the program says to `hear()`; the waiting and the asking are
   already written. The class is `Console`, and beside it a `start(program)`
   gives what its constructor takes from what `--on` was given. Stopped with
   `stop()` and made again from the same, a `Console` has what the last one
   stored: that is how a test switches a console off and on.
   `stop()` asks the program once more first, so that a crash after the last
   answer is seen, and `restarts()` tells a restart from a crash. Prove it by
   killing the program, as `tools/pi_crash_test.py` and
   `tools/android_crash_test.py` do.
3. **Say what it cannot do.** `cannot` is a dictionary, the ability and the
   reason in words: `{"phones": "the emulator has no network a phone could
   join"}`. A test that needs one of them is left out, and the run prints it
   with that reason, once where it would have run and again at the end. It is
   never counted as passed.
4. **Run `python tools/check_walk_parts.py`.** It fails on a driver with
   something missing and no reason, and prints which tests each one leaves
   out. It also fails on a test the platform could do and no walk of it ever
   asks for. Then run the walk, read the time each part took, and look at the
   pictures. `--play` names games, and `--only` a section: `guest`, `admin`,
   `small` (the ring on what plays a game) or `splash` (every game started from
   its opening card). A section or a game that was asked for and ran nothing
   fails the run.

5. **Name the platform in `PLATFORMS`** in `tools/check_walk_parts.py`. The
   check fails while a folder of `host/` builds an image and is not there.

**A platform no emulator has** gets a reason in that table in place of a
driver, with the test that stands in for it. The Anbernic RG40XX V is the one
today: its card holds the same program, so `tools/walk_consoles_test.py`
starts the PC build with that console's profile, on a panel of its size.

Before a platform's first release a person plays it by hand as well. No
emulator shows the real panel and its colours, how the touch feels, the
sound, Wi-Fi and Bluetooth, the battery or the real speed. On the ESP32
boards `tools/board_regression.py` does what a cable can of that, on several at
once, before every tag and after a change to the platform.

<!-- SPDX-License-Identifier: GPL-3.0-or-later -->
<!-- SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit -->
