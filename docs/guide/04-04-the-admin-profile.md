# The screens, page 4 of 10

[&larr; Back](04-03-settings-the-screen-and-the-administrators-tab.md) &middot; [The screens](04-screens.md) &middot; [Contents](../../README.md#the-guide) &middot; [Next &rarr;](04-05-nearby.md)

<!-- page -->

### The admin profile

<p align="center">
  <img src="../../docs/screens/profiles-pin.png" width="360" alt="The admin PIN prompt">
  <img src="../../docs/screens/settings-pin.png" width="360" alt="Setting a new admin PIN">
</p>

One profile is the **admin**, and it is guarded by a four-digit PIN. It carries
a small shield with a star in the profile picker, so the player who will be
asked for a PIN is seen before the tap rather than after it. The picker,
*Choose your profile*, shows each player as a round bubble with their first
letter in a colour of its own and their name below; the profile in use has a
ring round it. The Braino! mark is at the top and the players stand centred
under it as one group. There is always one for Guest. The first time Guest is chosen
after a start, the console says once that Guest's scores are not saved.

**Changing a player is the admin's alone.** In the admin's session -- the admin
the player in use -- the picker has a pencil beside each bubble, which opens
that player's menu, and a bubble with a plus that adds a player. For every
other player and for Guest there are only the bubbles: no pencil, no Add
Player, and nothing to press where they would be.

The PIN is asked for on the two routes *into* the admin's powers:

- switching to the admin profile,
- the first **pencil** or **Add Player** of each visit to the picker, which
  reach renaming, adding, each player's games, their theme and saver, and
  removing them. That PIN is good until the picker is left, a player is
  chosen or the console goes idle; every change checks it again by itself.

It is asked **every time**, including immediately after a correct entry.
"Already admin" is not evidence that the person now holding the device is the
one who typed the PIN — which is the entire situation this guards against, a
device handed to a player mid-session.

**The admin decides who plays what.** Game visibility is per player, set from
*Profiles → the player's pencil → Games*, and only the admin can change it. Anyone can open
the list and see which games are on or off — a player seeing that something is
switched off is fine, and better than a launcher that is mysteriously short —
and the checkboxes only respond to the admin who gave the PIN on that visit.
Before this the feature enforced nothing: a player opened their own row and
turned back on everything that had been hidden from them.

**Removing a player is also the admin's call**, because it destroys that
player's scores and mastery data permanently. Any player could previously delete
a sibling in two taps. Renaming and adding players were left open once; they
are the admin's too now, since a name is what the whole console calls a player.

**Settings is the admin's.** A player who is not the admin does not see
Settings, Wi-Fi or System Info at all: no tile for them in the launcher, and
no gear in the launcher's header or the top bar. The console is handed to a
player as a set of games, and the controls that change the device are not
part of that set. Signing in as the admin — Profiles, then the PIN — brings
all three back; leaving the admin profile takes them away again, and so does
the device going idle, which ends an admin session — a screen that was open
for the admin is not where the next player wakes up. A room playing on its
phones keeps the picture on, and the session ends at the idle time all the
same. Profiles stays visible to everyone, because it is how the admin gets
back in.

The device also refuses to **boot** into the admin profile: if admin was active
at power-off, the next boot drops to Guest. Home leaves the picker
with whatever profile is already active, so a remembered admin selection would
have handed out admin with no PIN at all.

The admin profile **cannot be removed** — the Remove button greys out on that
row and says why.

A fresh device ships with the admin profile **Admin** and the PIN **0000**,
and the [first-time setup](04-01-the-home-screen.md#the-first-time-it-is-switched-on) asks for both.
Change the PIN later from *Settings → Admin → Change admin PIN*: the present PIN is
asked first, then the new PIN is entered twice and is only written if both
entries match. A mistyped PIN stored anyway
would lock the owner out of their own device with no recovery short of a
factory reset.

What the PIN is **not**: it is a parental control, not a security boundary. It
is four digits, and anyone who can reflash the board can clear it. Three wrong
PINs over the USB cable or from phones mean a 30-second wait; on the console's
own screen there is no limit. It is sized to stop a player changing settings, not an
adversary.

<!-- /page -->

---

[&larr; Back](04-03-settings-the-screen-and-the-administrators-tab.md) &middot; [The screens](04-screens.md) &middot; [Contents](../../README.md#the-guide) &middot; [Next &rarr;](04-05-nearby.md)

<!-- SPDX-License-Identifier: GPL-3.0-or-later -->
<!-- SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit -->

---

*Part of [Braino!](https://github.com/iamankushpandit/Gume) by [iamankushpandit](https://github.com/iamankushpandit). Copyright © 2026 iamankushpandit, licensed [GPL-3.0-or-later](https://github.com/iamankushpandit/Gume/blob/main/LICENSE) alongside the code — reuse of this document, in whole or in part, must keep this attribution and stay under the same licence. See [NOTICE.md](https://github.com/iamankushpandit/Gume/blob/main/NOTICE.md).*
