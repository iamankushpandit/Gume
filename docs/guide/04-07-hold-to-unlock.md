# The screens, page 7 of 9

[&larr; Back](04-06-network-time.md) &middot; [The screens](04-screens.md) &middot; [Contents](../../README.md#the-guide) &middot; [Next &rarr;](04-08-notices.md)

<!-- page -->

#### Hold to unlock

A console in a bag or a coat pocket gets pressed constantly. A touch therefore
**lights the screen and nothing else**: it lands on a lock screen, and only a
deliberate **press-and-hold of about a second** on the unlock button hands the
device back to the screen underneath. A progress bar fills while you hold, so
it is obvious what the device is waiting for. The screen carries the
**Braino!** mark, a **flip clock** under it -- hours, minutes and seconds --
and the **battery level** in the corner, so somebody who finds the
device locked can see the time, what it is and whether it is about to die
without touching anything. Nothing drifts around the panel the way the
screen saver's wordmark does — this screen is up for seconds, not hours.

This is an accidental-touch guard, not a password. It is **nothing to do with
the admin PIN** — unlocking neither grants nor revokes admin, and you come back
to exactly the profile and screen you left, in the orientation you left them in.
It guards the screen saver and panel sleep alike, and it is deliberately
tolerant of the way a resistive panel drops contact mid-press: gaps of up to
150 ms do not restart the hold. If nobody unlocks within 12 seconds the device
goes back to sleep on its own.

On a television -- the Raspberry Pi -- **one press of OK** unlocks it. Many
televisions pass on a key of their remote as one short press, however long it
is held, and a console under a television is in no bag.

Turn it off in **Settings → Power → Hold to unlock** if you would rather any
touch went straight through. It is on by default, and like every device
setting it is global and admin-writable only.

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

<!-- /page -->

---

[&larr; Back](04-06-network-time.md) &middot; [The screens](04-screens.md) &middot; [Contents](../../README.md#the-guide) &middot; [Next &rarr;](04-08-notices.md)

<!-- SPDX-License-Identifier: GPL-3.0-or-later -->
<!-- SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit -->

---

*Part of [Braino!](https://github.com/iamankushpandit/Gume) by [iamankushpandit](https://github.com/iamankushpandit). Copyright © 2026 iamankushpandit, licensed [GPL-3.0-or-later](https://github.com/iamankushpandit/Gume/blob/main/LICENSE) alongside the code — reuse of this document, in whole or in part, must keep this attribution and stay under the same licence. See [NOTICE.md](https://github.com/iamankushpandit/Gume/blob/main/NOTICE.md).*
