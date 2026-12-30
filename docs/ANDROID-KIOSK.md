# Keeping an Android tablet on Braino

Braino on an Android tablet can be kept in front of the players at three
levels. Each one goes further than the one before it, and each one can be
undone. This page is for a person with the tablet, a USB cable and a PC.

**Not yet tried on a tablet.** Everything below was written from Android's
own documentation and the code in `host/android/`; none of the three levels
has been tried on the Meta Portal+, the Galaxy Tab A or any other device.
Braino runs on Android 7.0 and later, so nothing older applies.

| Level | How it is set up | What it stops | What it does not stop |
|---|---|---|---|
| 1. Home app | Chosen once, on the tablet | The Home button leaving Braino | The recent apps button, the notification shade, Android's Settings |
| 2. Screen pinning | Answered in Braino's setup or Settings, then in Android's own question | Leaving Braino by the Home and recent apps buttons, notifications, other apps opening over it | Android's own way out of a pinned screen, which still works |
| 3. Full kiosk (device owner) | A reset tablet and a cable | All of the above, with no question and no way out by gesture | Turning the tablet off with the power button |

## 1. The home app

Braino's manifest offers it as a home app. At its first start, if Android
does not already open Braino for Home, Braino asks Android to show its own
choice once:

- **Android 10 and later:** Android's question "Set Braino as your default
  home app?"
- **Android 7 to 9:** Android's page of home apps, where Braino is one of the
  list.

Braino chooses nothing for the person, and does not ask again. On many
tablets Android also asks by itself the first time Home is pressed after
Braino is installed, with a list of home apps and *Always* or *Just once*.

**To undo it:** Android's Settings, *Apps*, *Default apps*, *Home app*, and
choose the tablet's own launcher. On Android 7 to 9 the page may be called
*Home screen* or sit under *Advanced*.

## 2. Screen pinning

Pinning keeps Braino on the screen: no Home, no recent apps, no
notifications, no other app opening over it.

**Turning it on.** The first-time setup asks the administrator *Keep this
tablet on Braino?* after the Nearby step. Yes asks Android to pin Braino, and
Android asks its own question before it does. The administrator can change
the answer at any time in Settings, on the Admin tab, *Keep on Braino*. From
the serial console it is `set kiosk on` or `set kiosk off` once unlocked.

**What it does at every start.** With the answer Yes, Braino asks Android to
pin it each time it starts, and Android asks its question each time. With
No, Braino asks nothing. Nothing about pinning leaves the tablet: the answer
is kept with Braino's other settings.

**What still leaves a pinned screen.** Android's own way out, which depends
on the tablet:

- With navigation buttons: hold **Back** and **Recent apps** together (or
  **Back** alone on some tablets).
- With gestures: swipe up and hold.

If *Ask for PIN before unpinning* is on in Android's Settings, Android asks
for the tablet's lock screen PIN or pattern first. That is Android's lock
screen, not Braino's administrator PIN.

**Things to know:**

- Some tablets have screen pinning switched off in Android's Settings
  (*Security*, *Screen pinning*, or *App pinning*). Then Android refuses and
  Braino says so in its log. Switch it on there first.
- The Meta Portal+ has no navigation buttons, so Android's gesture may not
  exist on it. Turn pinning off in Braino's Settings, or over the cable:
  `adb shell am task lock stop`.
- A pinned tablet still sleeps, wakes and locks. After a wake it is still
  pinned.
- An incoming call or an alarm can still show over a pinned screen, as
  Android decides.
- An update of Braino ends the pin. It comes back at the next start if the
  answer is Yes.

**To undo it:** answer No in Braino's Settings, or use Android's own way out,
or `adb shell am task lock stop`.

**If none of those can be used** -- the administrator PIN is forgotten, or
the tablet has no way out of its own, as the Portal+ may not: turn the tablet
off and on. A restart always ends screen pinning. At the next start Braino
asks Android to pin it again, and Android asks its question: answer no, or
press its *Cancel*, and the tablet is not pinned. Untried on both tablets.

## 3. Full kiosk: Braino as the device owner

A device owner is the one app that manages a tablet, as a school or a shop
would. Braino uses this only to keep itself in front: Android allows its
pinning with no question, nothing leaves it by gesture, and Braino stays the
home app. Braino asks for no other power over the tablet.

**What the reset loses.** Android makes an app the device owner only on a
tablet with **no accounts on it**, which in practice means a tablet just
reset to its factory settings and set up without signing in. A reset erases
everything on the tablet: apps, photos, files, accounts and settings. Copy off
anything that is wanted first.

### Setting it up

1. Reset the tablet in Android's Settings (*System* or *General management*,
   *Reset*, *Erase all data*).
2. Go through Android's own setup **without signing in to any account**: skip
   the Google account and any maker's account.
3. Switch on developer options (Android's Settings, *About tablet*, tap
   *Build number* seven times), then *USB debugging* in them.
4. Connect the cable and install Braino from the PC:

   ```powershell
   powershell -File host/android/build.ps1 -Install
   ```

5. Make Braino the device owner:

   ```powershell
   adb shell dpm set-device-owner io.github.iamankushpandit.braino/.BrainoAdmin
   ```

   Android answers `Success: Device owner set to package ...`. An answer about
   accounts means one is still on the tablet: remove it in Android's Settings,
   or reset again.

6. Close Braino and start it again. Braino asks Android whether it is the
   device owner once, when it starts, so a Braino that was already running
   does not know yet:

   ```powershell
   adb shell am force-stop io.github.iamankushpandit.braino
   adb shell am start -n io.github.iamankushpandit.braino/.BrainoActivity
   ```

   It locks the screen to itself at once and at every start. The setup does
   not ask *Keep this tablet on Braino?* on such a tablet, because the answer
   is already given.

The power button still turns the tablet off: Android's power menu is kept.

### Giving the tablet back

In Braino's Settings, on the Admin tab, *Give the tablet back to Android*,
then *Tap again to give it back*. Braino stops being the device owner, the
screen is no longer locked, and Braino is no longer kept as the home app.
Nothing is erased. Braino stays installed and can then be removed like any
app.

### If Braino's Settings cannot be reached

The administrator PIN may be forgotten, or Braino may stop at every start.
These are the ways out that exist. **None of them has been tried on the
Meta Portal+ or the Galaxy Tab A**: read them all before making a tablet's
device owner, and keep the PC and cable that set it up.

- **Over the cable: end the lock, then reset.** On the PC that set the tablet
  up, with USB debugging still on:

  ```powershell
  adb shell am task lock stop
  adb shell am start -a android.settings.SETTINGS
  ```

  The first ends the lock; the second opens Android's Settings over Braino.
  From there, reset the tablet (step 1 above). Braino is still the device
  owner until the reset, and still the home app: pressing Home, or Braino
  starting again, locks the screen again. Untried.
- **A Braino that stops at every start.** When Braino stops, its lock ends
  with it, and Android starts it again as the home app, which locks again. A
  fixed build installed over it from the same PC is the way out: an update
  keeps it the device owner and needs no reset (see *Updates and removal*).
  Between two starts the commands above may also get through. Untried.
- **Safe mode.** Android started in safe mode runs no app but its own, so
  Braino does not start and nothing is locked; Android's Settings can then
  reset the tablet. How to start in safe mode depends on the tablet: on most,
  hold *Power off* in the power menu; on a Samsung, hold Volume Down while it
  starts. A tablet whose own home app was removed (as `host/android/CLAUDE.md`
  does on the Portal+ and the Tab A) may show no home screen in safe mode.
  Untried.
- **The recovery menu.** Every Android tablet has a recovery menu with
  *Wipe data / factory reset*, reached by holding buttons while it starts
  (on the Galaxy Tab A 8.0, Power, Home and Volume Up). A reset there erases
  everything, as any reset does, and ends the device owner. Because the
  tablet was set up with no account, Android asks for none after it. Whether
  the Portal+ offers this menu to its owner is not known. Untried.

`adb shell dpm remove-active-admin io.github.iamankushpandit.braino/.BrainoAdmin`
refuses a device owner unless the app is marked as a test app, which Braino
is not.

### Updates and removal

- **An update keeps it the device owner**, as long as it is signed with the
  same key, which `build.ps1` does on the same PC (see `host/android/CLAUDE.md`,
  "Signing"). An APK signed with another key does not install over it.
- **Braino cannot be uninstalled while it is the device owner.** Give the
  tablet back first, or reset it.
- A factory reset always ends it.

### Location, for Nearby play

Android lets an app listen for other consoles only while the device's location
is on. Switch it on before the lock: `build.ps1 -Install` does, and says so.
Braino's button to Android's location page may not open under the lock, which
lets no other app through; from the PC, on Android 9 and earlier,
`adb shell settings put secure location_providers_allowed +network` (or `+gps`)
does it, and on later ones `adb shell cmd location set-location-enabled true`.
Braino never reads where the device is.

## Which Android versions

| Android | Home app question | Screen pinning | Device owner |
|---|---|---|---|
| 7.0 to 9 | Android's page of home apps | Yes | Yes |
| 10 and later | Android's home app question | Yes | Yes |

The two tablets in this project are the Meta Portal+ (Android 9) and the
Galaxy Tab A 8.0 (Android 7.1). Neither has been pinned, reset or made a
device owner for this page yet.

<!-- SPDX-License-Identifier: GPL-3.0-or-later -->
<!-- SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit -->

---

*Part of [Braino!](https://github.com/iamankushpandit/Gume) by [iamankushpandit](https://github.com/iamankushpandit). Copyright © 2026 iamankushpandit, licensed [GPL-3.0-or-later](https://github.com/iamankushpandit/Gume/blob/main/LICENSE) alongside the code — reuse of this document, in whole or in part, must keep this attribution and stay under the same licence. See [NOTICE.md](https://github.com/iamankushpandit/Gume/blob/main/NOTICE.md).*
