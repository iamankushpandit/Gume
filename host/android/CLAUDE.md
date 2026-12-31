# host/android/

Braino! on Android: **one APK for every Android device from 7.0 (API 24)
up**, on 64-bit and 32-bit ARM. Tried on the **Meta Portal+** (first
generation, codename `aloha`: Snapdragon 835-class, 15.6-inch 1920x1080,
Android 9) and a **Samsung Galaxy Tab A 8.0** (SM-T350, 32-bit, Android 7.1).
`src/` is compiled **unchanged**, exactly as `host/` compiles it for a
desktop and for the RG40XX V, into `libbraino.so`. The system's own
`android.app.NativeActivity` loads it, through a subclass that only passes on
the Home key. An APK here is a manifest, one native library, one resource
file and **eight small Java classes** -- `java/.../BrainoActivity.java`, that subclass;
`java/.../BrainoBle.java`, the Bluetooth API's callbacks (see Radios below);
`java/.../BrainoScreen.java`, which hands the screen to Android while
Braino sleeps (see Sleep below); `java/.../BrainoHotspot.java`, a
local-only hotspot for phones on a tablet with HDMI and no network (see Input below); and `java/.../BrainoCards.java`, the
removable volumes a card's games are on (see Games from a card below);
`java/.../BrainoKiosk.java` with `BrainoAdmin.java`, keeping the tablet on
Braino (see Keeping the tablet on Braino below); and
`java/.../BrainoHear.java`, whether Android lets Braino hear other consoles
(see Radios below).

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
| `HostI2s.cpp` (SDL audio queue) | `src/HostI2sOpenSLES.cpp` | An OpenSL ES buffer queue, which every Android has, with the same ~96 ms of buffer as the codec board's DMA ring; the volume is Android's media volume (`src/HostSystemVolumeAndroid.cpp`) |
| `HostMain.cpp`'s `main()` | `src/AndroidMain.cpp`'s `android_main()` | A NativeActivity has no `main()`; it calls the same `hostMain()` |
| `HostDrm.cpp` | not built | The window is the panel here |
| `HostWifiOs.cpp` (NetworkManager / wpa_supplicant) | `src/HostWifiOsAndroid.cpp` | Android owns the radio: `WifiManager` over JNI |
| `HostDevicePose.cpp` (no sensor, or `BRAINO_POSE`) | `src/HostDevicePoseAndroid.cpp` | The accelerometer says which way up the Portal is held |
| `HostNimBLE.cpp` (raw HCI socket) | `src/HostNimBLEAndroid.cpp` | Android refuses an app a raw HCI socket; its own Bluetooth API, over JNI |
| `HostScreenPower.cpp` (kernel backlight) | `src/HostScreenPowerAndroid.cpp` | An app may not touch the backlight; Android switches the screen off for it |
| `HostHotspot.cpp` (the image's `braino-hotspot` script) | `src/HostHotspotAndroid.cpp` | An app may not make an access point; it asks Android for a local-only hotspot instead, when `HotspotPolicy` says so |
| `HostConsoleDetect.cpp` (device tree, `/etc/braino/consoles`) | `src/HostConsoleDetectAndroid.cpp` | An app reads no device tree; the device's name is matched against `consoles/*.conf`, compiled in |
| `HostCardFolders.cpp` (`$BRAINO_APPS`) | `src/HostCardFoldersAndroid.cpp` | Android mounts the cards; its removable volumes are where a card's games are |
| `HostLauncherText.cpp` | `src/HostLauncherTextAndroid.cpp` | The launcher's titles are sized for the way up the tablet is now (`LauncherText::perOrientation()`) |
| `HostTypeZoom.cpp` | `src/HostTypeZoomAndroid.cpp` | On a stretched game canvas the larger sizes of text grow less, so a quiz's help, question and answers are one family (`TypeZoom::onStretch()`), and grown text is centred on what is drawn (`placesGrownCell()`; card 131) |
| `HostLevelReach.cpp` | `src/HostLevelReachAndroid.cpp` | The tablet has a brightness and a volume of its own; where Braino's slider does not reach them, Settings says so (`LevelReach`, issue 155) |
| `HostDeviceIdentity.cpp` | `src/HostDeviceIdentityAndroid.cpp` | An app reads no processor serial; the identity comes from what Android gives it |
| `HostEvdevKeys.cpp` | not built | An app reads no `/dev/input`; Android hands it the keys |
| `HostScreenPin.cpp` (nothing to pin) | `src/HostScreenPinAndroid.cpp` | Android's screen pinning and device owner, through `BrainoKiosk` |
| `HostHearNearby.cpp` (nothing in the way) | `src/HostHearNearbyAndroid.cpp` | Android's location permission and switch stand before every scan; what they say, the question and the page, through `BrainoHear` (`HearNearby`, issue 437) |

Everything else in `host/src/` and `host/shim/` is the desktop's own file.

## The panel

`HostPlatformAndroid.cpp` starts from `HostPlatform.cpp`'s `findPanel()`
-- the largest whole UI scale that still leaves the 320x240 game canvas --
and steps the scale down while the layout's short side is under
`AndroidWindowFit::SHORT_SIDE_MIN`, 320, and a smaller scale is left. On the
Portal+ that is **3**, a **640x360** layout; on the Galaxy Tab A **2**,
**512x384**, and the portrait launcher is 3x3 there by `LauncherLayout`'s own
measure. From 21 December 2026 the step was left out, for larger writing
(480x270 and 341x256, a 2x2 portrait launcher); having seen that on the
tablet, the owner asked for the earlier size back on both devices (card
129). A game's canvas is fitted to the panel's height at either scale, and
its text grows with it (`src/ui/CLAUDE.md`, "Type"), so a game is drawn the
same size at both -- the larger sizes by less than the canvas
(`HostTypeZoomAndroid.cpp`): on the Tab A a quiz's help, question and
answers are 26, 46 and 58 of its pixels high, where growing all three alike
made 26, 51 and 83 (card 131, chosen by the owner from a sheet of five
quizzes). None grows more than the canvas: a game measures its words in
canvas units, and a size grown more is drawn wider than it was measured.

**The panel stays clear of what Android keeps.** A phone draws its three
navigation buttons, its accessibility button and its camera cutout over a
full-screen window -- on a Galaxy S24+ held sideways, over the launcher's A
to Z rail. `BrainoScreen.insets()` reads the window's insets (system, stable
and the cutout's safe area; the top only for a cutout, since the status bar
is hidden), `HostPlatform::begin()` waits up to a second for them, and the
panel is laid out in what is left and centred there (`OFF_X`, `OFF_Y`); the
rest of the window is black and touches there are clamped to the panel's
edge. A tablet with no on-screen buttons gets offsets of a few pixels.

**The window is measured again whenever it changes, and the panel is never
drawn at a negative offset** (issue 128). A Tab A started while upright
handed over its window as 768x1024 before it had turned; the panel, laid out
landscape as it must be, came out 127 pixels left of the window's edge, and
every row was written that far early -- the picture wrapped round, stretched
over the turned window, until the app was started again. So:

- `begin()` waits, a second at most, for a window wider than high as well
  as for the insets, and says in the log if it is still not landscape.
- The panel is laid out once and keeps its size. The window's size -- the
  decor view's (`BrainoScreen.windowSize()`), which is the whole window and
  the space a touch is reported in; before it is laid out, the surface's own
  size while no buffer geometry is set -- is measured again on
  `APP_CMD_INIT_WINDOW`, `WINDOW_RESIZED`, `CONFIG_CHANGED` and
  `CONTENT_RECT_CHANGED`, and looked at twice a second besides, with the
  insets; a change moves the buffer and the offsets and is logged
  (`[host] window 1024x768 (measured again), ...`).
- Where the panel does not fit the window, it is not cut: the buffer is made
  larger than the window, in the window's shape, and the compositor shrinks
  the whole picture -- smaller, never stretched or wrapped -- until the
  window is measured again.
- `present()` clamps the offsets to the buffer whatever they say.

**Never the glue's content rect alone.** It is NativeActivity's content
*view*, which a phone's navigation bar lays out short of the window under
the full-screen theme, and the system's insets are measured from the whole
window: taking it as the window took the bars off twice, and a phone with
its buttons on the right was laid out 708 wide instead of 744. It is used
only where nothing else is known, out to its right and bottom edges, and
`begin()` logs all three answers once (`[host] window: decor ...`).

The arithmetic -- panel, window and insets to the buffer, the offsets, a
touch, and which of Android's answers is the window -- is
`src/AndroidWindowFit.h`, pure and tested by
`test/host/android_window_fit_test.cpp`: the Tab A turned and upright, the
Portal+, phones with on-screen buttons and a cutout, a content view laid out
short of the window, and every window size from 16 pixels to 4000.

The window is given a buffer of its own size and the frame's format
(`RGB_565`), so a present is a row copy into the buffer
`ANativeWindow_lock()` hands back, at the panel's offset -- the same shape
as `HostDrm`'s back buffer. An unchanged frame is not presented again.
**The brightness setting is the screen's brightness.** The firmware's lamp
becomes the window's `screenBrightness` (`BrainoScreen.brightness()`, from
`HostAndroidScreen::setBrightness()`), which overrides Android's system
brightness while Braino is in front and needs no permission. It used to dim
the picture instead, on top of whatever Android's own brightness had drifted
to -- adaptive brightness, or the level left after the screen went off -- so
on the Portal+ the screen came back dim with the slider at the top, and
lowering the slider made it dimmer still. The picture is now darkened only
for the lamp going out, which is black.

**And it is the system's brightness too, where Android allows it.** The
window alone left two numbers: Android's own slider, the keyguard and
anything shown over Braino kept the system's level, so the owner saw the two
disagree. `BrainoScreen.brightness()` therefore also writes
`Settings.System.SCREEN_BRIGHTNESS` (0..255 from the same 0..1) and sets the
mode to manual, so adaptive brightness cannot move it under the slider. That
needs `WRITE_SETTINGS`, a special permission an app gets from the user in
Android's Settings or from `adb shell appops set <package> WRITE_SETTINGS
allow`, which `build.ps1 -Install` runs. Without it the window still follows
the slider and the log says `brightness is the window's only`. **Braino's
slider leads, never the system's**: on a device that is Braino's alone it is
the only brightness control anybody can reach, and it keeps the firmware's
floor (`BRIGHTNESS_MIN`, 25%), so no one can set a screen too dark to find the
slider again. Following the system's slider back would need the firmware to
be told of a brightness it did not set, which `src/` has no interface for;
while Braino is in front its window wins anyway. Android 9's own slider is
drawn on a curve, so the system slider's position need not equal Braino's
percentage even though the light is the same.

**Without the permission, Settings says so** (issue 155). The slider still
dims Braino's own window, so it stays; its caption on the Device tab reads
"Brightness: Braino's screen only. Allow Modify system settings" in place of
"Brightness" -- Android's own name for the permission, so the owner can find
it in Android's Settings -- and goes back to "Brightness" once it is given.
`HostLevelReachAndroid.cpp` asks `BrainoScreen.systemBrightness()`
(`Settings.System.canWrite`) at most every two seconds, because the owner can
give it while Braino runs. The sentence is in `host/src/HostLevelNotes.h`,
which `tools/lang_catalog.py` gives to the Linux and Android tables alone, so
no board carries it; `src/hal/LevelReach.h` is the interface, and every
other platform answers that both sliders reach the device.

The activity is locked to landscape: every game is authored
against the landscape canvas.

## Volume

**Braino's volume is Android's media volume.** OpenSL ES plays on the music
stream, and Android scales that stream by its own volume after Braino had
scaled the samples by its slider -- the two multiplied, so the slider at the
top on a tablet at a third was quiet and neither screen said why.
`HostI2s::setVolume(percent, ceiling)` now hands the level to
`HostSystemVolumeAndroid.cpp`, which sets `AudioManager`'s
`STREAM_MUSIC` so that the slider's whole travel (0 to the board's ceiling,
`AUDIO_VOLUME_MAX`) is the stream's whole range, and the samples leave at full
scale. No permission is needed. Three things hold it:

- **The volume keys turn the media stream while Braino is in front**
  (`setVolumeControlStream`), not the ringer a phone would otherwise give
  them, and a change made outside Braino is read back -- the stream is polled
  every 300 ms on the file's own thread -- and becomes Braino's setting
  through `HostI2s::takeOutsideVolume()`, which `Board::volume()` in
  `host/src/HostAudio.cpp` asks on every call (never waiting on Android). So the two
  agree in both directions. Settings shows the new level the next time it is
  drawn.
- **At start the device's level stands.** Android keeps it across restarts;
  Braino adopts it rather than setting its own, so nothing jumps when the app
  opens. **A level set after that goes to the device, however soon it comes.**
  A new console's medium (`src/hal/StartLevels.h`) is set a moment after the
  start, mostly before the device's own level has been read, and that reading
  used to throw it away. `AndroidVolumeLevel` (`src/AndroidVolumeLevel.h`,
  pure, `test/host/android_volume_test.cpp`) decides which level counts.
- **Where Android will not let an app set it** -- `isVolumeFixed()`, or no
  `AudioManager` -- the samples are scaled by the slider as before, the log
  says so (`[audio] host: ...`), and the Sound tab's caption reads "Volume:
  Braino's sound only. This device's volume is fixed" in place of "Volume"
  (`LevelReach::volumeNote()`, from `HostAndroidVolume::control()`).
- **The slider and the stream's steps are one mapping, both ways**
  (`host/src/SystemLevels.h`, pure, tested by
  `test/host/system_levels_test.cpp`): every step of the stream is reached
  from the slider, a level read from the tablet comes back as the slider
  shows it, and the ends are the ends.

All of the JNI runs on that thread; `set()` only stores a number, so the
slider never waits on a binder call.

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

## Android 7 cannot read a translated format

A translated format holds the screens' private bytes (`src/ui/LangText.h`),
which are not UTF-8 on purpose. Android 7's C library reads a printf format
with `mbrtowc()`, so at the first such byte `snprintf()` returns -1 and
writes an empty string. On the Galaxy Tab A every "Level %u" in Hindi was
blank, and Math's header showed "Best --" alone: that one goes in through
`%s`, and an argument is copied byte for byte (issue 158). glibc, newlib and
today's bionic read a format a byte at a time, so only older Android lost
the words.

`src/HostFormatAndroid.cpp` answers `snprintf`, `vsnprintf` and FORTIFY's
`__snprintf_chk` and `__vsnprintf_chk` through `-Wl,--wrap=`, like the
sandbox's two. An ASCII format goes straight to the library. Any other format is
read by `ByteFormat::format()` (`src/ByteFormat.h`, pure), which hands each
conversion to the library on its own, so numbers come out exactly as
before. `test/host/byte_format_test.cpp` holds it to glibc's `snprintf()`
over every translated format in every language, whole and cut short. Do not
mend this under `src/`: passing a translated format is correct, and the
host adapts to `src/`.

## Input

The first finger down is the FT6336U's one contact, followed until it lifts.
On a screen with a Prev and a Next, a game's never among them, it goes through `host/src/HostSwipe.h`
first, as the desktop's mouse does: a quick swipe left or right presses Next
or Prev instead, and a tap there lands on the lift (`host/CLAUDE.md`, "A
swipe turns the page").
Android's Back key is the BOOT key, so it goes Home; it is consumed, so the
system never finishes the activity on it. A press lasts at least
`BACK_PRESS_MS` (150ms): a phone's Back sends down and up together, often in
one pump, and the firmware reads BOOT once a frame, so a quick press used to
be missed. Should Back reach the activity instead,
`BrainoActivity.onBackPressed()` treats it as the Home key.

**Phones as buzzers in group games, only on a tablet with an HDMI socket**
(`host/src/HostPhones.cpp`, the Linux build's own file, compiled here
unchanged; it looks for the socket at start-up, and the Portal+ and the Tab
A have none, so neither shows the phone control -- the owner's decision,
2026-12-21). Where there is one: the same page and the same phone button
in every game's top bar, and the group games behind it. Three things differ
from a television device, all set in `HostPlatform::begin()`: no Remote
tab, because the screen is touch and nothing needs a phone to reach it; no
card at start; and **nothing listens until the phone button or the Group games tile is pressed**
(`onDemand`), and it stops again after ten minutes with no phone.

**Phones join the network the tablet is on, and a tablet with HDMI and no
network makes one of its own** (the owner's decision of 2026-12-22, as on
the Raspberry Pis and the RG40XX V). `HostHotspotAndroid.cpp` asks
`host/src/HotspotPolicy.h` the same questions the Linux build does, with one
difference: Android keeps saved networks of its own that Braino cannot see
and joins them by itself, so a tablet always waits out the grace (90 s)
before asking for a hotspot. A join the owner makes from the Wi-Fi screen,
or one Braino retries with no phone on the page, closes it first, on the
join's own thread, which waits while Android is still being asked for it
(`HostWifiOsAndroid.cpp`); a tablet that can be on Wi-Fi with it up closes
it once it is (`joinedElsewhere()`). Not yet tried on a tablet with HDMI:
neither tablet here has one. Android 8 and later let an
app start a *local-only hotspot* (`WifiManager.startLocalOnlyHotspot`,
`BrainoHotspot.java`): a network with a name and password Android chooses,
new each time, with no way out to the internet. It needs the location
permission `build.ps1 -Install` grants, and location switched on; targetSdk
28 means Android 13's `NEARBY_WIFI_DEVICES` is not asked for. Android
answers no on Android 7, with location off, while the tablet already shares
its connection, or on a device that does not offer it; then phones join the
network the tablet is on, at port 8080, as before. Android's hotspot
answers no DNS of Braino's, so no phone is taken to the page by itself: the
card shows two codes, the Wi-Fi and then the page. Its address is found
with `getifaddrs()`, as the interface that came up with it.

Where phones are offered, the button, badge, card and stage are blended into
the window's RGB565 buffer in `present()`.

## Played in Google's emulator

`ci.yml` plays the shared tests on this app (`tools/walk_test.py --on
android`, `tools/driver_android.py`; [docs/TESTING-A-PLATFORM.md](../../docs/TESTING-A-PLATFORM.md)).
`tools/android_emulator.sh` builds the app for them and starts the emulator:
**a build for that emulator's processor alone**, `x86_64`, with
`-DBRAINO_TEST_HOOKS=ON`, which `CMakeLists.txt` refuses for the two
processors a device has. It is gone with the runner; no workflow keeps it.
**The emulator, its `adb` and the Android 11 in it are one version each, held
to its SHA-256** (`PINNED` in the script), never the newest of the day, which
could stop a release with nothing changed here.
`src/AndroidTestKeys.h` is what the hooks add here: a phone's keys go to the
PC's own `HostInput`, because a tablet has no selector for a test to find its
way by. A test's finger is Android's own (`adb shell input`), so the touch
path is the one a player's finger takes. In every other build each function
in that file is empty.

**A crash is never a pass.** Android starts a home app that died again, so the
driver asks once more before it ends the app, and where a test makes Braino
start again (Reset device) it reads how Android says the old process ended:
its own exit with status 0, which is `HostPlatform::restart()`, and nothing
else. `tools/android_crash_test.py` kills and stops the app at those moments,
in the same job.

A change waits for the setup and Word Search alone. The long sections of the
walk (`--only guest`, `admin`, `splash`, `small`, `party`) are a job each at
night and before a release: `android.yml`'s `everything`, which `release.yml`
sets and `ci.yml` sets when it is started by hand or by the night.
`check_release_gate.py` holds that list to `one_console()`'s.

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
- **`BrainoBle` is mostly callbacks.** `AdvertiseCallback` and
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
  `build.ps1 -Install` grants, and, as a rule, only while the device's
  location is on, which it switches on too, to a kind the device has. This
  file once said that the switch need not be on, from a look at the Tab A
  (Android 7.1); on the Portal+ (Android 9) it must be, and one whose location
  stood on GPS only, with no GPS in it, heard nobody for six days and said
  "Listening: Yes" (issue 437). `BrainoHear` asks whether it is on, never where
  the device is, and `check_privacy.py` holds it to the three calls that can
  answer that. Nearby, Settings and the setup say what is in the way, with one
  button: Android's question, or its page. Android asks by itself only as
  Nearby is switched on. On a tablet locked as a full kiosk that page is not
  in the lock's list and may not open; the log says so.
- **A scan is stopped before Android can pause it.** Android 9 pauses a scan
  with no filter while location is off or the screen is dark, and when an app
  dies it cleans up only among the scans that are running
  (`GattService$ScannerDeathRecipient` looks in the regular and the batch
  queue, not among the paused). So every install, crash or restart under a
  dark screen left one behind for ever: the Portal+ counted 22 scans started
  and none stopped, each start a new process and no stop ever sent. Now
  `HearNearby::mayListen()` is no there, and the scan is stopped at once and
  started again after; nothing is lost, because Android hears nothing then. A
  stop that does not arrive is logged, keeps its number and is sent again.
  Scans an older Braino left go with Bluetooth: switch it off and on, or
  restart the device. `test/host/hear_nearby_test.cpp` has a stand-in for that
  service.
- **Bluetooth off on the tablet.** If the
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
- **The device is usually already on a network, and that is the case the
  Wi-Fi screen is built round here.** A board's scan restarts its station, so
  nothing is connected while its list is up; Android stays connected. Four
  things follow, all found on a phone and a kiosk tablet:
  - **The name comes from the saved networks when `getSSID()` hides it.**
    With location off -- a kiosk's usual state -- Android 8.1 and later
    answer `<unknown ssid>`, but `getConfiguredNetworks()` still lists the
    network whose id `getConnectionInfo()` gives. Read once per change of
    network. Without it the screen said "No saved network" beside a
    connected badge, and a join to the network the device was on was taken
    for a join to another one.
  - **The scan always lists the network the device is on.** With location
    off Android hands an app no scan results; the connected network is added
    from the link, and the log says how many Android listed. The Wi-Fi
    screen marks that row *Connected* and a press on it goes back rather than
    asking for a password it does not need (`src/games/WifiConnect.cpp`,
    `connectedNet_` -- no platform test: on a board the row never matches).
  - **A failed join is forgotten after five seconds.** `status()` answers for
    the network the firmware asked for while it asks, so a failure that never
    cleared left Braino reporting "failed" for as long as it ran, with
    Android still connected -- no Wi-Fi in the top bar, no clock sync. The
    join's watch is 14 s, so the answer is this file's and not the screen's
    15 s timeout.
  - **A failed join leaves the device as it was.** A configuration the join
    added is removed (a mistyped password is not kept for Android to retry),
    the network the device was on is enabled again and reconnected, and every
    saved network is re-enabled, because Android 7 disables all the others
    for `enableNetwork(id, true)`. An app may not enable a network another
    app saved, on Android 6 and later, and joining one of those can fail
    where Android's own Settings would succeed; the log says `Android would
    not switch to the network`.
- **The location permission, and why.** Android 9 shows an app the name of
  the network it is on, and what a scan found, only if it holds
  `ACCESS_FINE_LOCATION` and location is on. Braino never asks where the
  device is; the permission is what Android puts in front of Wi-Fi names.
  `build.ps1 -Install` grants it (`adb shell pm grant`); on a tablet set up
  without the cable Android's own question comes up when Nearby is switched
  on, and nowhere else. Without it the link still works and the clock still syncs; the network's name reads
  empty and a scan finds nothing.
- **HTTP through libcurl, built here, HTTP only.** Android ships no libcurl,
  so `CMakeLists.txt` builds a pinned one with every optional feature off.
  `HostNet.cpp` is unchanged. The time zone lookup is plain HTTP and works;
  the update check is HTTPS and fails cleanly. Giving it TLS means choosing a
  library to trust with it, which is its own change.

The outbound flows are the firmware's, as on every host build: nothing in this
directory originates a request.

## Games from a card

**A tablet with a card slot takes games from a card; one without takes
none; the Portal+ takes none whatever is plugged in.** The Android build has
the card-game runtime in every APK (`braino_card_games()`, the card images'
own), and what decides is the device:

- **Where:** `apps/` at the top of each removable volume Android has mounted
  -- a microSD card in the tablet's slot, or a USB stick on its port -- the
  same layout every console reads (`docs/WASM_SPIKE.md`). Android mounts it,
  never Braino. `java/.../BrainoCards.java` lists the volumes
  (`StorageManager.getStorageVolumes()`, removable and mounted, its path by
  `getDirectory()` from Android 11 and by the hidden `getPathFile()` /
  `getPath()` below), and `src/HostCardFoldersAndroid.cpp` turns each into a
  folder for `host/src/HostWasmFiles.cpp`. **No removable volume, no
  folder, no card games**: "this tablet has no slot" is the device's answer,
  never a list of models.
- **While running:** `BrainoCards` registers for Android's media broadcasts
  (mounted, unmounted, eject, removed, bad removal) and sends the list again
  on each, leaving out the volume an eject or a pull is about. The loop's
  two-second look sees the folder come and go, as it does for the RG40XX V's
  second slot: a card put in brings its games to the launcher, and a card
  pulled while its game is open ends the game and goes home with a notice.
- **The Portal+ takes none** (the owner's decision of 2026-12-22, "For right
  now, Portal Plus don't let anything be added"). That is its console
  profile, `consoles/meta-portal-plus.conf`, saying `cards = none`: an app
  reads no device tree, so `src/HostConsoleDetectAndroid.cpp` matches
  `android,<ro.product.device>` (then `android,<ro.product.manufacturer>`)
  against the profiles in `consoles/`, compiled into the library by
  `CMakeLists.txt`. The Portal+ is `aloha`. A device no profile names gets
  what every Android device had before: every control, every kind of play,
  cards watched. With `cards = none` nothing is looked for -- no receiver, no
  look at storage -- and the launcher draws no card mark and Expansions no
  tile (`WasmFiles::takesCards()`). A new profile here is a new exception;
  `test/host/android_cards_test.cpp` reads every one.
- **Reading needs `READ_EXTERNAL_STORAGE`**, which `build.ps1 -Install`
  grants, like the location permission: Braino shows no dialogs. The log says
  how many volumes there are, and how many have a folder for saves
  (`[cards] android: 1 removable volume, 1 with a folder for saves`), never
  their paths, which carry the card's file-system serial number.
- **Saves go in Braino's own folder on the same card** (the owner's
  decision of 2026-12-22). Every other console writes a game's saves beside
  its code, `apps/<id>/saves/`. Since Android 4.4 an app may write on a
  removable volume only inside its own folder there, so on a tablet they go
  to `<volume>/Android/data/<package>/apps/<id>/saves/` -- still on the card
  the game came on, so they leave with it. Two things follow, and the README
  says both: **other consoles do not read those saves** (and a tablet does
  not read the card's own `apps/<id>/saves/`, so progress made on a Pi starts
  afresh on a tablet), and **Android deletes the folder if Braino is
  uninstalled**. How it is wired:
  - `BrainoCards.java` sends each volume's root, then a tab and
    Braino's folder on it: the parent of that volume's entry in
    `getExternalFilesDirs(null)` (which Android creates), checked to be
    exactly `<root>/Android/data/<getPackageName()>`. Neither the package
    nor the path is typed in anywhere.
  - `HostCardFolders::savesRoot(folder)` is the platform's answer for
    where a card's games save: the folder itself on Linux
    (`host/src/HostCardFolders.cpp`), that volume's own folder plus `/apps`
    here. `volumesIn()` (`host/src/HostCardFolders.h`, pure, tested by
    `test/host/card_saves_test.cpp`) takes the folder only if it is a plain
    path inside that volume's root, so a card's saves can never land on the
    tablet's internal storage or another card.
  - `HostWasmFiles.cpp` reads and writes `<savesRoot>/<id>/saves/<file>`,
    making the folders below Braino's own as it first writes, and never
    making Braino's own: if Android gave none on that card, or the card is
    gone, `savesRoot()` is empty and the game plays and keeps nothing.
  - The log says how many volumes have a folder for saves
    (`[cards] android: 1 removable volume, 1 with a folder for saves`), never
    where.
  Not yet seen on a tablet.
- **A game that holds a call past ten seconds ends the program**
  (`host/src/HostWasmStack.cpp`), as on a card image; Braino is the home
  activity, so Android starts it again.

## Keeping the tablet on Braino

`src/hal/ScreenPin.h` is the interface, and this build is the only one that
answers yes; the owner's guide, with every step and how to undo it, is
[docs/ANDROID-KIOSK.md](../../docs/ANDROID-KIOSK.md). Three levels:

- **The home app.** The manifest already offers Braino as one.
  `BrainoKiosk.offerHome()`, from `BrainoActivity.onCreate()`, asks Android
  to show its own choice once in Braino's life on the tablet -- the role
  question (`RoleManager.ROLE_HOME`, in a nested class so that Android 7 to 9
  never load it) from Android 10, the page of home apps before -- unless
  Braino is already the home app or the device owner. A file in the app's
  own folder, `home-offered`, says it was asked.
- **Screen pinning.** The administrator's answer is a device setting
  (`Board::screenPinChoice()`, `src/hal/BoardKiosk.cpp`, NVS key `kiosk`):
  asked by the setup's step 17 (`SetupFlow::Step::Kiosk`, only where
  `ScreenPin::available()`), changed on Settings' Admin tab in the
  calibration row's place (a tablet has nothing to calibrate), or by the
  console's `set kiosk`. With Yes, `BrainoApp::begin()` asks to pin at every
  start. `startLockTask()` is taken only while the activity is in front, so
  `pin(true)` waits for `onResume()`, and is tried once per request: a
  person who said no to Android's question is not asked again until Braino
  asks again. Android's own gesture still leaves; never say otherwise.
- **The device owner.** `BrainoAdmin` is a `DeviceAdminReceiver` with no
  policies (`res/xml/device_admin.xml`, which `build.ps1` compiles with
  `aapt2 compile`), so `adb shell dpm set-device-owner
  io.github.iamankushpandit.braino/.BrainoAdmin` works on a tablet with no
  accounts. As the owner, `pin(true)` first allows Braino's own package
  (`setLockTaskPackages`) and keeps it the home app
  (`addPersistentPreferredActivity`), so the lock takes no question and no
  gesture leaves; the default lock task features keep the power menu.
  Settings' *Give the tablet back to Android*, pressed twice, stores No
  first and then ends the device owner (`clearDeviceOwnerApp`) before
  anything touches the lock: on Android 7 to 9 emptying the lock task list
  while locked may close Braino, which would then still be the owner.

**The words are Android's alone.** The setup's step and Settings' button
read theirs from `ScreenPin::words()`, answered here from
`host/src/HostKioskWords.h`, which `tools/lang_catalog.py` gives to the
Linux and Android tables only; a board answers "" and carries none of their
bytes, as `HostLevelNotes.h` keeps the brightness sentence off them.

**Not on Android 7 to 8 while Braino is the home app** (`startIfWanted()`):
System UI's pinning question looks the app up among the recent ones, where a
home app never is, and crashed on the Galaxy Tab A (7.1.1). Home leads to
Braino there anyway; the device owner is locked without that question.

No permission is added. Pinning was tried once, on the Tab A, with that
crash; nothing here has been reset or made a device owner, and the resource step in
`build.ps1` has not been run.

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
