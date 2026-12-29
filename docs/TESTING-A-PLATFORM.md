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

There is one driver so far, `driver_pc.py`: the PC build, through the phones'
remote page.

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
  `cable`, `restart`, `stored`, `phones`, `panels`, `second`.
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
   already written.
3. **Say what it cannot do.** `cannot` is a dictionary, the ability and the
   reason in words: `{"phones": "the emulator has no network a phone could
   join"}`. A test that needs one of them is left out, and the run prints it
   with that reason, once where it would have run and again at the end. It is
   never counted as passed.
4. **Run `python tools/check_walk_parts.py`.** It fails on a driver with
   something missing and no reason, and prints which tests each one leaves
   out. Then run the walk, read the time each part took, and look at the
   pictures.

Before a platform's first release a person plays it by hand as well. No
emulator shows the real panel and its colours, how the touch feels, the
sound, Wi-Fi and Bluetooth, the battery or the real speed.

<!-- SPDX-License-Identifier: GPL-3.0-or-later -->
<!-- SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit -->
