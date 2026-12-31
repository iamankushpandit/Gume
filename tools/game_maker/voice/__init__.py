# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
#
# Part of Braino! -- https://github.com/iamankushpandit/Gume
# Free software under GPL-3.0-or-later. Reusing any part of this file, in
# any work, must keep this notice, credit iamankushpandit as the
# author, and stay under the same licence with corresponding source
# offered. See LICENSE and NOTICE.md.

"""Hearing and speaking for the game maker, all on this computer.

    v = voice.Voice(log)            # what this computer has; may be nothing
    v.start()                       # loads both now, each in its own thread
    v.state()                       # {"hearing": "ready", "speaking": "loading"}

    pcm = bytearray(length); rfile.readinto(pcm)
    v.hear(pcm, hints=("Rain clouds", "Rocks"))   # Heard(text, why); pcm is wiped
    v.feed(piece)                   # or in pieces, while the button is held,
    v.done(hints=(...))             # and the words when it is let go
    v.drop()                        # that turn is not wanted

    v.keep(fixed_lines)             # made while nobody waits, kept in memory
    v.prepare(likely_lines)         # made ahead
    n = v.say("Faster. Speed 3 of 5 now.")        # None if there is no voice
    for piece in v.sound(n): ...    # /api/say/<n>.wav: a WAV, as it is made
    v.hush()                        # the person has begun to speak

    v.needs()                       # None, or what Windows lacks and why (runtime.py)

The states are absent (not downloaded, or v.needs() is not None), off, loading, ready and stopped. A
computer without a microphone, or with neither program, loses only the voice:
typing and tapping do everything.

No sound and no word heard is written to a file or a log. test_voice.py and
voice/try_parts.py hold that.

BRAINO_VOICE chooses something else than what setup fetched: "stand-in" for
the pair in stand_ins.py, "windows" for the ones Windows brings, "off".
"""

import os
import sys
import threading
from pathlib import Path

from .hear import Heard

__all__ = ["Heard", "Voice"]

HERE = Path(__file__).resolve().parent


def _stand_in(log):
    from . import hear, speak
    program = [sys.executable, "-B", str(HERE / "stand_ins.py")]
    return (hear.Whisper(program + ["whisper-server"], HERE / "stand_ins.py", log),
            speak.Speaking(program + ["piper"], log))


def _windows(log):
    from . import windows
    return windows.Hearing(log), windows.speaking(log)


def _installed(log):
    from . import parts
    return parts.hearing(log), parts.speaking(log)


class Voice:
    def __init__(self, log=lambda line: None, kind=None):
        self.log = log
        self.kind = kind or os.environ.get("BRAINO_VOICE", "")
        self.ear = self.mouth = None
        self._find()

    def _find(self):
        find = {"stand-in": _stand_in, "windows": _windows, "off": lambda log: (None, None)}
        ear, mouth = find.get(self.kind, _installed)(self.log)
        self.ear, self.mouth = self.ear or ear, self.mouth or mouth

    def start(self):
        """Begin loading whatever is there and not yet loaded; returns at
        once. Setup calls it again when it has fetched more."""
        if not (self.ear and self.mouth):
            self._find()
        for one in (self.ear, self.mouth):
            if one and one.state() in ("off", "stopped"):
                threading.Thread(target=one.start, daemon=True).start()

    def stop(self):
        for one in (self.ear, self.mouth):
            if one:
                one.stop()

    def state(self):
        return {"hearing": self.ear.state() if self.ear else "absent",
                "speaking": self.mouth.state() if self.mouth else "absent"}

    def hear(self, pcm, hints=()):
        if self.ear:
            return self.ear.hear(pcm, hints)
        from . import sound
        sound.forget(pcm)
        return Heard("", "absent")

    def feed(self, piece):
        if self.ear:
            return self.ear.feed(piece)
        from . import sound
        sound.forget(piece)
        return False

    def done(self, hints=()):
        return self.ear.done(hints) if self.ear else Heard("", "absent")

    def drop(self):
        if self.ear:
            self.ear.drop()

    def needs(self):
        """What the adult is offered to fetch: the programs that hear and
        speak, and once they are here what Windows lacks for them. None: it is
        all here, or this computer is not one they are made for."""
        from . import parts, runtime
        return None if self.kind else parts.offer() or (runtime.offer() if parts.folders("voice") else None)

    def keep(self, texts):
        if self.mouth:
            self.mouth.keep(texts)

    def prepare(self, texts):
        if self.mouth:
            self.mouth.prepare(texts)

    def say(self, text, slow=False):
        return self.mouth.say(text, slow) if self.mouth else None

    def sound(self, number):
        return self.mouth.sound(number) if self.mouth else None

    def hush(self, everything=False):
        """everything: the talk is over, and lines made ahead go too."""
        if self.mouth:
            self.mouth.hush(everything)
