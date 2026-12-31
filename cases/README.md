# Cases

Printable enclosures, one folder per board.

A case is **not required** for a board to be supported. Firmware support is
decided by `platformio.ini` and `include/boards/<id>.h`, and a board with no
folder here is a perfectly good port. This directory exists because the person
most likely to build this is someone who has never designed an enclosure and
does not want to — handing them a bare board with a battery taped to the back
is a worse package than handing them a file they can print. So: a case is
encouraged, and its absence is not a defect.

```
cases/
  <BOARD_NAME>/          exactly the -D BOARD_NAME string from platformio.ini
    README.md            print settings, hardware needed, what fits and what doesn't
    preview.png          a render or a photo of the printed parts
    *.stl                the meshes, ready to slice
    *.3mf                optional: the project with slicer settings intact
```

| Board | Case | Notes |
|---|---|---|
| [E32R28T-1](E32R28T-1/) | Complete shell: front tray, back plate with a 20 mm speaker grille, four printed clips | Printed and fitted. No metal hardware — it replaced a screwed shell that wanted $5.36 of M3 per unit. Fits the other 2.8-inch boards too |
| [ESP32-2432S028R](ESP32-2432S028R/) | — | The 2.8-inch boards share an outline: print [E32R28T-1](E32R28T-1/) |
| [ESP32-2432S028-inv](ESP32-2432S028-inv/) | — | Same |
| [ESP32-2432S028-st7789](ESP32-2432S028-st7789/) | — | Same |
| [E32R32P](E32R32P/) | Front shell with printed fasteners, back plate with an 8 Ω speaker grille | Printed and fitted; print settings not recorded yet |
| [Raspberry Pi Zero](RaspberryPi-Zero/) | TheGreengo's ventilated case for the Zero 2 W, VICLER's snap-fit case for the Zero W and WH, both on MakerWorld | Not this project's designs, each under its designer's own licence |
| [E32R40T](E32R40T/) | Front shell, back plate and four printed fasteners on one plate | Printed and fitted; print settings not recorded yet |

## A case that holds the board another way up

The firmware assumes nothing about which way up a board ends up. *Settings →
Device* turns the screen to any of four positions — landscape, portrait, and
each of those turned half a turn — and touch follows it. So a case drawn for
another firmware, or one that puts the USB socket at the top, works as it is:
choose the position once and it is kept. Games are always landscape, so a case
that stands the board in portrait gets upright menus and games on their side.
If your case wants one of the turned positions, say which in its README.

## Adding a case for your board

0. If a board already has a case that fits it -- the 2.8-inch boards share
   one -- give it a folder holding a README that points at that one, rather
   than a second copy of the mesh. A builder still gets a folder named for the
   board in their hand, which is the point of the naming, and there is only
   ever one file to fix.
1. Create `cases/<BOARD_NAME>/`, using the same string the firmware reports —
   the `-D BOARD_NAME=\"…\"` value in `platformio.ini`. The About app shows it
   on the device, so a builder can match a folder to the thing in their hand.
2. Put the meshes in as **STL**, and the slicer project alongside them if you
   have one. STL is what every slicer opens; a 3MF is what lets someone
   reproduce your print rather than guess at it.
3. Write the folder's `README.md`. The parts of it that matter are the ones a
   printer cannot infer: layer height, whether supports are needed, what
   fasteners you used, how the battery is held, and — most useful of all —
   **what you got wrong on the first print**.
4. Include a picture. A render from the slicer is fine; a photo of the printed
   case with the board in it is better.
5. Add a row to the table above.
6. Say whether you have actually printed and fitted it, or whether it is
   modelled from a drawing. Both are worth having. Confusing the two wastes
   someone else's filament.

Cases are covered by the same contribution route as the firmware — fork, branch
off `dev`, open a pull request. See [CONTRIBUTING.md](../CONTRIBUTING.md).

Model files in this directory are released under the same licence as the rest
of the project unless a folder's own README says otherwise.

<!-- SPDX-License-Identifier: GPL-3.0-or-later -->
<!-- SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit -->

---

*Part of [Braino!](https://github.com/iamankushpandit/Gume) by [iamankushpandit](https://github.com/iamankushpandit). Copyright © 2026 iamankushpandit, licensed [GPL-3.0-or-later](https://github.com/iamankushpandit/Gume/blob/main/LICENSE) alongside the code — reuse of this document, in whole or in part, must keep this attribution and stay under the same licence. See [NOTICE.md](https://github.com/iamankushpandit/Gume/blob/main/NOTICE.md).*
