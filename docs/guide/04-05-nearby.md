# The screens, page 5 of 10

[&larr; Back](04-04-the-admin-profile.md) &middot; [The screens](04-screens.md) &middot; [Contents](../../README.md#the-guide) &middot; [Next &rarr;](04-06-nearby-more.md)

<!-- page -->

### Nearby

<p align="center">
  <img src="../../docs/screens/nearby.png" width="420" alt="Nearby: who else is playing">
  <img src="../../docs/screens/nearby-pick.png" width="420" alt="Nearby: twelve ready-made names for a console, one of them already another's">
  <img src="../../docs/screens/nearby-name.png" width="420" alt="Nearby: typing a name, on a keyboard made for a d-pad">
  <img src="../../docs/screens/nearby-pick-tall.png" width="240" alt="Nearby: the ready-made names held upright">
  <img src="../../docs/screens/nearby-name-tall.png" width="240" alt="Nearby: the keyboard held upright">
</p>

**Off by default.** Turned on, the console listens for other Brainos in range
and shows who is there, which game they have open, and their best score for it.
When somebody's score beats the record on this device, a
[notice](04-08-lock-now.md#notices) says so for a few seconds.

**The notices leave a game alone.** The console says who is nearby once, a few
seconds after it starts. After that:

| What happens | What a player sees |
|---|---|
| A console turns up that has not been heard for an hour or more | A notice within seconds |
| One already known drops out and comes back | Nothing |
| Somebody changes game, or beats a score | Kept for one notice, at most every fifteen minutes, and only if it is still so |
| An invitation, a poke, a *Find* | A notice at once |

An administrator who would rather nobody is told what others play switches
**Settings → Nearby → Who is playing what** off (`set nearby_news off` on the
serial console). It changes what this console says, not what it sends, and the
list on the Nearby screen stays. Which consoles were heard, and when, is kept
in memory only and is gone when the console is switched off.

It is anonymous by construction. A peer is **four hex digits of its own
Bluetooth MAC** — the same id already used to name the device — and the only
other things that travel are a game index and a score. No player name, no
profile name, nothing profile-scoped is read by the feature at all. Two
players learn that *someone with a Braino nearby has 9 on Maze* and nothing
whatever about each other.

Two switches guard it, in this order: the **BLE beacon** must be on, and then
**Nearby** must be on. Turning the beacon off stands Nearby down with it. The
scan is passive, so listening never transmits anything.

**Consoles arriving together get one notice.** When several consoles come into
range at once -- a classroom switching on -- the console waits five seconds for
the rest and then says so once: *0BE1, 7E09 and 2 more are nearby*, with the
owner's own name for any console that has one. Pressing that notice opens
Nearby at the first console it named, which is where the administrator names
consoles. Pokes, finds and invitations still have a notice each.

**Your own tag is on the home screen.** While the beacon is on, the launcher
shows the four characters other consoles see this one as, beside the
Bluetooth rune at the head of the header's top row, so people in a room can tell
each other their numbers. It is read from what the beacon already sends, and
every player sees it, on every panel.

<p align="center">
  <img src="../../docs/screens/launcher-nearby.png" width="420" alt="Home screen on a 480x320 panel: the header's top row with this console's tag beside the Bluetooth rune, Wi-Fi, the battery and the clock, the padlock, speaker and gear under them, and between Prev and Next one notice naming three consoles that came into range">
</p>

<!-- /page -->

---

[&larr; Back](04-04-the-admin-profile.md) &middot; [The screens](04-screens.md) &middot; [Contents](../../README.md#the-guide) &middot; [Next &rarr;](04-06-nearby-more.md)

<!-- SPDX-License-Identifier: GPL-3.0-or-later -->
<!-- SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit -->

---

*Part of [Braino!](https://github.com/iamankushpandit/Gume) by [iamankushpandit](https://github.com/iamankushpandit). Copyright © 2026 iamankushpandit, licensed [GPL-3.0-or-later](https://github.com/iamankushpandit/Gume/blob/main/LICENSE) alongside the code — reuse of this document, in whole or in part, must keep this attribution and stay under the same licence. See [NOTICE.md](https://github.com/iamankushpandit/Gume/blob/main/NOTICE.md).*
