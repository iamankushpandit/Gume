# The screens, page 8 of 10

[&larr; Back](04-07-screen-saver-and-sleep.md) &middot; [The screens](04-screens.md) &middot; [Contents](../../README.md#the-guide) &middot; [Next &rarr;](04-09-scores.md)

<!-- page -->

#### Lock now

The padlock beside **Home** — and on the launcher's own header, in both
layouts — blanks the screen at once, without waiting for an idle timeout. It
is the same guard, reached deliberately: for a console being carried, handed
across a car seat, or dropped into a bag with a game still open.

The next touch lands on the same **Hold to unlock** screen above, and a
completed hold puts back the exact screen that was open. Pressing Lock
yourself is a request, so it produces the lock screen even if **Hold to
unlock** is switched off. Nothing is stored, no profile or score is touched,
and the tap is consumed by the shell — whatever sat under the padlock is not
pressed as well.

### The BOOT key is a Home button

The small **BOOT** key on the board — the one the ROM uses for serial download
mode — goes back to the launcher from any screen. It also wakes the panel and
dismisses the screen saver, exactly as a touch does. Useful when a small player
has wandered into a game and cannot find the way out, or when the top bar's
Home glyph is simply harder to hit than a physical key.

It is a shortcut and never the only way to do anything. Everything it reaches
is reachable by touch, so a board that does not wire the key behaves as it
always did. Two places ignore it on purpose: the **Hold to unlock** screen,
because a key pressed through the side of a bag is the accident that screen
exists to catch, and the launcher, where you are already home.

Holding it while the console starts is unchanged and has nothing to do with
this — that is a message to the chip's own ROM, which reads the pin at reset,
long before this firmware runs. **RESET**, beside it, cannot be given a job at
all: it pulls the chip's enable line, so there is no software on either side of
it to notice.

On the **Attaky Core** the power key's short press does what the on-screen
Lock button does: the screen goes dark and comes back to **Hold to unlock**.
Its long press switches the console off in hardware, as Attaky built it; the
firmware never sees that press and does nothing with it.

**Its keys work every screen, the way the RG40XX V's do.** The D-pad --
the gamepad's, or the Core's own -- moves a selector from control to control:
every button, tile, keyboard key and tab, and the header's Home, padlock,
speaker, gear and player name. **A** presses what it is on, **B** is Home,
**L1** and **R1** turn pages (**R1** goes on from a step of the first-time
setup too), **L2** mutes, **R2** locks, **Menu** goes to
the next tab (or Settings), and **Select + Start** held for three seconds
restarts. Pushing past the end of a row turns the page, and past the end of a
list scrolls it. A finger on the glass puts the selector away. It stops on
every square of every board too, so the board games play from the keys.

### Notices

A notice is a line or two that comes up by itself and goes again after a few
seconds: the battery is low, there is a newer Braino, another console nearby
has done something -- arrived, changed game, beaten a record, poked this one, asked it to a
game -- or a card of games has been put in or taken out. The offer of a tour,
made once to the administrator of a console that was in use before there was
a [first-time setup](04-01-the-home-screen.md#the-first-time-it-is-switched-on), is one too.

<p>
  <img src="../../docs/screens/notice.png" width="280" alt="Math with a notice in its top bar, where the title was: Battery low, time to charge. Home, the padlock, the speaker and the battery are where they always are, and nothing of the question or its answers is covered">
</p>

In a game, and on every other screen with a top bar, a notice takes **the
title's place in the bar**. Home, the padlock, the speaker, the gear, Wi-Fi
and the battery stay where they are and still work, and nothing of the screen
below is covered. The title and the clock come back when it goes.

On the home screen it is in the header, beside the player's name, where there
is room. On a small panel, or with the console upright, it is between Prev and
Next, where the page number was; and upright on the smallest panel it takes the
row with the Braino! mark, at the top. On the player picker, in a player's
pages in Profiles and in the first-time setup it takes the title's place, or
the copyright's; while the tour shows a picture of a screen, it is on the
tour's card. So a notice covers no button anywhere.

**A press on a notice puts it away**, and nothing under it is pressed. Three
do one thing more: an invitation asks whether to join that game, the arrival
of other consoles opens Nearby, and the offer of a tour starts it. Left
alone, every notice goes by itself.

As it comes and goes a notice redraws its own place and no more, so the rest
of the screen does not blink.

<!-- /page -->

---

[&larr; Back](04-07-screen-saver-and-sleep.md) &middot; [The screens](04-screens.md) &middot; [Contents](../../README.md#the-guide) &middot; [Next &rarr;](04-09-scores.md)

<!-- SPDX-License-Identifier: GPL-3.0-or-later -->
<!-- SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit -->

---

*Part of [Braino!](https://github.com/iamankushpandit/Gume) by [iamankushpandit](https://github.com/iamankushpandit). Copyright © 2026 iamankushpandit, licensed [GPL-3.0-or-later](https://github.com/iamankushpandit/Gume/blob/main/LICENSE) alongside the code — reuse of this document, in whole or in part, must keep this attribution and stay under the same licence. See [NOTICE.md](https://github.com/iamankushpandit/Gume/blob/main/NOTICE.md).*
