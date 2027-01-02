# The screens, page 2 of 9

[&larr; Back](04-01-the-home-screen.md) &middot; [The screens](04-screens.md) &middot; [Contents](../../README.md#the-guide) &middot; [Next &rarr;](04-03-settings-the-screen-and-the-administrators-tab.md)

<!-- page -->

### Settings

<p align="center">
  <img src="../../docs/screens/settings-device.png" width="360" alt="Settings: device">
  <img src="../../docs/screens/settings-device-180.png" width="360" alt="Settings: the screen turned half a turn">
  <img src="../../docs/screens/settings-power.png" width="360" alt="Settings: power and sleep">
  <img src="../../docs/screens/settings-sound.png" width="360" alt="Settings: sound and volume">
  <img src="../../docs/screens/settings-admin.png" width="360" alt="Settings: the admin PIN">
</p>

**Twenty-five themes**, chosen with the button beside *Theme* on the
**Device** tab; every screen follows the one chosen. **Colour-safe** is for
players who see colour differently -- red-green (deuteranopia, protanopia) or
blue-yellow (tritanopia): a right answer, a wrong one and the three kinds of
launcher tile differ in lightness as well as colour, and are checked through a
simulation of each of the three. The animation below is older than it and
than Coast:

<p align="center">
  <img src="../../docs/showcase/themes.gif" width="480" alt="The home screen in twenty-three of the themes in turn">
</p>

Four tabs. **Device** holds theme, the screen position, the case light, the BLE beacon,
the NTP resync interval, the Network button, the [language](04-03-settings-the-screen-and-the-administrators-tab.md#languages), the
Nearby switch, screen brightness, and a factory reset behind a two-tap confirm and the admin PIN. Nearby greys out and
reads *needs Beacon* while the radio is off — it rides on that radio, and a
switch that flips without doing anything is worse than one that says why.
Automatic NTP resync is **1–24 hours**, default **6 hours**; boot-time sync and
the Network screen's **Sync now** action stay immediate. **Power** holds
the idle policy, its two delays and the hold-to-unlock guard — see [Screen
saver and sleep](04-06-network-time.md#screen-saver-and-sleep). They were one screen until the sleep settings
arrived and there was nowhere left to put them. On a device that can suspend
— the RG40XXV, not the ESP32 boards, which have no way to be woken from it —
Power also has **Deep sleep**, off by default and changeable only by the
admin: after 15 minutes asleep the whole console suspends, which saves
battery, and then only the power button wakes it.

**Sound** holds the mute switch and the volume. Mute is a switch of its own
rather than volume zero, so the level survives being silenced and comes back
where it was; muting takes *everything*, including the startup phrase, and
leaves the case LED still flashing green and red. The volume slider is capped
below 100% and says so — **85** on the Freenove, **75** on the boards that
play through the ESP32's built-in DAC, **50** on the Attaky Core until
somebody has listened to it — because a control that relabelled its
ceiling as 100% would read better and lie. That ceiling is a hearing-safety
limit for a device held near a young player's ears, the counterpart of the 25%
brightness floor. It is stated per board because it depends on the amplifier
and the speaker: 85 was set by listening on the Freenove's own driver, and 75
by ear on the 2.8-inch boards, above which the speaker distorts without
getting meaningfully louder. Two test buttons sit under it, because setting a
volume you cannot hear while you set it is guesswork: one plays a cue, the
other says "Let's play Braino!". Each press of the minus or the plus beside it
plays a note at the new level. On a board with no audio path at all the tab says so plainly
rather than offering controls that do nothing — "this board cannot" and "you
have muted it" are different things to tell an owner — though every supported
board has one today. See [Sound](03-06-sound.md#sound).

The tab's last row is **Find alert**, which decides whether a *Find* from
another console makes this one ring. It is the one control here that stays live
while the console is muted, because muted is exactly the state it governs: on
**Ring** a find briefly unmutes the console so it can answer and mutes it again
afterwards; on **Quiet** the console still shows the notice and blinks its LED
and never makes a sound. See [Find my Braino](04-05-nearby.md#nearby).

**Admin** holds the PIN and **Recalibrate touch**. The calibration wizard runs
on its own only when nothing is stored, which leaves one hole it cannot fill: a
calibration that is *present but wrong* — drifted, or captured by a young player
tapping past the three targets — reports as fine and never re-runs, and the
only cure was a factory reset behind a touch target nobody could hit. This is
the way back. It is safe to press by mistake, because the wizard reads the
panel raw and replaces what is stored only if the new three-point fit succeeds;
time it out and the old calibration is still there. Boards with capacitive
panels have nothing to fit and say so instead of offering the button.

<!-- /page -->

---

[&larr; Back](04-01-the-home-screen.md) &middot; [The screens](04-screens.md) &middot; [Contents](../../README.md#the-guide) &middot; [Next &rarr;](04-03-settings-the-screen-and-the-administrators-tab.md)

<!-- SPDX-License-Identifier: GPL-3.0-or-later -->
<!-- SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit -->

---

*Part of [Braino!](https://github.com/iamankushpandit/Gume) by [iamankushpandit](https://github.com/iamankushpandit). Copyright © 2026 iamankushpandit, licensed [GPL-3.0-or-later](https://github.com/iamankushpandit/Gume/blob/main/LICENSE) alongside the code — reuse of this document, in whole or in part, must keep this attribution and stay under the same licence. See [NOTICE.md](https://github.com/iamankushpandit/Gume/blob/main/NOTICE.md).*
