# host/android/

Braino! on Android: **one APK for every Android device from 7.0 (API 24)
up**, on 64-bit and 32-bit ARM. Tried on the **Meta Portal+** (first
generation, codename `aloha`: Snapdragon 835-class, 15.6-inch 1920x1080,
Android 9) and a **Samsung Galaxy Tab A 8.0** (SM-T350, 32-bit, Android 7.1).
`src/` is compiled **unchanged**, exactly as `host/` compiles it for a
desktop and for the RG40XX V, into `libbraino.so`. The system's own
`android.app.NativeActivity` loads it, through a subclass that only passes on
the Home key. An APK here is a manifest, one native library and **three small
Java classes** -- `java/.../BrainoActivity.java`, that subclass;
`java/.../BrainoBle.java`, the Bluetooth API's callbacks (see Radios below);
and `java/.../BrainoScreen.java`, which hands the screen to Android while
Braino sleeps (see Sleep below).

```powershell
powershell -File host/android/build.ps1            # build/android/braino.apk
powershell -File host/android/build.ps1 -Install   # and install it on every device on adb
adb logcat -s braino                               # every [host]/[boot] line
```

**Nothing is built per device.** Android is one platform to an app written
in Java, whose bytecode the device compiles; Braino is native code, so three
things could have differed and none does:

- **The processor.** `build.ps1` builds `libbraino.so` twice, for
  `arm64-v8a` and `armeabi-v7a` (each in `build/android/<abi>/`), and packs
  both; Android installs the one the device runs. 32-bit alone would not do:
  newer devices run 64-bit code only.
- **The Android version.** Everything is built for API 24, and nothing above
  it is linked. Sound is OpenSL ES everywhere -- AAudio is Android 8 and up, and
  a library linked against `libaaudio.so` does not even load on 7 -- and the
  sensor manager is the call every version has. The Java classes are dexed for
  API 24 too; its Android 8 calls (`BrainoBle.Direct`) run only on a device
  that needs them, which is a Portal+ on Android 9.
- **The battery.** The reader is always built in. Whether a battery is fitted
  is asked at run time (`PowerProbe::batteryFitted()`, read into
  `Board::batterySensed()`): a tablet lets an app read its battery supply,
  and the Portal+ lets an app read none of its own, which is the same as
  having none -- no badge, no warnings, "None" in System Info.

Android 7.0 is the floor. Nothing older has been tried, and the NDK's
current libc++ and the JNI calls here are not promised below it.

Needs the Android SDK with `ndk;29.0.14206865`, `cmake;3.31.6`,
`build-tools;36.1.0` (its `d8` dexes the Java classes) and `platforms;android-36`,
and a JDK on `PATH` for `javac`, `jar`, `keytool` and `apksigner`. No Gradle,
no Android Studio project.

## Why an APK, and why it is still the whole device

The Portal+'s bootloader is locked with verified boot enforced (green); it
boots only Meta-signed images, and its download mode is Meta's own protocol
(USB `2EC6`), not fastboot. A whole-device image the way `rg40xxv/` builds one
cannot be booted on it. What Meta does allow is ADB, so Braino goes on as an
APK -- and the manifest makes that APK the device's **HOME** activity: what it
boots into and what every way back leads to. The packaging is an APK; the
player sees a Braino, not an app on someone else's home screen.

## What this build replaces

`CMakeLists.txt` includes `../cmake/BrainoSources.cmake`, the same source list,
pinned libraries and include roots as every host build, and swaps exactly
these from `host/src/`:

| `host/src/` | Here | Why |
|---|---|---|
| `HostPlatform.cpp` (SDL window, mouse, gamepad) | `src/HostPlatformAndroid.cpp` | The panel is the activity's window; the touch controller is the touchscreen |
| `HostI2s.cpp` (SDL audio queue) | `src/HostI2sOpenSLES.cpp` | An OpenSL ES buffer queue, which every Android has, with the same ~96 ms of buffer as the codec board's DMA ring |
| `HostMain.cpp`'s `main()` | `src/AndroidMain.cpp`'s `android_main()` | A NativeActivity has no `main()`; it calls the same `hostMain()` |
| `HostDrm.cpp` | not built | The window is the panel here |
| `HostWifiOs.cpp` (NetworkManager / wpa_supplicant) | `src/HostWifiOsAndroid.cpp` | Android owns the radio: `WifiManager` over JNI |
| `HostDevicePose.cpp` (no sensor, or `BRAINO_POSE`) | `src/HostDevicePoseAndroid.cpp` | The accelerometer says which way up the Portal is held |
| `HostNimBLE.cpp` (raw HCI socket) | `src/HostNimBLEAndroid.cpp` | Android refuses an app a raw HCI socket; its own Bluetooth API, over JNI |
| `HostScreenPower.cpp` (kernel backlight) | `src/HostScreenPowerAndroid.cpp` | An app may not touch the backlight; Android switches the screen off for it |

Everything else in `host/src/` and `host/shim/` is the desktop's own file.

## The panel

`HostPlatformAndroid.cpp` starts from `HostPlatform.cpp`'s `findPanel()` --
the largest whole UI scale that still leaves the 320x240 game canvas -- and
then lowers the scale until the short side is at least
`LauncherLayout::DENSE_PORTRAIT_MIN_W` (320), so a big screen gets the 3x3
portrait launcher the 4-inch board has. On the Portal+ that is **3**, a
**640x360** layout (it was 4 and 480x270, which held portrait to 2x2); on the
Galaxy Tab A **2**, **512x384**. A game is no smaller for it: its canvas is
fitted to the panel's height at either scale.

**The panel stays clear of what Android keeps.** A phone draws its three
navigation buttons, its accessibility button and its camera cutout over a
full-screen window -- on a Galaxy S24+ held sideways, over the launcher's A
to Z rail. `BrainoScreen.insets()` reads the window's insets (system, stable
and the cutout's safe area; the top only for a cutout, since the status bar
is hidden), `HostPlatform::begin()` waits up to a second for them, and the
panel is laid out in what is left and centred there (`OFF_X`, `OFF_Y`); the
rest of the window is black and touches there are clamped to the panel's
edge. A tablet with no on-screen buttons gets offsets of a few pixels.

The window is given its own size and the frame's format (`RGB_565`), so a
present is a row copy into the buffer `ANativeWindow_lock()` hands back, at
the panel's offset -- the same shape as `HostDrm`'s back buffer. An
unchanged frame is not presented again.
**The brightness setting is the screen's brightness.** The firmware's lamp
becomes the window's `screenBrightness` (`BrainoScreen.brightness()`, from
`HostAndroidScreen::setBrightness()`), which overrides Android's system
brightness while Braino is in front and needs no permission. It used to dim
the picture instead, on top of whatever Android's own brightness had drifted
to -- adaptive brightness, or the level left after the screen went off -- so
on the Portal+ the screen came back dim with the slider at the top, and
lowering the slider made it dimmer still. The picture is now darkened only
for the lamp going out, which is black. The activity is locked to landscape: every game is authored
against the landscape canvas.

## Sleep

**Asleep, the screen is Android's, and Android switches it off.** A handheld
build turns its backlight off through the kernel (`host/src/HostScreenPower.cpp`);
an app may not -- `/sys/class/backlight` is closed to it -- and the window holds
the screen on (`FLAG_KEEP_SCREEN_ON`) so that Android's timeout cannot blank it
before Braino's own. Until this was fixed, "asleep" was black frames under a lit
screen on a device that never slept: on the Galaxy Tab A, about 80 mA more
than Android's own screen-off, measured from the fuel gauge on the charger.

So `HostScreenPowerAndroid.cpp` answers the panel shim's Sleep In with
`BrainoScreen.release()`: the keep-on flag is cleared and the window's
`userActivityTimeout` is set to 0, which makes Android turn the screen off at
once (no sooner than its own minimum, 3 s on the Tab A and 10 s on the Portal),
exactly as it does for any idle app -- the lamp goes out and the device can
sleep. `userActivityTimeout` is hidden from the SDK and read by reflection;
where it is missing the screen still goes off, at the system's own timeout, and
the log says which. Sleep Out calls `BrainoScreen.hold()`, which puts the flag
back and, if Android had switched the screen off -- a Nearby poke wakes the
console with nobody touching it -- turns it on with a brief
`ACQUIRE_CAUSES_WAKEUP` wake lock.

**Waking is Android's, and then it is the firmware's.** The power button wakes
the tablet; on the Portal a tap does, because its touch controller sends a wake
key. The activity is flagged `DISMISS_KEYGUARD`, so a swipe-only keyguard is
passed straight to Braino (a PIN or pattern is still asked for). While the
firmware sleeps, each asleep poll asks Android whether the screen is on
(`PowerManager.isInteractive()`, at most every 200 ms). Once it has been seen
off and is on again, `HostPlatformAndroid.cpp` holds BOOT down for 300 ms --
two asleep polls -- and the firmware wakes exactly as a board does for that
key: to the hold-to-unlock screen, if the owner keeps it on. **Not on focus.**
The first version woke on the activity regaining the focus, and the Tab A woke
itself five seconds after every sleep: Samsung's keyguard takes the focus as
the screen goes off and, dismissed by the flag above, hands it straight back
with the screen still dark.

**The Home key is BOOT.** Android never hands an app the Home key; it asks
the home screen to come forward, and Braino is the home screen, so each press
arrives as a new HOME intent. `android.app.NativeActivity` drops those, which
is why the activity is `BrainoActivity`, a subclass whose one override,
`onNewIntent()`, calls a native that `HostScreenPowerAndroid.cpp` registers.
The press becomes the same 300 ms BOOT press as above: asleep it wakes, awake
it goes Home, as Back already did. Found on the Tab A, whose Home button did
nothing to a sleeping Braino with the screen held on.

**Android's "Stay awake" developer option overrides all of this** while the
device is on a charger: the screen stays lit, black. Turn it off to measure
sleep on a tablet plugged into a computer for `adb`. The Home key and a tap
still wake Braino in that state.

## Auto-rotate

The Portal+'s stand pivots the screen, and it has an accelerometer (a
BMA250E). The activity stays in landscape -- the window never turns, like a
board's panel -- and `HostDevicePoseAndroid.cpp` reports which way up the
device is held through `src/hal/DevicePose.h`. With Auto chosen in Settings,
which is the default wherever there is a sensor, the firmware's layout and
half-turn follow that pose: the launcher and the system screens stand up in
portrait, games stay landscape, and everything turns over with a half turn.

The sensor's queue is attached to `android_main()`'s looper, so its events
are read in `HostAndroid::pump()` on the firmware's own thread. A pose counts
once one edge has been lowest for half a second; flat on a table, the last
pose stands. Each change is logged with the gravity that decided it --
`[pose] portrait (gravity x=-9.6 y=0.4)` -- which is how to check that a
quarter turn one way is Portrait and the other Portrait 180.

## The sandbox kills, it does not refuse

Android runs every app under a seccomp filter, and a system call it forbids
is answered with SIGSYS: the process dies. Braino is the home activity, so
Android restarts it at once into the same call -- a loop of boot greetings.
Two calls on that list are made here: `settimeofday()`, by the firmware's NTP
sync once a saved network lets it run, and `mount()`, by `HostSleep.cpp` when
the panel sleeps. `src/HostSandboxAndroid.cpp` answers both as a desktop
answers a program that is not root -- -1 and `EPERM` -- through
`-Wl,--wrap=` in `CMakeLists.txt`, so neither reaches the kernel. Android
keeps the Portal's clock synced itself, and that is the clock the firmware
reads.

**A crash loop on the device is the first thing to look for here.**
`adb logcat -b crash` names the call -- "seccomp prevented call to
disallowed arm64 system call N" -- and the fix goes beside these two.

## Input

The first finger down is the FT6336U's one contact, followed until it lifts.
Android's Back key is the BOOT key, so it goes Home; it is consumed, so the
system never finishes the activity on it. A press lasts at least
`BACK_PRESS_MS` (150ms): a phone's Back sends down and up together, often in
one pump, and the firmware reads BOOT once a frame, so a quick press used to
be missed. Should Back reach the activity instead,
`BrainoActivity.onBackPressed()` treats it as the Home key.

## Radios and the network

- **Bluetooth is Android's, asked through its own BLE API.**
  `HostNimBLE.cpp` opens a raw HCI socket, which Android refuses an app
  ("Permission denied"). `src/HostNimBLEAndroid.cpp` replaces it and answers
  the same NimBLE slice (`host/shim/NimBLEDevice.h`) over JNI:
  `BluetoothLeAdvertiser` for the beacon, `BluetoothLeScanner` for Nearby.
  `BleBeacon` and `BleScanner` are unchanged above it -- scan records go to
  the scanner's own `onResult()`, so `BleBeacon::decode()` reads Android's
  peers as it reads a board's. Checked on the hardware, 2026-11-23: the Tab A,
  the Portal+ and ESP32 boards all list each other in Nearby.
- **The Portal+ declares no Bluetooth LE, so Braino goes to the GATT service
  itself.** Its controller speaks LE and the Bluetooth stack's `GattService`
  runs, but Meta's Android omits the `android.hardware.bluetooth_le` feature,
  and Android 9's `BluetoothManagerService` binds GATT -- the service every
  app's `BluetoothLeAdvertiser` and `BluetoothLeScanner` call -- only when
  that feature is declared. So `getBluetoothGatt()` is null for every caller,
  the shell included, and the framework's advertiser and scanner fail with a
  NullPointerException (scan error 3). The feature list is on the verified,
  read-only system partition. What *is* reachable is `GattService` itself: it
  publishes an intent filter, `android.bluetooth.IBluetoothGatt`, with no
  permission beyond the BLUETOOTH and BLUETOOTH_ADMIN it checks. So where
  `hasSystemFeature("android.hardware.bluetooth_le")` is false,
  `BrainoBle.Direct` binds to it and makes the calls the framework's own
  classes make -- `startAdvertisingSet`/`stopAdvertisingSet`,
  `registerScanner`/`startScan`/`stopScan`/`unregisterScanner` -- as raw
  `IBinder.transact()` calls with public Parcelables, answered through two
  `Binder` callbacks. The call numbers are Android 9's (read off the Portal's
  own `IBluetoothGatt$Stub`); a stack that answers differently fails to start
  and reads "Bluetooth unavailable", as before. The stack still lays out the
  advertisement and checks every permission. Two traps: the bind's answer
  arrives on the activity's main thread, which at start-up waits on the
  firmware's thread, so `init()` pumps the activity's events while it waits
  (blocking there deadlocked); and Meta's own `PlatformBluetoothService` is
  no alternative -- it offers only classic links (A2DP sink, AVRCP, input).
  Meta's Settings crashes opening its Bluetooth page (a null `PrintManager`),
  so the Portal's Bluetooth switch cannot be reached; it is on from boot.
- A device that declares LE but cannot advertise logs "scanning only", and the
  beacon's failed start shows as "Bluetooth unavailable".
- **Android takes no raw advertising bytes,** so `start()` reads the AD
  structures out of the beacon's buffer and asks for each: Flags are written
  by Android's stack, the manufacturer block goes through
  `addManufacturerData()` byte for byte, and the name -- which an app can send
  only as the adapter's own name -- is sent by **renaming the Bluetooth adapter
  to `Braino-<id>` while the beacon is on**, putting the owner's name back two
  seconds after it stops (the pause rides over the stop/start every payload
  change makes). The owner's name is kept in `bt-owner-name` in the app's
  private storage for exactly as long as it is lent, so a Braino killed
  mid-beacon -- an install, a crash -- still gives it back when the beacon
  next stops or fails to start. A `Braino-` name with no such file is one an
  earlier build lent and lost, and is never recorded as the owner's. Any other AD type in the buffer is refused rather than
  sent differently from what System Info shows. The three fill exactly 31
  bytes, which Android accepts.
- **The one Java class is mostly callbacks.** `AdvertiseCallback` and
  `ScanCallback` are abstract classes; native code cannot make an instance, no
  framework class implements them usefully, and the no-callback route
  (`startScan` with a `PendingIntent`) needs Android 8 and a receiver anyway.
  So `java/io/github/iamankushpandit/braino/BrainoBle.java` subclasses both and
  forwards every report to three natives that `HostNimBLEAndroid.cpp`
  registers with `RegisterNatives`. Its `Direct` class is the Portal's path
  above, and the only part with a mechanism of its own. The class is loaded through the activity's
  class loader -- `FindClass()` on a native thread looks only in the system's.
  `build.ps1` compiles it with `javac` and `d8` and adds `classes.dex`; the
  manifest says `hasCode="true"` for it.
- **The address on the air is Android's.** Android advertises from a private
  address it makes and rotates itself and does not tell an app, so System
  Info's BLE address reads "Private (Android)". The beacon's device id is the
  host build's own random radio id, as on every host build.
- **Scanning needs location, as Wi-Fi names do.** Android 6 and later deliver
  BLE scan results to an app only with `ACCESS_FINE_LOCATION`, which
  `build.ps1 -Install` grants. The device's location setting itself need not
  be on: the Tab A, with location off, hears consoles. Braino never reads a
  location. If the
  owner turns the beacon on while Android's Bluetooth is off, Braino turns it
  on, as the desktop build powers its controller up. **At boot Android is
  usually still turning it on** (`STATE_TURNING_ON`), and on the Tab A its own
  first attempt times out and its retry lands about 9 s in. So Braino does not
  ask a second time while it is coming on, and waits up to 15 s, inside the
  beacon's `Watchdog::Pause`. It waited 5 s once, and the beacon stayed off
  until the next boot.
- **Wi-Fi is Android's, asked through `WifiManager`.**
  `src/HostWifiOsAndroid.cpp` replaces `HostWifiOs.cpp` and answers the same
  contract over JNI: the link (name, signal, address, gateway) refreshed once
  a second on its own thread, a scan when the Wi-Fi app asks, and a join of
  the network the owner types there. Nothing is originated: Android already
  holds the link, and traffic still leaves only by the firmware's own flows.
- **The location permission, and why.** Android 9 shows an app the name of
  the network it is on, and what a scan found, only if it holds
  `ACCESS_FINE_LOCATION` and location is on. Braino never asks where the
  device is; the permission is what Android puts in front of Wi-Fi names.
  An app normally asks for it in one of Android's dialogs, which Braino, as
  the whole device, never shows, so `build.ps1 -Install` grants it
  (`adb shell pm grant`). Without it the link still works and the clock still syncs; the network's name reads
  empty and a scan finds nothing.
- **HTTP through libcurl, built here, HTTP only.** Android ships no libcurl,
  so `CMakeLists.txt` builds a pinned one with every optional feature off.
  `HostNet.cpp` is unchanged. The time zone lookup is plain HTTP and works;
  the update check is HTTPS and fails cleanly. Giving it TLS means choosing a
  library to trust with it, which is its own change.

The outbound flows are the firmware's, as on every host build: nothing in this
directory originates a request.

## Data

`HostPlatform::dataDir()` is the app's private storage
(`/data/data/io.github.iamankushpandit.braino/files/braino`): `nvs.txt`,
`radio-id` and the rest. No other app can read it, and it is removed with
Braino.

**The sealing key is there too, and that is deliberate.** `HostSecret` seals
the Wi-Fi network and the admin PIN with a key from the processor, because a
handheld's `nvs.txt` sits on a card any laptop reads. An Android app can read
no processor serial -- the Portal+ exposes none of `HostSecret`'s sources, and
SELinux is enforcing -- so this build defines `GUME_HOST_SANDBOXED_KEY` and the
key is 32 random bytes made once in `secret-key`, beside `nvs.txt`. The
package is not debuggable and keeps no backup, so not even `adb` reads either
file; a copy of `nvs.txt` that leaves without the key opens nothing. The log
line `[secrets] sealing with a key from the app's private storage` says which
it was.

## Making the Portal Braino's alone

`build.ps1 -Install` installs Braino; it does not take the device over. That
is three `adb` steps, done once per device, in this order -- Braino first, so
the Portal is never left without a home screen:

```powershell
adb shell cmd package set-home-activity "io.github.iamankushpandit.braino/.BrainoActivity"
```

The activity was `android.app.NativeActivity` itself until the Home key was
wired (see Sleep). A device set up before that has its home pointing at a
component that no longer exists, so run the line again after installing.

Then each of Meta's user-facing apps, and the stock ones Braino does not need,
removed for the device's user (`pm uninstall --user 0`): the package stays in
the system image, so nothing is destroyed.

```powershell
foreach ($p in "com.facebook.alohaapps.launcher","com.facebook.alohaapps.controlcenter","com.facebook.alohaapps.contacts","com.facebook.aloha.app.messenger","com.facebook.aloha.app.whatsapp","com.facebook.aloha.app.portalfeed","com.facebook.aloha.app.storytime","com.facebook.alohaapps.superframe","com.facebook.aloha.app.cameraeditor","com.facebook.portal.aiservice","org.chromium.chrome","com.android.camera2") { adb shell pm uninstall --user 0 $p }
```

Left alone on purpose: Meta's system services and device setup, which Android
needs to boot; Meta's Settings app, which holds the ADB switch and is
unreachable once its home screen and control panel are gone; and Android's
own `com.android.settings/.FallbackHome`, which shows for a moment at boot.

**Then every background service Braino does not need.** Meta's own
system services stay -- Android needs them to boot, and Meta's Settings holds
the ADB switch -- along with Android's core, Bluetooth, Wi-Fi and the network
helpers, location (Android puts it in front of every Bluetooth scan) and
Meta's Bluetooth and location helpers. Removed the same way, for the user, is
the list in `host/android/portal-removed.txt`:

```powershell
foreach ($p in Get-Content host/android/portal-removed.txt) { adb shell pm uninstall --user 0 $p }
```

Meta's analytics and its push and OTA services are among them: Braino sends
nothing about the player, and a device that is Braino's alone should not
either. Braino has its own keyboard, so the system's goes too. Checked by a
reboot into Braino with sound and Wi-Fi.

Any of them comes back with `adb shell cmd package install-existing <package>`,
and a factory reset restores the lot.

The boot logo is Meta's and stays Meta's: the first is the bootloader's
`splash` partition, the animation is `/system/media/bootanimation.zip` on the
verified, read-only system partition, and the boot animation reads no
writable path (`/oem` is read-only too). Braino's own splash follows it.

## A 32-bit Android 7 tablet: the Galaxy Tab A

The second Android device is a **Samsung Galaxy Tab A 8.0 (SM-T350)**:
Android 7.1.1 (API 25), a 32-bit `armeabi-v7a` processor, a 768x1024 panel
that is portrait by nature, and a battery. It runs the same APK as the
Portal+; what is different about it is read at run time:

- **The 32-bit library.** Android picks `lib/armeabi-v7a/` out of the APK.
  The manifest states no `<uses-sdk>`: `aapt2` would not override one, so
  `build.ps1` passes the minimum. `-Serial` picks one device for `-Install`.
- **The accelerometer is turned into the window's frame.** The activity is
  landscape and the tablet is not, so Android shows the window a quarter
  turn from the sensor's axes. `HostDevicePoseAndroid.cpp` reads
  `Display.getRotation()` once and turns gravity by it before deciding a
  pose; on the Portal+ the rotation is 0 and nothing changes.
- **The battery.** The handheld's reader (`host/src/HostBattery.h`) finds
  the power supply of type `Battery` in `/sys/class/power_supply` --
  readable by an app on this tablet, the MAX77849 gauge -- so
  `batteryFitted()` answers yes and the badge shows it.

The sealing key differs too, without a switch: Android 7 still lets an app
read the processor's `Serial` from `/proc/cpuinfo`, so `HostSecret` takes the
key from the hardware here, as a handheld does, and the log says
`[secrets] sealing with a key from /proc/cpuinfo`. Android 9 hides it, which
is why the Portal+ falls through to the private-storage key.

**Making it Braino's alone** is the Portal's procedure with Samsung's names:
`set-home-activity` first, then `pm uninstall --user 0` of the launcher
(`com.sec.android.app.launcher`), the browsers, the Play Store, Google's and
Samsung's apps and the preloaded third-party ones -- every package that
`cmd package query-activities -a android.intent.action.MAIN -c
android.intent.category.LAUNCHER` lists except Braino and Settings. Samsung
Email hides in `com.samsung.android.email.provider`. Then:

```powershell
adb shell settings put global policy_control "immersive.full=io.github.iamankushpandit.braino"
adb shell settings put secure lockscreen.disabled 1
```

The first hides the status bar while Braino is in front (`policy_control`
exists up to Android 10); the second boots past the swipe lock screen.

Then every background service Braino does not need, as on the Portal, from
`host/android/tab-a-removed.txt`: Samsung's extras, its account, cloud,
push, diagnostics, security-log and update agents, the factory test apps,
ANT+, printing, the extra fonts and both keyboards, and Google's services
framework, account login, backup, sync, feedback, speech and config
updater. Google Play services itself refuses an uninstall -- it is a device
administrator, for Find My Device, and Android will not remove one -- so it
is disabled instead, which is just as reversible:

```powershell
adb shell pm disable-user --user 0 com.google.android.gms   # back: pm enable
```

Android's core, Settings, the system UI, Bluetooth, Wi-Fi and the network
helpers, location, telephony's core, the key chain and certificates, the
package installer, Samsung's framework and its Knox and TrustZone core, the
setup wizards and Google's WebView stay. As on the Portal,
`install-existing` brings any package back and a factory reset restores the
lot.

**After a reboot this tablet drops off USB** until its cable is pulled and
put back: Windows loses it entirely, not just `adb`. Replug before deciding
anything is wrong with the build.

## Signing

`build.ps1` signs with a per-machine debug key at
`$env:LOCALAPPDATA\braino\android-debug.keystore`, made on first use and
**never committed** -- a key in a public repository signs for anyone. The same
key across builds is what lets `adb install -r` keep the profiles and scores.

<!-- SPDX-License-Identifier: GPL-3.0-or-later -->
<!-- SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit -->

---

*Part of [Braino!](https://github.com/iamankushpandit/Gume) by [iamankushpandit](https://github.com/iamankushpandit). Copyright © 2026 iamankushpandit, licensed [GPL-3.0-or-later](https://github.com/iamankushpandit/Gume/blob/main/LICENSE) alongside the code — reuse of this document, in whole or in part, must keep this attribution and stay under the same licence. See [NOTICE.md](https://github.com/iamankushpandit/Gume/blob/main/NOTICE.md).*
