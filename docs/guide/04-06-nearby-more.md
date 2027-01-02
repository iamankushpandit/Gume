# The screens, page 6 of 10

[&larr; Back](04-05-nearby.md) &middot; [The screens](04-screens.md) &middot; [Contents](../../README.md#the-guide) &middot; [Next &rarr;](04-07-screen-saver-and-sleep.md)

<!-- page -->

**Poke.** Each peer in the list carries a *Poke* button. Pressing it nudges that
console: a [notice](04-08-lock-now.md#notices) on it says who poked it, and it makes a sound. So
do an invitation to a game and a *Find*, below: each is a person asking for
your attention. Everything else Nearby raises is news about the room, and
silent.

Two honest details about how it works, because the mechanism is visible and
should be:

- **A poke is a broadcast, not a message.** The beacon is non-connectable
  advertising, which has no addressing at all: every Braino in range hears that
  `A4F2` poked `B1C3`, and only `B1C3` reacts. The only identifier involved is
  the target's own four hex digits — the id that device is already broadcasting
  about itself every second.
- **It borrows the score's bytes for six seconds.** The payload with Nearby on
  is *exactly* the 31 legal bytes, so there is nowhere to append a poke. While
  one is on air the best-score field is simply not sent; the game stays visible
  and peers keep the last score they heard rather than showing a zero. It is
  transmitted repeatedly for those seconds because a listener's scan windows
  have gaps, and a nonce makes sure the target reacts exactly once no matter how
  many copies it hears.

**Find my Braino.** Beside each peer's *Poke* there is a *Find*, and it is the
one to press when the console is not in the room you are in. The far end does
not blip once and hope somebody is looking at it: it **rings a bell every
second and a half for twenty seconds, blinks its case LED, and lights its
screen**, so you can walk towards it. Any touch, or the BOOT key, stops it; so
does the twenty seconds running out.

Three things worth knowing, because they are the difference between a feature
that works when you need it and one that does not:

- **It will unmute a muted console, and mute it again afterwards.** A console
  that has been silenced is exactly the one you cannot find, so a find flips
  the switch to answer and puts it back the moment the alert ends. If you would
  rather it never did that, **Settings > Nearby > Find alert: Quiet** leaves the
  notice and the LED and takes the bell -- and with it the unmuting.
- **It wakes the screen even from sleep**, arriving at the lock screen if you
  use hold-to-unlock, which is the screen that shows the wordmark and the
  battery, and which stays up for as long as it rings. It puts itself back to
  sleep if nobody picks it up.
- **It sends nothing new.** A find is the same poke on the same beacon with one
  spare flag bit set: no extra bytes, no new kind of data, and the same
  broadcast caveat as a poke -- everyone in range hears who is looking for
  whom, and only the named console rings.

**Naming a device.** A tag like `A4F2` says nothing about whose console it is,
so the admin can label one, and the list and the poke notification then say the
name instead. **Twelve names are ready to pick with one press** -- Fox, Panda,
Kitchen, School -- drawn in the console's language, with one that another
console already has dimmed. *Type a name* opens a keyboard for anything else,
up to 10 characters, laid out for a remote or a d-pad: an arrow past an edge
comes in at the other side, Delete and OK end the rows of letters, and the
digits are behind *123*. "Panda" takes 22 presses there instead of 41. The **tag stays visible beside it**,
because the tag is what actually travels and what that console calls itself; if
a label ends up on the wrong device, the tag is the only way to notice.

That label **never leaves this device**. The beacon builds its advertised name
from the family id and the hardware id and does not read the label table at
all, so what goes on air is identical byte for byte whether every peer is named
or none is. It is the same idea as naming a contact in your own phone: your
word for someone else's device, held locally. Storing is not collecting, and
the list of what leaves the device is unchanged.

Names are **global to the device and admin-only**: the other consoles in the
room are the same consoles whoever is holding this one, and a label every
player sees should not be writable by any player. OK on an empty name forgets
the console's. A name typed earlier that is the same as a ready-made one
is shown translated too.

The list scrolls, with a scroll bar, once there are more peers than fit.

### Network & Time

<p align="center">
  <img src="../../docs/screens/network-time.png" width="360" alt="Network and Time">
  <img src="../../docs/screens/timezone.png" width="360" alt="Time zone picker">
</p>

Wi-Fi exists **only** to set the clock, and the check mark beside the time says
that it has been checked since the console was started. The time zone is detected from the
public IP at each start-up and Sync until a zone is picked; the picker overrides it with named zones carrying
POSIX rules (`CST6CDT,M3.2.0,M11.1.0`), so daylight saving is handled without
anyone touching it in March and November.

<!-- /page -->

---

[&larr; Back](04-05-nearby.md) &middot; [The screens](04-screens.md) &middot; [Contents](../../README.md#the-guide) &middot; [Next &rarr;](04-07-screen-saver-and-sleep.md)

<!-- SPDX-License-Identifier: GPL-3.0-or-later -->
<!-- SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit -->

---

*Part of [Braino!](https://github.com/iamankushpandit/Gume) by [iamankushpandit](https://github.com/iamankushpandit). Copyright © 2026 iamankushpandit, licensed [GPL-3.0-or-later](https://github.com/iamankushpandit/Gume/blob/main/LICENSE) alongside the code — reuse of this document, in whole or in part, must keep this attribution and stay under the same licence. See [NOTICE.md](https://github.com/iamankushpandit/Gume/blob/main/NOTICE.md).*
