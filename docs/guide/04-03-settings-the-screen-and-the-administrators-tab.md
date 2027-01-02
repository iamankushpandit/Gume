# The screens, page 3 of 10

[&larr; Back](04-02-settings.md) &middot; [The screens](04-screens.md) &middot; [Contents](../../README.md#the-guide) &middot; [Next &rarr;](04-04-the-admin-profile.md)

<!-- page -->

**Admin** holds the PIN and **Recalibrate touch**. The calibration wizard runs
on its own only when nothing is stored, which leaves one hole it cannot fill: a
calibration that is *present but wrong* — drifted, or captured by a young player
tapping past the three targets — reports as fine and never re-runs, and the
only cure was a factory reset behind a touch target nobody could hit. This is
the way back. It is safe to press by mistake, because the wizard reads the
panel raw and replaces what is stored only if the new three-point fit succeeds;
time it out and the old calibration is still there. Boards with capacitive
panels have nothing to fit and say so instead of offering the button.

Game visibility is **not** here — it is per player, so it lives with the player,
under *Profiles → the player's pencil → Games*. See [The admin profile](04-04-the-admin-profile.md#the-admin-profile).

Brightness floors at **25%, not 0**, deliberately: at lower duty the panel is
unreadable and a player who took it to the bottom could not see the control
needed to undo it.

**The screen has four positions**, on one split button: *Landscape*,
*Portrait*, *Landscape 180* and *Portrait 180*. The right half of the button
turns the screen a quarter on and the left half a quarter back, so a step too
far is one tap to undo. The first two are the board the way its profile
describes it; the two marked 180 are the same pictures turned half a turn, for
an enclosure that holds the board the other way up. A case decides which way
up a board sits, and there are far more cases for these boards than this
project will ever draw. Touch follows the screen in all four.

**A device that knows which way up it is held has a fifth: Auto.** None of
the ESP32 boards has a motion sensor, so they never offer it. The Meta Portal+
does -- its stand pivots the screen -- and there Auto is the default: the
launcher and the system screens stand up when the device is turned to
portrait, and everything turns over with a half turn, exactly as if the
matching one of the four had been chosen. Games stay landscape in portrait,
as they do on every board. A device carried across a room does not turn at
every step: a pose counts once it has held for half a second, and a device
lying flat keeps the last one. Choosing any of the four turns Auto off and
fixes the screen there.

**A television has none.** It stands one way up, so a console whose only
screen is one -- the Raspberry Pi -- offers no orientation in Settings or the
setup, and is always drawn landscape and the right way up. A Pi that stored
*Portrait* or a 180 before that control went is drawn landscape too; what it
stored is left as it was, not rewritten.

On a device with a motion sensor the header also has a **rotation lock**,
beside the padlock and the speaker: two arrows chasing round a ring. Pressing
it stops the screen turning and keeps it the way it is held now; the arrows get
a slash through them, and Settings reads that position rather than Auto.
Pressing it again lets the screen turn again. It is Auto itself, not a second
switch, so it needs no PIN and the two cannot disagree; on the serial console it is
`set auto_rotate on|off`. The ESP32 boards have no motion sensor, so they have
no rotation lock either and their header is laid out as before.

To turn the screen for a case:

1. Choose the admin profile and open **Settings** (the gear).
2. On the **Device** tab, find the button beside the theme: it reads
   `< Landscape >` on a console that has never been changed.
3. Tap its **right half**. Each tap is a quarter turn: Portrait, Landscape 180,
   Portrait 180, and back to Landscape. The left half goes the other way.
4. Stop when the picture is the right way up for the case. Settings itself is
   always landscape, so it turns over on every second tap -- into Landscape
   180, and back out of Portrait 180 -- and stays put on the taps between.
5. Leave Settings. The choice is kept across restarts.

A console that is already upside down in its case can still be set this way:
touch lands where the picture is, whichever way up it is drawn.

**Portrait is for the menus; the half turn is for everything.** Every game is
authored against the fixed 320×240 landscape canvas, so Portrait changes the
home screen and the screens that follow it, and a game still opens in
landscape. Turning the screen over applies to the games too — landscape turned
over is still landscape. The setting is kept across restarts and cleared by a
factory reset; over a cable it is `set flip on` on the serial console.

**Admin** holds the PIN that guards the admin profile (see below), **Set up
again**, **Take the tour** and, on a resistive panel, the touch calibration.

Like everything else in Settings, the sound controls are **the admin's** —
the speaker belongs to whoever is in the room, so volume is a device setting
rather than a per-player one. Mute, beside the padlock on every screen, is
the exception: anyone can silence the console.

### Languages

The launcher, Settings and every other system screen come in **English,
Spanish, French, Hindi, Russian and Brazilian Portuguese**. *Settings -> Device* has a button with
the language's own name on it -- *Español*, *Français*, *हिन्दी*, *Русский*, *Português* -- and
pressing it changes every screen at once, with no restart. It is the console's
setting, like the theme, not a player's. The launcher sorts the games by their
names in that language, and its rail of letters follows.

**On Linux and Android the games are translated too** -- every question,
button, fact and result, the element, country and capital names included,
and the group games on the television and on the phones.
**On the ESP32 boards the games stay in English**, apart from their names and
the card each one opens with: the flash has no room for them
([docs/LANGUAGES.md](../../docs/LANGUAGES.md#what-the-games-cost) has the numbers).
What a game teaches stays as it is in every language: the GRE and Spanish
words, the crossword's words, the letters traced and signed. The keyboard is
Latin too: a player's name is typed in Latin letters whatever the language.
An answer is never cut short in its button, in any language: one that is too
long for a line goes onto two, and only then into the smaller letters.

**The translations are machine drafts that no native speaker has read yet**,
and every one is marked so in the files. If you speak one of these languages,
correcting it needs no programming: [docs/LANGUAGES.md](../../docs/LANGUAGES.md)
says how.

<!-- /page -->

---

[&larr; Back](04-02-settings.md) &middot; [The screens](04-screens.md) &middot; [Contents](../../README.md#the-guide) &middot; [Next &rarr;](04-04-the-admin-profile.md)

<!-- SPDX-License-Identifier: GPL-3.0-or-later -->
<!-- SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit -->

---

*Part of [Braino!](https://github.com/iamankushpandit/Gume) by [iamankushpandit](https://github.com/iamankushpandit). Copyright © 2026 iamankushpandit, licensed [GPL-3.0-or-later](https://github.com/iamankushpandit/Gume/blob/main/LICENSE) alongside the code — reuse of this document, in whole or in part, must keep this attribution and stay under the same licence. See [NOTICE.md](https://github.com/iamankushpandit/Gume/blob/main/NOTICE.md).*
