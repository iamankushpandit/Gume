# The screens, page 7 of 10

[&larr; Back](04-06-nearby-more.md) &middot; [The screens](04-screens.md) &middot; [Contents](../../README.md#the-guide) &middot; [Next &rarr;](04-08-lock-now.md)

<!-- page -->

### Screen saver and sleep

<p align="center">
  <img src="../../docs/screens/screensaver.png" width="360" alt="Pong screen saver, with its clock">
  <img src="../../docs/screens/screensaver-flip.png" width="360" alt="The Flip clock screen saver">
  <img src="../../docs/screens/wakelock.png" width="360" alt="Hold to unlock">
  <img src="../../docs/screens/wakelock-tall.png" width="200" alt="Hold to unlock, Tall layout">
</p>

Seven savers, chosen in **Settings → Power**, where the one chosen plays in
a small window beside *Idle after* -- tap its left half for the previous one,
its right half for the next (or use the console's `saver_style`). That is the
console's saver; a player the administrator has given one of their own in
Profiles sees theirs:

| Saver | What it shows |
|---|---|
| **Pong + clock** (the default) | Pong that plays itself, the mark at the top and a flip clock along the bottom |
| **Pong** | The rally alone |
| **Flip clock** | A flip clock drawn in lines like the mark, one outlined card per digit (08:21:45) |
| **Analog clock** | A numbered dial, light on dark, with plain hands and a seconds hand that sweeps |
| **Digital clock** | Large figures in a colour that changes each minute, mirrored on the case LED |
| **Bounce** | The product mark on a card, bouncing off the edges and changing colour at each one |
| **Stars** | Flying through a field of stars |

<p align="center">
  <img src="../../docs/showcase/saver-pong-clock.gif" width="260" alt="Pong + clock: the rally, the mark at the top and a flip clock along the bottom">
  <img src="../../docs/showcase/saver-pong.gif" width="260" alt="Pong: the rally alone">
  <img src="../../docs/showcase/saver-flip.gif" width="260" alt="Flip clock: one outlined card per digit, the seconds card folding over">
  <img src="../../docs/showcase/saver-analog.gif" width="260" alt="Analog clock: a numbered dial with a sweeping seconds hand">
  <img src="../../docs/showcase/saver-digital.gif" width="260" alt="Digital clock: large figures with the seconds beside them">
  <img src="../../docs/showcase/saver-bounce.gif" width="260" alt="Bounce: the mark on a card, bouncing off the edges and changing colour">
  <img src="../../docs/showcase/saver-stars.gif" width="260" alt="Stars: flying through a field of stars">
</p>

In Pong the paddles sweep opposite ways; every rally speeds the ball up and
advances the colour, mirrored on the case LED. The **product mark** sits still,
in a dim shade of the rally colour, so it changes with every paddle hit; it is
the same artwork the case badge is cut from, carried in the firmware as a
one-bit mask. The clocks are drawn rather than typeset -- figures stroked with
a broad nib, full weight upright and finer across -- and only the card or the
figure that changed is repainted. A flip card turns as a flip card does: the
old upper leaf folds down onto the hinge, then the new lower leaf falls over
the old one. Under every clock is the whole mark, the brain with the name,
and the date; the still savers move a few pixels every few
minutes so that nothing stands on the same pixels all night. Touching any of
them returns you to **whatever you were doing** — not the home screen.

After the saver, the device **sleeps**: the backlight goes off and the panel
drops into its low-power state, which is what actually saves the battery — a
lit screen playing Pong to an empty room does not. A touch anywhere wakes it,
and you land back on the screen you left.

Three policies, set in **Settings → Power**:

| Policy | What happens after the idle delay |
|---|---|
| **Saver then sleep** | Pong runs, then the screen blanks after the sleep delay |
| **Sleep only** | The screen blanks straight away — no Pong |
| **Saver only** | Pong runs and the screen never blanks |

Both delays are configurable: **Idle after** (30s / 1m / 2m / 5m) is the wait
from the last touch, key or push of a stick, and **Sleep after** (15s / 30s /
1m / 2m / 5m) is how long the saver runs before the screen goes dark.

**Sleep is not `esp_deep_sleep`.** The CPU stays up so it can poll the touch
panel — there is no wake source wired for a true deep sleep on this board. But
it does less while asleep: the main loop drops from 50 Hz to 10 Hz, the
processor slows from 240 MHz to 80 MHz, and after five minutes asleep **Wi-Fi
switches off** until the next touch, which reconnects it while you unlock.
Bluetooth is left as it was, so a console that has the beacon on still shows
up in Nearby and can still be found. Leaving the Wi-Fi screen also puts the
radio's power saving back on; until 5.14.0 it stayed off until a restart. The
battery still drains while asleep, just far more slowly than with the screen
on.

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

<!-- /page -->

---

[&larr; Back](04-06-nearby-more.md) &middot; [The screens](04-screens.md) &middot; [Contents](../../README.md#the-guide) &middot; [Next &rarr;](04-08-lock-now.md)

<!-- SPDX-License-Identifier: GPL-3.0-or-later -->
<!-- SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit -->

---

*Part of [Braino!](https://github.com/iamankushpandit/Gume) by [iamankushpandit](https://github.com/iamankushpandit). Copyright © 2026 iamankushpandit, licensed [GPL-3.0-or-later](https://github.com/iamankushpandit/Gume/blob/main/LICENSE) alongside the code — reuse of this document, in whole or in part, must keep this attribution and stay under the same licence. See [NOTICE.md](https://github.com/iamankushpandit/Gume/blob/main/NOTICE.md).*
