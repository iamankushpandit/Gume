# How it plays, page 6 of 6

[&larr; Back](03-05-putting-a-game-on-a-card.md) &middot; [How it plays](03-how-it-plays.md) &middot; [Contents](../../README.md#the-guide) &middot; [Next &rarr;](04-screens.md)

<!-- page -->

### Sound

The console has a small fixed vocabulary of sounds rather than a beep for yes
and a buzz for no. A point scored, a tile sliding, a level cleared, a personal
best beaten, a mole about to vanish and a game lost each sound different, and
they sound the same in every game that uses them, so a player learns them
once.

**Every supported board plays all of it**, through whatever speaker is plugged
into the board's speaker connector — with nothing plugged in, the console
simply plays silently. One synthesiser feeds three different outputs:

- The [Freenove FNK0104B](01-01-install-it-without-a-toolchain.md#freenove-fnk0104b-esp32-s3) plays through an
  **ES8311 audio codec**.
- The E32R28T-1, the dual-USB ESP32-2432S028, the E32R32P and the E32R40T have
  no codec. The **ESP32's built-in DAC** on GPIO26 drives an onboard amplifier
  directly, which gives 8-bit output — coarser than the codec, and the same
  cues, pad notes, piano notes and spoken phrase.
- The [Attaky Core](../../docs/boards/Attaky-Core.md) has no codec either: its
  Media I/O module carries an **NS4168 I2S amplifier**, which is sent plain
  I2S and does its own conversion. Not yet heard on a device.

**None of it is a recording.** There is no WAV, no MP3 and no sample bank
anywhere in this firmware, and there is not going to be one: a single second of
audio would cost more flash than several games. Every sound is generated as it
plays, from a few oscillators, a noise source and three formant filters. A cue
is a short script for those, and costs about forty bytes.

Most cues are pure tones that are struck and left to ring, gliding from one
pitch to another -- rising for a good thing, falling for a wrong one -- and a
run of notes rings on under itself into the chord it spells. The piano holds a
note for as long as a key is held.

The formant filters are there because the console says **"Let's play Braino!"**
when it starts up, in a deliberately robotic voice. That phrase is not a clip
either. It is written down as the phonemes it is made of, and each phoneme is
the first three resonances of a mouth shaped to say it; drive those with a
steady buzz and you get a vowel, drive them with noise and you get a
consonant. It is the same technique that made 1980s home computers talk, which
is exactly why it sounds like one.

All of it can be turned off. **Settings → Sound** holds a mute switch and a
volume slider capped for a device held near a young player's ears — at 85% on
the Freenove, 75% on the built-in-DAC boards and a provisional 50% on the
Attaky Core — plus two buttons to hear the
level while you set it, because setting a volume you cannot hear while you set
it is guesswork.

Sound is in addition to the case LED, not instead of it: on a board with an
RGB LED, right still flashes green and wrong still flashes red, muted or not.

A speaker remains optional hardware as far as the firmware is concerned. A
board with no audio path at all would still build and run: every call to play
a sound becomes a silent no-op, and the Sound tab says the board cannot make
sound rather than showing a muted switch for a speaker that was never there.
No supported board is in that state today.

<!-- /page -->

---

[&larr; Back](03-05-putting-a-game-on-a-card.md) &middot; [How it plays](03-how-it-plays.md) &middot; [Contents](../../README.md#the-guide) &middot; [Next &rarr;](04-screens.md)

<!-- SPDX-License-Identifier: GPL-3.0-or-later -->
<!-- SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit -->

---

*Part of [Braino!](https://github.com/iamankushpandit/Gume) by [iamankushpandit](https://github.com/iamankushpandit). Copyright © 2026 iamankushpandit, licensed [GPL-3.0-or-later](https://github.com/iamankushpandit/Gume/blob/main/LICENSE) alongside the code — reuse of this document, in whole or in part, must keep this attribution and stay under the same licence. See [NOTICE.md](https://github.com/iamankushpandit/Gume/blob/main/NOTICE.md).*
