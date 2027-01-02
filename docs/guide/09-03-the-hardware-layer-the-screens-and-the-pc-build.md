# The code, page 3 of 4

[&larr; Back](09-02-games-from-a-card-and-the-hardware-layer.md) &middot; [The code](09-code.md) &middot; [Contents](../../README.md#the-guide) &middot; [Next &rarr;](09-04-android-the-tools-the-site-and-the-documents.md)

<!-- page, the listing goes on -->

```
    TrafficLog.cpp      every request to the internet, kept 31 days (pure)
    PlayerLook.h        a player's own theme and saver, or the console's (pure)
    BoardTraffic.cpp    where the traffic log is kept, and lwIP's SNTP answers
    PowerMonitor.cpp    where the battery went: the recorder
    PowerLedger.cpp     where the battery went: the analysis
    PowerProbeEsp32.cpp what an ESP32 board can measure of it
    PanelSize.h         how big the panel is: every platform's own answer
    PanelSizeEsp32.cpp  a board's: the profile's panel
    DevicePose.h        which way up the device is held, where a sensor knows
    DevicePoseEsp32.cpp a board's: no sensor, so no Auto
    ScreenTurns.h       whether the screen can be turned at all (a television cannot)
    ScreenTurnsEsp32.cpp  a board's: yes
    PanelLamp.h         whether the light behind the screen is ours to set (a television's is not)
    PanelLampEsp32.cpp  a board's: yes, with a backlight pin in its profile
    LevelReach.h        whether Settings' brightness and volume reach the whole device
    SoundSets.h         the sets of sounds beside the console's own, on Linux and Android
    LevelReachEsp32.cpp a board's: they do
    StartLevels.h       the sound and brightness a new console starts with (pure)
    SecretStore.h       how the Wi-Fi password is kept, for About's page on it
    SecretStoreEsp32.cpp  a board's: readable, in plain flash
    ScreenPin.h         keeping the screen on Braino, where a platform can pin it
    ScreenPinEsp32.cpp  a board's: nothing to pin
    HearNearby.h        whether the platform lets this console hear the
                        others, and the words where Android does not
    HearNearbyEsp32.cpp  a board's: nothing is in the way
    BoardKiosk.cpp      the administrator's answer to keeping it on Braino
    ScreenOrientation.h which way up the screen is read and turned, from all of those (pure)
    DataFilesEsp32.cpp  a small file store on the spare flash partition
    DataRoom.h          is there room on it, and which record goes if not (pure)
    SystemFactsEsp32.cpp  what System Info says about the machine: a board's answer
    AppImage.h          how long the running app is, read from its headers (pure)
    SystemSuspendEsp32.cpp  Deep sleep: a board cannot be woken from it, so no
    SleepPowerEsp32.cpp what sleep switches off: a slower clock, the station
    RadioDutyEsp32.cpp  a board's: the station stays joined while awake
    LauncherText.h      whether launcher text is sized for this way up alone
    LauncherTextEsp32.cpp  a board's: no, one size for both ways up
    PhoneLink.h         whether phones can join as controllers, and the press that asks
    PhoneLinkEsp32.cpp  a board's: no, so no phone control in the header
    PlayAbilities.h     what this platform's controls do comfortably
    PlayAbilitiesEsp32.cpp  a board's: everything, it has a touchscreen
    BoardFeedback.cpp   RGB LED, BLE and Nearby toggles
    PixelLed.cpp        the status LED where it is one WS2812 pixel (the
                        FNK0104B); PixelCode.h is what it is sent
    AudioSynth.cpp      the synthesiser: script, oscillator, resonators (pure)
    BoardAudio.cpp      arming the synthesiser, and the task that runs it
    BoardAudioBackend.cpp  the hardware under it: codec, I2S, amp, DAC idle
    BoardAudioCues.cpp  the vocabulary: every cue, and the spoken phrase
    Sound.h             the console's sound vocabulary, as an enum
    BoardStorage.cpp    schema migration + app-scoped NVS keys
    BoardStorageMaintenance.cpp  profile moves + NVS telemetry
    TouchTypes.h        TouchPoint event type shared without display deps
    BleBeacon.cpp       the beacon radio: bring-up, advertise, poke, turns
    BleBeaconPayload.cpp  the one authoritative advertisement payload,
                        and decode(), its exact inverse
    BleScanner.cpp      passive observer for other Braino beacons
    Clock.cpp           time and date formatting
    Watchdog.cpp        loop supervisor, stall logging, crash breadcrumb
  ui/
    Renderer.h          app-facing drawing interface, no TFT driver include
    TftRenderer.h       TFT_eSPI adapter used by firmware runtime
    PaintClip.h         the arithmetic of that adapter's paint clip
    HeaderSigns.cpp     the header's signs, one family: padlock, Wi-Fi, battery
    LauncherIcons.cpp   launcher tile icon drawing
    LauncherIconArt.cpp the icons' shared palette and stroke helpers
    LogoMask.cpp        the product mark, generated -- see tools/gen_logo_mask.py
    PanelArt.h          the mark drawn by a platform that can do better than the mask
    PanelArtEsp32.cpp   a board's: it cannot, the mask is the art
    TypeZoom.h          how much each size of text grows on a stretched game canvas
    TypeZoomEsp32.cpp   a board's: every size alike, as the canvas
    LauncherLayout.cpp  launcher header, profile and tile geometry
    HeaderLayout.h      the home screen's header as one rule (pure, host-tested)
    GreyRenderer.h      a dimmed tile in black, white and grey (host-tested)
    ButtonText.h        the size and lines a button's label takes so it is whole
    WrapLines.cpp       words wrapped to a width, into the caller's own lines
    LetterRail.h        the A-Z rail's arithmetic (pure, host-tested)
    ListChips.h         where a list's chips take a press (pure, host-tested)
    FocusRecorder.cpp   the controls on the panel, as drawn, for the selector
    FocusMath.h         where the selector goes next (shared with host/)
    Ui.cpp              theme, widgets, badges, map-n-flag blitting
    ClockArt.cpp        drawn clocks: the stroked figures, flip, analog and digital
    Lang.cpp            the language the screens are in, and tr()
    LangText.cpp        how translated text is encoded, and where it may be cut
    LangFont.cpp        draws the letters the panel's own fonts lack
    LangStrings.cpp     the translations, generated from lang/*.po
    LangGlyphs.cpp      the letters themselves, generated by tools/gen_lang.py
    Keypad.cpp          the on-screen QWERTY keyboard, bottom-anchored
    NamePad.h           naming a console: ready names, a keyboard for a d-pad
    TypingPanel.cpp     a text field with a clip-on keyboard typing: no keypad
    RowList.cpp         scrolling label/value list; fixed buffers, no heap
    ModeCards.cpp       the ways to play a game, a card with a picture for each
    Stops.cpp           whether a board takes a press now, for the d-pad
```

<!-- /page, the listing goes on -->

---

[&larr; Back](09-02-games-from-a-card-and-the-hardware-layer.md) &middot; [The code](09-code.md) &middot; [Contents](../../README.md#the-guide) &middot; [Next &rarr;](09-04-android-the-tools-the-site-and-the-documents.md)

<!-- SPDX-License-Identifier: GPL-3.0-or-later -->
<!-- SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit -->

---

*Part of [Braino!](https://github.com/iamankushpandit/Gume) by [iamankushpandit](https://github.com/iamankushpandit). Copyright © 2026 iamankushpandit, licensed [GPL-3.0-or-later](https://github.com/iamankushpandit/Gume/blob/main/LICENSE) alongside the code — reuse of this document, in whole or in part, must keep this attribution and stay under the same licence. See [NOTICE.md](https://github.com/iamankushpandit/Gume/blob/main/NOTICE.md).*
